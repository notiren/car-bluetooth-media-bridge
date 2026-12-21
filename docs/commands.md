# Build and flash commands

Run from the project root after [initial setup](../README.md#quick-start).
Examples use macOS/Linux shells. `pio run` builds only; `-t upload` builds
and flashes over USB. Close any serial monitor before flashing.

## BMW K-CAN (ESP32-WROOM-32, default)

```sh
# List connected devices
pio device list

# Build only
pio run -e bmw_kcan

# Build and flash with automatic port detection
pio run -e bmw_kcan -t upload

# Or specify the port shown by pio device list
pio run -e bmw_kcan -t upload --upload-port /dev/cu.usbserial-0001
```

## Bench test: Bluetooth + Wi-Fi + simulated CAN

Starts the dashboard at boot, replaces real bus input with simulated readings
and enables heap diagnostics. Automatic button presses stay off. The flags
apply only to the command they prefix.

```sh
# Build only
PLATFORMIO_BUILD_FLAGS='-DDASH_WIFI_AT_BOOT=1 -DBENCH_FAKE_CAN=1 -DENABLE_DIAGNOSTICS=1' pio run -e bmw_kcan

# Build and flash
PLATFORMIO_BUILD_FLAGS='-DDASH_WIFI_AT_BOOT=1 -DBENCH_FAKE_CAN=1 -DENABLE_DIAGNOSTICS=1' pio run -e bmw_kcan -t upload
```

**Before driving**, flash the normal firmware to restore real CAN input:

```sh
pio run -e bmw_kcan -t upload
```

## All targets

Choose the row for your hardware. Only `bmw_kcan_fsc` uses the ESP32-C3;
all other targets use the WROOM.

| Target | Build only | Build and flash over USB |
| --- | --- | --- |
| BMW K-CAN | `pio run -e bmw_kcan` | `pio run -e bmw_kcan -t upload` |
| BMW K-CAN2 | `pio run -e bmw_kcan2` | `pio run -e bmw_kcan2 -t upload` |
| BMW K-CAN, C3 + FSC-BT1026D | `pio run -e bmw_kcan_fsc` | `pio run -e bmw_kcan_fsc -t upload` |
| BMW I-Bus | `pio run -e bmw_ibus` | `pio run -e bmw_ibus -t upload` |
| VW PQ | `pio run -e vw_pq` | `pio run -e vw_pq -t upload` |
| VW MQB | `pio run -e vw_mqb` | `pio run -e vw_mqb -t upload` |
| CAN sniffer | `pio run -e sniff` | `pio run -e sniff -t upload` |
| Audio only, no CAN | `pio run -e audio_only` | `pio run -e audio_only -t upload` |

`bmw_kcan` keeps Bluetooth playback and AVRCP but omits A2DP transmit,
PPP, network loopback, mDNS lookup, runtime statistics, error names and flash
crash dumps. It reduces the DNS cache and the Arduino loop, TCP/IP and ESP
timer stacks. Switching targets can trigger a full SDK rebuild.

## Wireless update (OTA)

Use USB for the first flash or after partition changes. Otherwise:

1. Run the **build only** command for your target. Normal and bench builds
   overwrite the same file, so build the intended version before uploading.
2. Pause playback, connect to the bridge Wi-Fi and open
   [Firmware update](http://192.168.4.1/update).
3. Upload `.pio/build/<environment>/firmware.bin`, for example
   `.pio/build/bmw_kcan/firmware.bin`. Do not use `firmware.factory.bin` for OTA.

## Serial monitor and diagnostics

```sh
# Monitor at 115200 baud (Ctrl+C to exit)
pio device monitor -e bmw_kcan -p /dev/cu.usbserial-0001

# Or capture timestamped output with pyserial installed
python3 tools/serial_log.py /dev/cu.usbserial-0001
```

Opening serial can reset the board. With diagnostics enabled, send `s` for
minimum free stack per task or `h` for heap regions.

## Clean rebuild

Use this if cached build files cause problems. Cleaning does not erase the board.

```sh
pio run -e bmw_kcan -t clean
pio run -e bmw_kcan
```
