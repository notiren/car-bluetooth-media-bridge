# Car Bluetooth Media Bridge

Bluetooth audio for cars without it, controlled from the steering-wheel
buttons. An ESP32 reads the buttons from the car's CAN bus (listen-only) and
plays the phone's music to the AUX input.

``` text
Phone ─A2DP─► ESP32 ─I2S─► PCM5102 ─► AUX ─► car speakers
  ▲             │ ▲
  └────AVRCP────┘ └─ SN65HVD230 ◄─ CAN bus ◄─ steering-wheel buttons
```

Firmware **2.0**.

## Supported cars

| Car | Env | Bus | Status |
|---|---|---|---|
| BMW E9x, E8x, E6x, E7x, E84, E89 | `bmw_kcan` | K-CAN 100k | Working |
| BMW F30/F31/F32/F33/F34/F36 | `bmw_kcan2` | K-CAN2 500k | Untested |
| BMW E46, E39, E38, E53, E83, E85/E86 | `bmw_ibus` | I-Bus | Untested |
| VW Golf 5/6, Jetta, Passat B6/B7/CC, Touran, Tiguan, Scirocco, Caddy | `vw_pq` | CAN 100k | Untested |
| VW Golf 7, Audi A3 8V, Seat Leon 5F, Skoda Octavia 3 (MQB) | `vw_mqb` | CAN 500k | Untested |
| Any car without buttons | `audio_only` | none | Audio only |
| Your car? | `sniff` | | [Add it](docs/adding-a-car.md) |

One firmware per car family (same bus messages); the Bluetooth name is set
per car on the dashboard's settings page. Needs steering-wheel media buttons.

## Hardware

-   ESP32 DevKit (WROOM-32)
-   SN65HVD230 CAN transceiver
-   PCM5102A DAC
-   Buck 12 V → 5 V, fuse 1–2 A

| From | To | Note |
|---|---|---|
| Car +12 V | Fuse 1–2 A → Buck IN+ | Switched 12 V avoids battery drain |
| Car GND | Buck IN− | |
| Buck 5 V | ESP32 `VIN`, PCM5102 `VIN` | |
| Buck GND | ESP32 `GND`, PCM5102 `GND`, SN65HVD230 `GND` | Common ground |
| ESP32 `3V3` | SN65HVD230 `3V3` | |
| SN65HVD230 `CTX` | ESP32 GPIO17 | CAN TX |
| SN65HVD230 `CRX` | ESP32 GPIO16 | CAN RX |
| SN65HVD230 `CANH` / `CANL` | Car CAN high / low | BMW: K-CAN behind the radio, green / orange |
| PCM5102 `BCK` | ESP32 GPIO26 | I2S bit clock |
| PCM5102 `LCK` | ESP32 GPIO25 | I2S word select |
| PCM5102 `DIN` | ESP32 GPIO33 | I2S data |
| PCM5102 `SCK` | GND | DAC makes its own clock |
| PCM5102 `LOUT`/`ROUT`/`AGND` | AUX input | |

-   Remove the SN65HVD230's 120 Ω resistor.
-   PCM5102 jumpers: `FLT`/`DEMP`/`FMT` low, `XSMT` high.
-   CAN is **listen-only**; the firmware never transmits.

## Setup

``` powershell
pip install platformio
copy include\secrets.example.h include\secrets.h   # set the passwords
pio run -e bmw_kcan -t upload                      # env from the table above
pio device monitor -e bmw_kcan
```

