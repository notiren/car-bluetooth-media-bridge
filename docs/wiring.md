# BMW K-CAN wiring

## Primary build: ESP32-WROOM-32 + TJA1051 module + PCM5102A

Use `bmw_kcan`. The WROOM handles Bluetooth audio, steering-wheel controls
and the Wi-Fi dashboard. No Feasycom module is needed.

```text
BMW K-CAN --> TJA1051 --> ESP32-WROOM-32 <-- Bluetooth --> Phone
                                   |
                                  I2S
                                   v
                               PCM5102A --> BMW AUX
```

| WROOM DevKit | Connect to | Signal |
|---|---|---|
| GPIO17 (TX2) | Not wired to `CTX` on the receive-only module | Reserved by TWAI |
| GPIO32 (D32) | Level-shifted `CRX` (see below) | CAN RX, **not RX2** |
| GPIO26 | PCM5102A `BCK` | I2S bit clock |
| GPIO25 | PCM5102A `LCK` | I2S word select |
| GPIO33 | PCM5102A `DIN` | I2S audio data |

### PCM5102A solder jumpers (both builds)

With power disconnected, check the labels on the DAC breakout. For each
three-pad jumper, bridge the **center pad** to either `L` (GND) or `H`
(3.3 V logic) with solder. Follow the labels, not the physical pad order.

| Jumper | Bridge to | Setting |
|---|---|---|
| `FLT` | `L` | Normal-latency filter |
| `DEMP` | `L` | De-emphasis off |
| `XSMT` | `H` | Audio unmuted |
| `FMT` | `L` | I2S format |

Leave correct factory bridges in place. To change a setting, remove the
old bridge first. **Never bridge all three pads or use 5 V `VIN` for `H`.**
If the board has no labeled jumpers, check its schematic before wiring.

### Purple module with 5 V CRX

The board is marked `NC` on one side and `VIO` on the other. Continuity
to pin 5 does not identify the chip variant. The measured `CRX` was 5 V
even with 3.3 V applied to that pad. **Never wire this CRX directly to GPIO32.**

```text
CRX --- 1 kOhm ---+--- GPIO32
                  |
                2 kOhm
                  |
                 GND
```

This divider gives about 3.33 V at a 5 V input. Check the midpoint against
ground before attaching the ESP32. Use a regulated supply and ensure the
output stays within the GPIO rating across the full supply range.

Confirm the exact variant and module connections before wiring `S` or
`NC/VIO` or connecting to a vehicle. For hardware silent mode:

| Confirmed IC | Pin 5 | Pin 8 `S` | `CRX` to ESP32 |
|---|---|---|---|
| TJA1051T | Leave NC | 5 V | Through divider |
| TJA1051T/3 | `VIO` to 3.3 V | 3.3 V | Direct only if verified 3.3 V |

With the module unpowered and isolated, check for 120 ohms between CAN-H
and CAN-L. Remove the `121` resistor only if confirmed across those lines.
Do not add termination to an already terminated vehicle network.

### Power, CAN and AUX (both builds)

Use a fused, switched automotive supply and a protected 12 V to 5 V buck.
Connect all grounds together. The 5 V connections below assume a DevKit
and a DAC breakout with **5 V-rated inputs**, not bare chips.

