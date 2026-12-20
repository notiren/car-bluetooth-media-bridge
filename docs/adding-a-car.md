# Adding a car

A car family is one header file with data, plus a build env. No app code
changes. A family is every car that sends the same bus messages (e.g.
`bmw/kcan.h` = all BMW E-series with K-CAN), so one firmware fits them all;
if a model differs, give it its own file. The per-car Bluetooth name is set
on the dashboard's `/settings` page, not here.

## 1. Template

Copy this to `cars/<brand>/<family>.h` (or copy `cars/bmw/kcan.h`). Every line
is needed; use `{}` for lists you don't have.

``` cpp
#pragma once
// <Brand> <models> (<years>): <bus>. Status: untested.
#include "../car.h"

namespace car {
constexpr const char *kName = "VW MQB";      // shown on the dashboard
constexpr const char *kDeviceName = "VW";     // default Bluetooth: "VW Audio"
constexpr Bus kBus = BUS_CAN;                 // where the buttons come from
constexpr uint32_t kBitrate = 500000;         // CAN only, 0 = auto-detect
constexpr Radio kRadio = RADIO_NONE;          // CD-changer emulation

constexpr uint32_t kButtonId = 0x5BF;         // frame with the buttons (example)
constexpr ButtonBit kButtons[] = {
    BtnEq(BTN_NEXT, 0, 0xFF, 0x02),           // byte 0 == 0x02
    BtnEq(BTN_PREV, 0, 0xFF, 0x03),
    Btn(BTN_PHONE, 1, 0x10),                  // byte 1 bit 4 set
};
constexpr Match kButtonFault[] = {};          // frames to ignore
constexpr Field kFields[] = {};               // dashboard values
constexpr CanFrame kBenchFrames[] = {};       // fake frames for bench tests
}  // namespace car
```

| Line | Values |
|---|---|
| `kBus` | `BUS_CAN`; `BUS_NONE` (no buttons, audio only); `BUS_IBUS` (untested); `BUS_LIN` (planned) |
| `kBitrate` | `100000`, `125000`, `250000`, `500000`, or `0` = auto-detect. Ignored if not CAN |
| `kRadio` | `RADIO_NONE` (radio has AUX); `RADIO_IBUS_CDC` (untested); `RADIO_VW_CDC` (planned) |
| `kButtonId` | CAN ID of the button frame. I-Bus: `(source << 16) \| (destination << 8) \| command`, e.g. `0x50C83B` |
| `kButtons` | `Btn(button, byte, mask)`: the button has its own bit(s). `BtnEq(button, byte, mask, value)`: the byte holds a button code |
| `kButtonFault` | `{byte, mask, value}` patterns of frames to skip, e.g. BMW `{0, 0xFF, 0xFF}` |
| `kFields` | dashboard values, see [Dashboard values](#dashboard-values) |
| `kBenchFrames` | frames sent with `-DBENCH_FAKE_CAN=1`, e.g. the idle button frame |

Buttons: `BTN_NEXT`, `BTN_PREV`, `BTN_PHONE` (hold 2 s = Wi-Fi), `BTN_VOICE`.
`BTN_VOL_UP`/`BTN_VOL_DOWN` are decoded but left to the radio.

Code shared by one brand goes in the brand folder and is included by its cars
(e.g. `cars/bmw/mfl.h` holds the BMW buttons).

## 2. Find the buttons (CAN)

Known IDs for VW/Audi, Ford, Toyota and Mercedes (unverified):
[car-research.md](car-research.md).

1.  Tap the CAN bus with the steering-wheel buttons (often behind the radio;
    check a wiring diagram). Wiring as in the README.
2.  Flash the `sniff` env. It auto-detects the bitrate, starts Wi-Fi at boot
    and never transmits.

    ``` sh
    pio run -e sniff -t upload
    pio device monitor -e sniff     # prints "CAN: detected ... bit/s"
    ```

3.  Join the Wi-Fi from `include/secrets.h`, open `http://192.168.4.1/can`.
4.  Press each button and watch which ID changes: note the byte, the bits and
    the idle value.

DBC files ([opendbc](https://github.com/commaai/opendbc)) or forums often
already list the button frame.

## 3. Add an env

In `platformio.ini`:

``` ini
[env:vw_mqb]
extends = esp32                                   ; or c3 (BLE keys)
build_flags = ${esp32.build_flags} -DCAR=\"vw/mqb.h\"
```

## 4. Test and share

1.  `pio run -e vw_mqb -t upload`, pair the phone, press the buttons.
2.  Add a row to the README's supported-cars table (Working / Untested).

## Special cases

-   **No steering-wheel buttons:** `kBus = BUS_NONE`, empty lists (see
    `cars/generic/audio_only.h`), or just use the `audio_only` env.
-   **No AUX input:** set `kRadio` to the radio's CD-changer protocol and wire
    the DAC to the CD-changer audio pins (BMW I-Bus untested; VW planned).
-   **I-Bus cars (BMW E38/E39/E46/E53, untested):** `kBus = BUS_IBUS`,
    `kRadio = RADIO_IBUS_CDC`. Messages are matched like CAN frames with
    `id = (source << 16) | (destination << 8) | command` and data = the
    bytes after the command. Example: `cars/bmw/ibus.h`. In CD mode the radio
    sends the steering-wheel Next/Prev to the CD changer itself, so map only
    buttons it ignores (e.g. Voice).

## Dashboard values

One line per value:

``` cpp
constexpr Field kFields[] = {
    // label    unit    id     start bits order scale     offset decimals gauge
    {"Speed", "km/h", 0x1B4, 0,    12,  LE,   1 / 16.0f, 0,     0,       {0, 260, 0, 0}},
};
```

The optional `gauge` is `{min, max, warnLow, warnHigh}`: the gauge layout
draws a dial from min to max, and the value turns the warning colour below
warnLow or above warnHigh (`{40, 130, -99, 110}` = coolant above 110 °C).
Leave it out for a plain number.

`value = raw * scale + offset`; raw values with all bits set count as "not
available". Byte order and start bits: see `cars/car.h`. For anything else
(e.g. two tanks added together), pass a custom function after the gauge
(see `decodeFuel` in `cars/bmw/kcan.h`).
