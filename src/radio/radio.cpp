#include "radio.h"
#include "ibus_cdc.h"
#include CAR

namespace {
RadioActionFn g_onAction = nullptr;
}  // namespace

void radioBegin(RadioActionFn onAction) {
    switch (car::kRadio) {
        case RADIO_NONE: break;
        case RADIO_IBUS_CDC:
            g_onAction = onAction;
            ibusCdcBegin();
            Serial.println("Radio: I-Bus CD-changer emulation");
            break;
        case RADIO_VW_CDC:
            Serial.println("!! Radio: VW CD-changer emulation not implemented yet");
            break;
    }
}

void radioOnIbus(const IbusMessage &m) {
    if (car::kRadio == RADIO_IBUS_CDC) ibusCdcOnMessage(m);
}

void radioLoop() {
    if (car::kRadio == RADIO_IBUS_CDC) ibusCdcLoop(g_onAction);
}