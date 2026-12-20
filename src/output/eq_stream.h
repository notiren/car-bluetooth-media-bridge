#pragma once
#include "output.h"
#include "debug/diagnostics.h"
#include "AudioTools.h"

// Preset gains in dB: bass (low shelf 100 Hz), voice (peak 2.5 kHz),
// treble (high shelf 8 kHz). Same order as kEqNames.
struct EqGains {
    float bass, voice, treble;
};
constexpr EqGains kEqGains[kEqCount] = {
    {0, 0, 0},   // Flat
    {6, 0, 0},   // Bass boost
    {5, 0, 3},   // Loudness
    {-2, 4, 0},  // Vocal
    {-2, 2, 3},  // Clear
    {-6, 0, 0},  // Bass reducer
    {0, 0, 5},   // Treble boost
};

struct Biquad {
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1[2] = {0, 0}, z2[2] = {0, 0};  // per channel (transposed direct form II)

    // RBJ audio EQ cookbook; type 0 = low shelf, 1 = peak (Q 1), 2 = high shelf.
    void set(int type, float f, float db, float fs) {
        const float A = powf(10, db / 40), w = 2 * PI * f / fs, cs = cosf(w), sn = sinf(w);
        float n0, n1, n2, d0, d1, d2;
        if (type == 1) {
            const float al = sn / 2;
            n0 = 1 + al * A, n1 = -2 * cs, n2 = 1 - al * A;
            d0 = 1 + al / A, d1 = -2 * cs, d2 = 1 - al / A;
        } else {
            const float k = 2 * sqrtf(A) * sn / 2 * sqrtf(2), s = type == 0 ? 1 : -1;
            n0 = A * ((A + 1) - s * (A - 1) * cs + k);
            n1 = s * 2 * A * ((A - 1) - s * (A + 1) * cs);
            n2 = A * ((A + 1) - s * (A - 1) * cs - k);
            d0 = (A + 1) + s * (A - 1) * cs + k;
            d1 = -s * 2 * ((A - 1) + s * (A + 1) * cs);
            d2 = (A + 1) + s * (A - 1) * cs - k;
        }
        b0 = n0 / d0, b1 = n1 / d0, b2 = n2 / d0, a1 = d1 / d0, a2 = d2 / d0;
    }

    float run(float x, int ch) {
        const float y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }
};

// Sits between the A2DP decoder and I2S: applies the sound preset to the
// 16-bit stereo stream. Runs in the Bluetooth audio task.
class EqStream : public AudioStream {
   public:
    explicit EqStream(I2SStream &out) : out_(out) {}

    void setPreset(uint8_t p) { wanted_ = p < kEqCount ? p : 0; }

    bool begin() override { return out_.begin(); }
    void end() override { out_.end(); }
    AudioInfo audioInfo() override { return out_.audioInfo(); }
    void setAudioInfo(AudioInfo info) override {
        out_.setAudioInfo(info);
        if (info.sample_rate != rate_) {
            rate_ = info.sample_rate;
            active_ = 0xFF;  // recompute for the new rate
        }
    }

    size_t write(const uint8_t *data, size_t len) override {
#if ENABLE_DIAGNOSTICS
        diagnosticsPcm(len);
#endif
        if (wanted_ != active_) apply(wanted_);
        if (active_ == 0) return out_.write(data, len);
        const int16_t *in = reinterpret_cast<const int16_t *>(data);
        const size_t total = len / sizeof(int16_t);
        for (size_t done = 0; done < total;) {
            const size_t n = min(total - done, kChunk);
            for (size_t i = 0; i < n; ++i) {
                const int ch = (done + i) & 1;
                float x = in[done + i] * pre_;
                for (int b = 0; b < 3; ++b) {
                    if (on_[b]) x = band_[b].run(x, ch);
                }
                buf_[i] = (int16_t)constrain(lrintf(x), -32768L, 32767L);
            }
            out_.write(reinterpret_cast<uint8_t *>(buf_), n * sizeof(int16_t));
            done += n;
        }
        return len;
    }

   private:
    static constexpr size_t kChunk = 512;  // samples (L+R interleaved)

    void apply(uint8_t p) {
        const EqGains &g = kEqGains[p];
        const float db[3] = {g.bass, g.voice, g.treble};
        const float hz[3] = {100, 2500, 8000};
        const float fs = rate_ ? rate_ : 44100;
        float boost = 0;
        for (int b = 0; b < 3; ++b) {
            on_[b] = db[b] != 0;
            if (on_[b]) band_[b].set(b, hz[b], db[b], fs);
            boost = max(boost, db[b]);
        }
        // Headroom: lower the input by the largest boost so loud tracks don't clip.
        pre_ = powf(10, -boost / 20);
        active_ = p;
    }

    I2SStream &out_;
    Biquad band_[3];
    bool on_[3] = {false, false, false};
    float pre_ = 1;
    uint32_t rate_ = 44100;
    volatile uint8_t wanted_ = 0;
    uint8_t active_ = 0;
    int16_t buf_[kChunk];
};
