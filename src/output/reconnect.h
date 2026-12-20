#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

class PhoneReconnect {
   public:
    using Address = std::array<uint8_t, 6>;
    static constexpr std::size_t kCapacity = 5;
    using History = std::array<Address, kCapacity>;

    const History &history() const { return phones_; }
    const Address &active() const { return active_; }

    void start(uint32_t now) {
        started_ = now;
        next_ = now + 1000;
    }

    void append(const Address &phone) {
        if (phone == Address{}) return;
        for (auto &entry : phones_) {
            if (entry == phone) return;
            if (entry == Address{}) {
                entry = phone;
                return;
            }
        }
    }

    void connecting(const Address &phone) {
        if (connected_) return;
        if (phone != active_) outgoing_ = false;
        active_ = phone;
    }

    // Only a successful connection changes priority or evicts the oldest phone.
    bool connected(const Address &phone) {
        active_ = phone;
        connected_ = true;
        outgoing_ = false;
        std::size_t i = 0;
        while (i < phones_.size() && phones_[i] != phone) ++i;
        const bool changed = i != 0;
        if (i == phones_.size()) --i;
        for (; i > 0; --i) {
            phones_[i] = phones_[i - 1];
            skipped_[i] = skipped_[i - 1];
        }
        phones_[0] = phone;
        skipped_[0] = false;
        return changed;
    }

    void disconnected(const Address &phone, bool normal, uint32_t now) {
        if (phone != active_) return;
        if (connected_) {
            // A normal close of an established link is different from a failed dial.
            skipped_[0] = normal;
            cursor_ = 0;
            start(now);
        } else {
            next_ = now + 500;
        }
        connected_ = outgoing_ = false;
        active_ = {};
    }

    Address dial(uint32_t now) {
        if (active_ != Address{} || int32_t(now - next_) < 0) return {};
        while (cursor_ < phones_.size()) {
            const std::size_t i = cursor_++;
            if (skipped_[i] || phones_[i] == Address{}) continue;
            active_ = phones_[i];
            outgoing_ = true;
            next_ = now + 10000;
            return active_;
        }
        cursor_ = 0;
        next_ = now + (now - started_ < 120000 ? 15000 : 60000);
        return {};
    }

    Address expired(uint32_t now) {
        if (!outgoing_ || int32_t(now - next_) < 0) return {};
        const Address phone = active_;
        disconnected(phone, false, now);
        return phone;
    }

   private:
    History phones_{};
    std::array<bool, kCapacity> skipped_{};
    Address active_{};
    bool connected_ = false;
    bool outgoing_ = false;
    std::size_t cursor_ = 0;
    uint32_t started_ = 0;
    uint32_t next_ = 0;
};
