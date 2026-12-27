# Car Bluetooth Media Bridge

[![Road tested on BMW E92 and E87](https://img.shields.io/badge/Road%20tested-BMW%20E92%20%26%20E87-success?style=flat-square)](#real-world-performance)
[![Audio: 44.1 kHz](https://img.shields.io/badge/Audio-44.1%20kHz-blue?style=flat-square)](#real-world-performance)
[![PSRAM not required](https://img.shields.io/badge/PSRAM-Not%20required-success?style=flat-square)](#memory-use)

Stream music from your phone through the factory AUX input and control it
with the steering-wheel buttons. The ESP32 listens to the car's CAN bus
without transmitting. No phone app is required.

The ESP32-WROOM-32 runs Bluetooth audio and the Wi-Fi dashboard together
[without PSRAM](#memory-use).

```text
Phone ── Bluetooth ──► ESP32 ── I2S ──► PCM5102A ──► AUX
                         ▲
Steering-wheel buttons ──┘ via CAN transceiver
```

## Choose your firmware

| Car | PlatformIO environment | Status |
|---|---|---|
| BMW E9x, E8x, E6x, E7x, E84, E89 | `bmw_kcan` | Buttons tested on E92 and E87 |
| BMW F30–F36 | `bmw_kcan2` | Untested |
| BMW E46, E39, E38, E53, E83, E85/E86 | `bmw_ibus` | Untested, requires I-Bus hardware |
| VW Golf 5/6, Jetta, Passat B6/B7/CC, Touran, Tiguan, Scirocco, Caddy | `vw_pq` | Untested |
| VW Golf 7, Audi A3 8V, SEAT Leon 5F, Skoda Octavia 3 | `vw_mqb` | Untested |
| Any car with AUX, no steering-wheel controls | `audio_only` | No CAN required |

## Quick start

1. Follow the [wiring guide](docs/wiring.md) for the ESP32-WROOM-32,
   PCM5102A, CAN transceiver and fused 12 V to 5 V supply.
   **CAN RX is GPIO32. Never connect a 5 V CRX signal directly.**
2. Install [PlatformIO](https://platformio.org/). Copy `include/secrets.example.h`
   to `include/secrets.h` and set the Wi-Fi and update passwords.
3. Connect over USB and run `pio run -e bmw_kcan -t upload` from the project
   root. Replace `bmw_kcan` with your environment above. The first build
   takes several minutes. Use USB whenever the partition table changes.
4. Select AUX on the radio and pair your phone with **BMW Audio** on the
   BMW build. The WROOM remembers up to five phones and tries the most
   recently connected one first.

See [Build and flash commands](docs/commands.md) for all targets, bench builds,
USB port selection and wireless updates.

## Steering-wheel controls

| Button | Action |
|---|---|
| Tap Next / Previous | Skip tracks |
| Hold Next / Previous for 750 ms | Fast-forward / rewind until release |
| Voice | Play / pause |
| Hold Phone for 2 seconds | Toggle dashboard Wi-Fi (short taps ignored) |
| Volume | Stays with the factory radio |

Seeking requires a WROOM build and a phone app that supports Bluetooth
seeking. C3 builds keep the original skip-on-press behavior.

## Dashboard

[Try the dashboard simulator](https://notiren.github.io/car-bluetooth-media-bridge/)
without an ESP32. Open **Settings** to switch between mixed driving, idle and
highway, change layouts and themes, or show raw BMW K-CAN bytes. The readings
and player controls are simulated in your browser; no audio plays.

Hold Phone for 2 seconds (`audio_only` starts Wi-Fi automatically), join
the bridge's network and open [192.168.4.1](http://192.168.4.1).
Wi-Fi turns off after 10 minutes of inactivity.

In **Settings**, choose a layout, theme and sound preset. Enable **Music player**
for track details and playback controls. The player spans the last row below
all vehicle readings in every layout. In **Big focus** (the default), tap any
vehicle reading to enlarge it.
The **Maps button** opens Apple Maps, Google Maps or Waze on your phone.
Auto-play is a separate option.

For wireless updates, pause playback, open [Firmware update](http://192.168.4.1/update)
and sign in as `admin` with your update password. Upload
`.pio/build/<environment>/firmware.bin`.

## Memory use

PlatformIO [rebuilds ESP-IDF](config/esp32.ini) without unused Bluetooth
profiles, IPv6 or NAT. The WROOM build also uses smaller buffers.

| WROOM | Stock framework | Optimized |
|---|---:|---:|
| A2DP receive queue | 25 packets | 10 packets |
| Static Wi-Fi receive buffers | 8 | 2 |
| TCP send buffer | 5,744 B | 2,880 B |
| TCP receive window | 5,760 B | 2,880 B |
| Free RAM (heap) during bench playback | ~4 KB at low points | **61.8 KB median** |

## Real-world performance

We tested a `bmw_kcan` development build in a **BMW E92** with an
ESP32-WROOM-32, PCM5102A DAC and TJA1051 transceiver. The bridge logged
984 ten-second intervals across eight power sessions, all with the Flat EQ preset.

### Reliability

| Metric | Recorded result |
|---|---:|
| Powered time, including idle | 2 h 44 min |
| Estimated playback from PCM byte count | 2 h 23 min |
| Memory allocation failures | 0 |
| Short I2S writes | 0 |
| Full-scale PCM samples | 0 |
| Unexpected reset codes | 0 |

### Audio and memory during steady playback

At 44.1 kHz, 16-bit stereo audio produces 176,400 bytes of decoded PCM per
second. Both configurations averaged **within 0.01% of that rate** without PSRAM.

| Metric | Bluetooth only | Bluetooth + one Wi-Fi client |
|---|---:|---:|
| Steady playback analyzed | 128.7 min | 9.5 min |
| Average PCM throughput | 176,392 B/s | 176,391 B/s |
| Median free heap | 106.3 KB | 57.5 KB |
| Median largest free block | 102.4 KB | 55.3 KB |
| Gaps over 50 ms between completed writes | 2.6/min | 5.7/min |
| Longest gap | 224 ms | 70 ms |

The comparison excludes the first and last intervals of each uninterrupted
playback period with the same connection state. All Wi-Fi playback came
from one session, so the difference in gap rates can't be attributed to
Wi-Fi alone.

> [!NOTE]
> Write timing measures software delivery to I2S, not sound at the speakers.
> A gap between writes doesn't necessarily mean an audible dropout.

## Diagnostics

Uncomment `-DENABLE_DIAGNOSTICS=1` in `platformio.ini` and rebuild. At 115200 baud,
the bridge reports heap, allocation failures, Bluetooth, PCM bytes/s and Wi-Fi
clients every two seconds. Send `s` for minimum free stack per task or `h` for
heap regions.

For timestamped logs, use `python3 tools/serial_log.py PORT` with `pyserial`
installed. Replace `PORT` with your USB device and press Enter after each command.

For bench testing without a car, `-DBENCH_FAKE_CAN=1` replaces bus input with
the selected profile's sample frames. On BMW K-CAN, also enable
`-DBENCH_FAKE_PRESS_MS=8000` to repeat Next, Previous, fast-forward, rewind
and two Voice taps with eight seconds between presses. This controls the
connected phone. Neither option requires diagnostics.

## Adding a car

Use the `sniff` environment to inspect CAN frames at `/can`.
See [Adding a car](docs/adding-a-car.md), [vehicle research](docs/car-research.md)
and [vehicle builds](platformio.ini). Board settings live in
[config/esp32.ini](config/esp32.ini) and [config/esp32c3.ini](config/esp32c3.ini).

BMW CAN references: [opendbc](https://github.com/dzid26/opendbc-BMW-E8x-E9x),
[BlueGenieBMW](https://github.com/BMW-E8x-E9x/BlueGenieBMW),
[ESP32 Bluetooth Media](https://github.com/meyerdominik/ESP32_bluetoothmedia),
[BMW CAN BT](https://github.com/llilakoblock/bmw-e87-e90-can-bt)
and [LoopyBunny](https://www.loopybunny.co.uk/CarPC/k_can.html).
