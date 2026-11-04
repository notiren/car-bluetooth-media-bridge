# Car bus research (cars up to ~2015)

Notes for adding new cars (see [adding-a-car.md](adding-a-car.md)). Collected from public sources; nothing here is tested in a car yet. V = confirmed by sources, U = unverified. Always sniff the car before trusting an ID.

## VW / Audi
- PQ35/PQ46 (Golf 5/6, Passat B6/B7/CC, Touran, Tiguan, Scirocco, Caddy): comfort/infotainment CAN 100k, Quadlock A9 CAN-H / A10 CAN-L.
  0x5C1 DLC4, byte0 key code, 0x00 idle: 01 mode, 02 next, 03 prev, 06 vol+, 07 vol-, 1A phone, 2A voice, 28 OK, 29 back, 2B mute. V
  Dash (infotainment CAN): 0x351 reverse b0=0x02, speed (b2<<8|b1)/200 (or /100?); 0x353 rpm (b2<<8|b1)/4, coolant b3*0.75-48; 0x571 batt 5+0.05*b0; 0x621 fuel b3&0x7F (?)
  Late PQ (some Golf 6, Q3 8U) send 0x5BF instead.
- PQ25 (Polo 6R, Ibiza 6J, Fabia 2): assumed same as PQ35. U
- MQB (Golf 7 2013+, A3 8V, Leon 5F, Octavia 3): 500k infotainment CAN, 0x5BF DLC8 byte0 key: 10 vol+, 11 vol-, 12 vol wheel (byte2 01=+1, 0F=-1), 15 next, 16 prev, 19 voice, 1C phone, 20 mute. V
- Audi A3 8P, A4 B6/B7, TT 8J (Concert/Symphony/Chorus/RNS-E): 100k, 0x5C3 DLC2 byte0 0x39/0x3A, byte1: 02 prev, 03 next, 04 up, 05 down, 08 press, 1C mode. V
  Dash 0x35B rpm (b2<<8|b1)/4, coolant b3*0.75-48; 0x351 speed /200, outside b5/2-50.
- A6 C6, Q7, A4 B8, Q5, A6 C7 (MLB/MMI): buttons unknown. U
- Golf 4 / Passat B5: no CAN at the radio; VW CDC 3-wire SPI protocol only.
- Radios: RCD300/500 no AUX (CDC on Quadlock B6/B11/B12). RCD310 and RNS510 have AUX on B1 L / B7 R / B2 GND. V
- CDC: changer -> radio SPI 62.5 kHz mode1, 8 bytes 34 ~disc ~track min sec mode CF 3C; radio -> changer NEC-like 53 2C cmd ~cmd (1F next, 1E prev, 08 radio mode).

## Ford
- 2004-2011 Quadlock (Focus Mk2, Fiesta Mk6, Transit, C-Max, S-Max, Galaxy, Kuga 1, Mondeo 4): MS-CAN 125k on Quadlock A9/A10 (also OBD 3/11).
  Wheel buttons = resistor ladder on Quadlock B6 (SWC) / B8 (SWC gnd); values unknown.
  Fiesta Mk6: 0x2D5 byte1 0x10 mode, 0x40 seek up, 0x80 seek down (no volume on CAN). V
  Dash: 0x201 rpm u16BE/4, speed u16BE[4..5]*0.01-100; 0x420 coolant b0-40; 0x428 batt b1/10. V (Fiesta)
- 2011-2015 CGEA 1.2 (Focus Mk3, C-Max 2, Kuga 2, Fusion): opendbc 0x083 on MS-CAN 125k:
  byte0 b7 voice, b6 send, b5 next, b4 prev, b3 phone, b2 OK, b1 media, b0 end; byte1 b7 vol+, b6 vol-, b5 mode, b4 mute. DBC V, which cars send it U
  (forums: some Focus Mk3 basic radios use a resistor ladder).
  Dash MS: 0x423 speed u16[0..1]*0.01-100, rpm u16[2..3]*0.25; 0x3C4 coolant b2-60.
