#pragma once
// How button presses reach the phone. Exactly one output .cpp is built per
// env: a2dp.cpp (classic ESP32, also plays the audio), feasycom.cpp (any ESP32
// + FSC-BT1026x module that plays the audio) or ble.cpp (ESP32-C3, buttons
// only, audio via a separate Bluetooth-AUX receiver).
#include <Arduino.h>

// Play/Pause come from CD-changer emulation (radio play/stop).
enum class Action : uint8_t { Next, Prev, PlayPause, Play, Pause };

void outputBegin(const char *deviceName);  // Bluetooth name, used as-is
bool outputConnected();
void outputSend(Action a);
const char *outputName();  // for logs, e.g. "AVRCP"
const char *outputKind();  // ending of the default name: "Audio" / "Buttons"
