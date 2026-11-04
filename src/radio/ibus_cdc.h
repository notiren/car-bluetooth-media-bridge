#pragma once
// BMW I-Bus CD-changer emulation, used by radio.cpp (RADIO_IBUS_CDC).
#include "radio.h"

void ibusCdcBegin();
void ibusCdcOnMessage(const IbusMessage &m);
void ibusCdcLoop(RadioActionFn onAction);