- Pre-2004 Ford: ACP CD-changer protocol (RS-485 9600 9-bit).

## Toyota / Lexus
- No CAN steering buttons up to 2015: analog resistor ladder to the head unit.
  20-pin (~2006-2011): SWG 6, SW1 7, SW2 8. 28-pin (2011+): SW1 21, SW2 22, SWG 23, SW3 24.
  SW1: <2.5 ohm next, 330 ohm prev, 1k vol+, 3.1k vol-; SW2: <2.5 mode, 330 on-hook, 1k off-hook, 3.1k voice; idle 100k. V
- AUX on the harness: 20-pin pins 15-19, 28-pin pins 26/28. Prius 2 has none (AVC-LAN only).
- AVC-LAN (IEBus mode 2, ~17 kbit/s): CD-changer emulation as logical 0x63; timing-critical ACK. Open source: PiotrTopa (MIT), Mockingboard (GPL-3).
- HS-CAN 500k dash: 0xB4 speed 16 bit bytes 5-6 *0.01 km/h; 0x1C4 rpm (scale unclear).

## Mercedes
- W203/W209/W211/W219: CAN-B 83.333k (ESP32 TWAI brp 60, tseg1 11, tseg2 4, sjw 4). V
  0x1A8 byte0 bitmask: 0x10 vol+, 0x20 vol-, 0x40 send, 0x80 end; 0x01/0x02 left up/down, 0x04/0x08. Idle 0x00. V
  0x1CA byte0 = cluster page (3 = AUDIO), byte1: 01 next, 02 prev, 10 +, 20 -, 40 send, 80 end. Next/prev only when page = audio. V
  Dash: 0x002 rpm b2..3 BE, coolant b4-40; 0x00C speed b1; 0x016 batt b0*0.1; 0x017 outside b0*0.5-40; 0x090 fuel b0*0.5 %.
- W204/W212/X204 (NTG4): CAN-B 125k, buttons 0x045 bytes 4-5 (values inconsistent). U
- W906 Sprinter: CAN-B 83.3k dash verified (0x00C byte6 fuel L), buttons unknown. W169/W245/W164/W639: unknown.
- Radios: Comand on D2B/MOST optical, so no CAN changer emulation; NTG4 has Media Interface, Audio 20 (GLK) has AUX.

## Design implications
- Need BUS_ANALOG (resistor ladder on an ADC pin with pull-up): Toyota, older Ford, maybe Golf 4.
- Need an 83.333 kbit/s bitrate (Mercedes CAN-B).
- Mercedes 0x1CA needs a page condition (byte0 == 3); 0x1A8 doesn't.
- VW MQB volume wheel: event per step in byte2.

## Sources
Facts only were taken; no code or files were copied. Check each licence before reusing anything.
- commaai/opendbc (MIT): vw_pq, vw_mqb, vw_mlb, ford_cgea1_2_*, toyota_*, mercedes_benz_e350_2010 DBCs
- VW: unemployable/Golf-Mk5-RCD330-CAN-Filter, DSchndr/mfd2plusplus, smartgauges/canbox, noobychris/audi-can-rpi (MIT), korni92/RNS-E-Pi-Control, r00li/CarCluster (GPL-3), walczakp/vw-cdc-emulator-arduino (MIT), tomaskovacik/vwcdpic (GPL-2)
- Ford: roncapat/Ford-Fiesta-MK5-MS-CAN-bus, semteXKG/fiesta-can-bridge, gpatsiaouras/ford-focus-canbus (Apache-2), RCP1990/mk3-focus-can (MIT), ansonl/FordACP-AUX (MIT), fordtransit.org Quadlock pinout
- Toyota: pinoutguide.com head-unit pinouts, PiotrTopa/prius-gen2-avclan (MIT), halleysfifthinc/AVCLAN-Mockingboard (GPL-3)
- Mercedes: rnd-ash/W203-canbus (MIT), rnd-ash/mb-w211-pc (GPL-3), berikobama/vw-crafter-can-ids (MIT), r00li/CarCluster (GPL-3)