Ignition on, pair "BMW Audio" (rename it to anything, e.g. "BMW E91", on the
dashboard's `/settings` page), press the buttons:
serial prints `NEXT -> AVRCP`.

| Button | Action |
|---|---|
| Next / Previous | Next / previous track |
| Telephone | Play/Pause |
| Voice | Play/Pause; hold 2 s = Wi-Fi on/off |
| Volume | (factory radio) |

## Wi-Fi dashboard

Hold Voice 2 s, join the Wi-Fi from `secrets.h`, open `http://192.168.4.1`:
car values, settings (`/settings`: Bluetooth name), CAN sniffer (`/can`) and
OTA updates (`/update`, user `admin`).
Turns off after 10 min. Turn Wi-Fi off if music stutters.

``` sh
curl -u admin -F "firmware=@.pio/build/bmw_kcan/firmware.bin" http://192.168.4.1/update
```

Flags: `-DENABLE_DASHBOARD=0` (no Wi-Fi), `-DBENCH_FAKE_CAN=1` (fake frames).
Upgrading from before 1.6: flash once over USB (new partition table).

## Alternative: ESP32-C3

Buttons as BLE media keys ("<car> Buttons"); an existing Bluetooth-AUX
receiver plays the music. Add an env with `extends = c3` and
`+<output/ble.cpp>` (see `platformio.ini`).

| From | To | Note |
|---|---|---|
| Buck 5 V | C3 `5V` | |
| Buck GND | C3 `GND`, SN65HVD230 `GND` | Common ground |
| C3 `3V3` | SN65HVD230 `3V3` | |
| SN65HVD230 `CTX` | C3 GPIO5 | CAN TX |
| SN65HVD230 `CRX` | C3 GPIO4 | CAN RX |
| SN65HVD230 `CANH` / `CANL` | Car CAN high / low | |

Native-USB C3 boards (e.g. SuperMini): set `-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1`.

## Project layout

``` text
cars/          one header per car family: bitrate, button bits, dashboard values
  car.h          the format
  bmw/           kcan.h (E-series), kcan2.h (F-series), ibus.h (E46/E39...), mfl.h
  vw/            pq.h (Golf 5/6 era), mqb.h (Golf 7 era)
  generic/       sniff.h (bitrate auto-detect), audio_only.h (no CAN)
src/           the app: main, buttons, dashboard, settings, generic decoder
  output/        a2dp.cpp (ESP32 audio), feasycom.cpp (FSC module) or ble.cpp (C3 media keys)
  radio/         CD-changer emulation for radios without AUX (I-Bus; VW planned)
lib/           reusable ESP32 parts: can_bus, ibus, web_portal, can_sniffer, watchdog
docs/          adding-a-car.md, car-research.md
```

## Roadmap

-   More cars ([adding a car](docs/adding-a-car.md))
-   Test I-Bus CD-changer emulation in an E46; VW CD-changer emulation
-   Custom PCB with protected 12 V input

## Changelog

-   **2.0**: Multi-car: car families as data files (`cars/`), one firmware
    per family, Bluetooth name on `/settings`, `sniff` env with bitrate
    auto-detect, BMW F-series and I-Bus/CD-changer emulation (untested),
    VW PQ/MQB (untested), reusable `lib/`.
-   **1.6**: ESP32 + PCM5102 is the main build; dashboard/OTA on both; C3 on TWAI.
-   **1.5**: Cleanup, watchdog, OTA via `/update` only.
-   **1.4**: CAN sniffer, cooler C3.
-   **1.3**: Wi-Fi dashboard and OTA.

## References

-   <https://github.com/dzid26/opendbc-BMW-E8x-E9x>: DBC
    (`opendbc/dbc/bmw_e9x_e8x.dbc`) with the 0x1D6 definition.
-   <https://github.com/BMW-E8x-E9x/BlueGenieBMW>: E9x, MCP2515 on K-CAN
    behind the radio, Bluetooth module controlled over UART.
-   <https://github.com/meyerdominik/ESP32_bluetoothmedia>: E87, classic
    ESP32 A2DP sink + PCM5102 + K-CAN. Confirms the button codes.
-   <https://github.com/llilakoblock/bmw-e87-e90-can-bt>: ESP32-S3 + BLE
    keyboard, plus an E9x CAN ID list.
-   <https://www.loopybunny.co.uk/CarPC/k_can.html>: BMW K-CAN1/K-CAN2 IDs.
