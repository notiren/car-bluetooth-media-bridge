#include "../src/vehicle/button_hold.h"
#include <cassert>

int main() {
    ButtonHold phone(2000);
    phone.press(100);
    assert(phone.update(false, 2099) == ButtonHold::Tap);
    assert(phone.update(true, 2100) == ButtonHold::None);
    phone.press(3000);
    assert(phone.update(false, 5000) == ButtonHold::ReleasedAtThreshold);
    phone.press(6000);
    assert(phone.update(true, 8000) == ButtonHold::Hold);
    assert(phone.update(true, 11000) == ButtonHold::None);
    assert(phone.update(false, 11001) == ButtonHold::Release);

    ButtonHold track(750, 1500);
    track.press(UINT32_MAX - 499);
    assert(track.update(true, 249) == ButtonHold::None);
    assert(track.update(true, 250) == ButtonHold::Hold);
    assert(track.update(true, 1749) == ButtonHold::None);
    assert(track.update(true, 1750) == ButtonHold::Repeat);
    assert(track.update(false, 1751) == ButtonHold::Release);
    assert(track.update(false, 1752) == ButtonHold::None);
    track.press(1800);
    assert(track.update(false, 1900) == ButtonHold::Tap);
    track.press(2000);
    assert(track.update(true, 2750) == ButtonHold::Hold);
    track.cancel();
    assert(track.update(false, 2800) == ButtonHold::None);
}
