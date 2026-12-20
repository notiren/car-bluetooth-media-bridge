#pragma once
// How button presses reach the phone. Exactly one output .cpp is built per
// env: a2dp.cpp (classic ESP32, also plays the audio), feasycom.cpp (any ESP32
// + FSC-BT1026x module that plays the audio) or ble.cpp (ESP32-C3, buttons
// only, audio via a separate Bluetooth-AUX receiver).
#include <Arduino.h>

// Play/Pause come from CD-changer emulation (radio play/stop).
enum class Action : uint8_t { Next, Prev, PlayPause, Play, Pause };

void outputBegin(const char *deviceName);  // Bluetooth name, used as-is
void outputLoop(uint32_t now);
bool outputConnected();
void outputSend(Action a);
const char *outputName();  // for logs, e.g. "AVRCP"
const char *outputKind();  // ending of the default name: "Audio" / "Buttons"

// Optional features (see outputFeatures()); outputs without one ignore its call.
enum : uint8_t { kOutEq = 1, kOutAutoPlay = 2, kOutForget = 4, kOutPlayer = 8, kOutSeek = 16 };
uint8_t outputFeatures();
void outputSeek(bool forward, bool pressed);

struct NowPlaying {
    char title[96];
    char artist[64];
    bool playing;
    bool ready;
};
void outputSetPlayer(bool on);
NowPlaying outputNowPlaying();

// Sound presets, index = settingsEq(). Gains live in a2dp.cpp.
constexpr const char *kEqNames[] = {"Flat",  "Bass boost",   "Loudness",    "Vocal",
                                    "Clear", "Bass reducer", "Treble boost"};
constexpr uint8_t kEqCount = sizeof(kEqNames) / sizeof(kEqNames[0]);
void outputSetEq(uint8_t preset);        // kOutEq, applies immediately
void outputSetAutoPlay(bool on);         // kOutAutoPlay: Play when a phone connects
bool outputForgetPhones();               // kOutForget: drop all pairings
