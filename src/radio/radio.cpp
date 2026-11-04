#include "radio.h"
#include "ibus_cdc.h"

namespace {
Radio g_radio = RADIO_NONE;
RadioActionFn g_onAction = nullptr;
}  // namespace

void radioBegin(Radio radio, RadioActionFn onAction) {
    g_radio = radio;
    g_onAction = onAction;
    switch (radio) {
        case RADIO_NONE: break;
        case RADIO_IBUS_CDC:
            ibusCdcBegin();
            Serial.println("Radio: I-Bus CD-changer emulation");
            break;
        case RADIO_VW_CDC:
            Serial.println("!! Radio: VW CD-changer emulation not implemented yet");
            g_radio = RADIO_NONE;
            break;
    }
}

void radioOnIbus(const IbusMessage &m) {
    if (g_radio == RADIO_IBUS_CDC) ibusCdcOnMessage(m);
}

void radioLoop() {
    if (g_radio == RADIO_IBUS_CDC) ibusCdcLoop(g_onAction);
}