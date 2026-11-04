#pragma once
// CD-changer emulation for radios without AUX: the radio sees a CD changer,
// switches its CD-changer audio input on (wire the DAC there) and sends its
// track commands, which become actions like the steering-wheel buttons.
// The protocol is chosen by the car file (kRadio); one .cpp per protocol.
//
// I-Bus CDC notes (CDC 0x18, radio 0x68):
//   radio -> CDC request  68 .. 18 38 <cmd> <param>
//     cmd 00 status, 01 stop, 02 pause, 03 play, 04 seek,
//         05 change track (some radios), 06 change disc, 07 scan, 08 random,
//         0A change track
//   CDC -> radio status   18 .. 68 39 <status> <function> ...
//     status 00 stop, 01 pause, 02 playing, 03 ffwd, 04 frev, 07 end, 08 loading
//     function 02 not playing, 09 playing, 0C pause
#include "car.h"
#include "output/output.h"
#include "ibus.h"

using RadioActionFn = void (*)(const char *label, Action a);

void radioBegin(Radio radio, RadioActionFn onAction);
// Every I-Bus message (BUS_IBUS cars), from the I-Bus task.
void radioOnIbus(const IbusMessage &m);
// Runs radio-requested actions; call from the main loop.
void radioLoop();