| From | To |
|---|---|
| Buck 5 V | DevKit `5V`/`VIN`, PCM5102A `VIN`, TJA1051 pin 3 `VCC` |
| Common ground | DevKit `GND`, PCM5102A `GND`, TJA1051 pin 2 `GND` |
| TJA1051 pins 7 / 6 | Vehicle CAN-H / CAN-L respectively |
| PCM5102A `SCK` | GND (use the DAC's internal PLL) |
| PCM5102A `LOUT` / `ROUT` / `AGND` | AUX tip / ring / sleeve |

- Decouple VCC and, where fitted, VIO with 100 nF each near the chip.
- The TJA1051 is a high-speed CAN transceiver. BMW's 100 kbit/s
  fault-tolerant K-CAN uses a different physical layer. Verify compatibility
  before installation; matching the bitrate alone does not establish it.

## Alternative transceiver: SN65HVD230

Use **3.3 V**, not the TJA1051's 5 V supply. Connect `GND` to common
ground, `CANH` / `CANL` to the matching bus lines, and remove any onboard
120 ohm termination before tapping an already terminated bus.

| SN65HVD230 | WROOM-32 | ESP32-C3 |
|---|---|---|
| `CTX` | GPIO17 | GPIO5 |
| `CRX` | GPIO32 | GPIO4 |

For BLE media keys on the C3, use a separate Bluetooth-AUX receiver and
add an environment with `extends = c3` and `+<output/ble.cpp>` in the
source filter. For native USB boards such as the SuperMini, set
`-DARDUINO_USB_MODE=1 -DARDUINO_USB_CDC_ON_BOOT=1` instead of the
default serial adapter configuration.

## Future alternative: ESP32-C3 + Feasycom FSC-BT1026D

Reference only, not hardware-tested. Use `bmw_kcan_fsc` for UART control.
Use a confirmed TJA1051T/3 with 3.3 V VIO and S. Keep the power, CAN and
AUX connections above, but **replace** the WROOM
signal table with the following wiring. The C3 does not process audio.

```text
BMW K-CAN --> TJA1051T/3 --> ESP32-C3 <-- UART --> FSC-BT1026D <-- Bluetooth --> Phone
                                                       |
                                                      I2S
                                                       v
                                                   PCM5102A --> BMW AUX
```

| ESP32-C3 | Connect to |
|---|---|
| GPIO5 | TJA1051T/3 pin 1 `TXD` |
| GPIO4 | TJA1051T/3 pin 4 `RXD` |
| GPIO7 (TX) | Feasycom pin 14 `BT_RX` |
| GPIO6 (RX) | Feasycom pin 13 `BT_TX` |
| GPIO10 | Feasycom pin 8 `RESET#` (internal pull-up) |
| GPIO3 | Feasycom pin 34 `SYS_CTRL`, with 10 kOhm pull-down to GND |

Use a dedicated regulated 3.3 V supply for Feasycom pins 33 `VBAT_IN`
and 36 `VDD_IO`, **not 5 V**. Ground pins 1, 22, 32, 50 and 52.
Follow the module reference circuit for decoupling and charger connections.
UART is 115200 8N1. Firmware holds `SYS_CTRL` low for 150 ms, then high.

| Feasycom output | PCM5102A input |
|---|---|
| Pin 4 `PCM_CLK` | `BCK` |
| Pin 7 `PCM_SYNC` | `LCK` |
| Pin 6 `PCM_OUT` | `DIN` |

Leave Feasycom pins 5 `PCM_IN` and 9 `PCM_MCLK_OUT` unused. Confirm the
module firmware supports I2S output alongside UART. The bridge does not
configure I2S on the Feasycom yet. With SPDIF disabled, the documented
`AT+I2SCFG=1` selects I2S master, 48 kHz, 16-bit stereo; `AT+I2SCFG=5`
selects 44.1 kHz instead. The WROOM software EQ does not apply to this path.

### References

- [NXP TJA1051](https://www.nxp.com/docs/en/data-sheet/TJA1051.pdf)
- [TI PCM5102A](https://www.ti.com/lit/ds/symlink/pcm5102a.pdf)
- [Feasycom FSC-BT1026x pinout and I2S mapping, pages 10-12 and 24](https://document.feasycom.com/docs/datasheet/BT1026D/FSC-BT1026x_Datasheet_EN.pdf)
- [Feasycom I2S commands](https://document.feasycom.com/docs/audio/BT1026_EN/latest/BT1026_programming_user_guide.html#at-i2scfg-get-set-i2s-settings)
