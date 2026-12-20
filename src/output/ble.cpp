// ESP32-C3 (no Bluetooth Classic): buttons go to the phone as BLE HID media
// keys. Audio needs a separate Bluetooth-AUX receiver.
#include "output.h"
#include <NimBLEDevice.h>
#include <NimBLEHIDDevice.h>

namespace {
// Consumer-control report: 1 byte, one bit per key.
enum : uint8_t {
    KEY_NEXT = 1 << 0,
    KEY_PREV = 1 << 1,
    KEY_PLAY_PAUSE = 1 << 2,
};

const uint8_t kReportMap[] = {
    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x03,        //   Report Count (3)
    0x09, 0xB5,        //   Usage (Scan Next Track)
    0x09, 0xB6,        //   Usage (Scan Previous Track)
    0x09, 0xCD,        //   Usage (Play/Pause)
    0x81, 0x02,        //   Input (Data, Var, Abs)
    0x95, 0x05,        //   Report Count (5) padding
    0x81, 0x03,        //   Input (Const)
    0xC0,              // End Collection
};

NimBLECharacteristic *g_input = nullptr;
volatile bool g_connected = false;

class ServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer *, NimBLEConnInfo &) override {
        g_connected = true;
        Serial.println("BLE: phone connected");
    }
    void onDisconnect(NimBLEServer *, NimBLEConnInfo &, int) override {
        g_connected = false;
        Serial.println("BLE: disconnected, advertising again");
        NimBLEDevice::startAdvertising();
    }
};
}  // namespace

void outputBegin(const char *deviceName) {
    static char name[32];
    strlcpy(name, deviceName, sizeof(name));
    // 80 MHz is plenty for CAN + BLE (+ Wi-Fi) and runs cooler than 160 MHz.
    setCpuFrequencyMhz(80);

    NimBLEDevice::init(name);
    NimBLEDevice::setSecurityAuth(true, false, true);  // bonding, no MITM, secure connections
    NimBLEDevice::setSecurityIOCap(BLE_HS_IO_NO_INPUT_OUTPUT);

    NimBLEServer *server = NimBLEDevice::createServer();
    server->setCallbacks(new ServerCallbacks());

    NimBLEHIDDevice *hid = new NimBLEHIDDevice(server);
    g_input = hid->getInputReport(1);
    hid->setManufacturer("DIY");
    hid->setPnp(0x02, 0xE502, 0xA111, 0x0210);
    hid->setHidInfo(0x00, 0x01);
    hid->setReportMap((uint8_t *)kReportMap, sizeof(kReportMap));
    hid->setBatteryLevel(100);

    NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
    adv->setAppearance(0x03C0);  // generic HID (not "keyboard": keeps iOS on-screen keyboard)
    adv->addServiceUUID(hid->getHidService()->getUUID());
    adv->enableScanResponse(true);
    adv->setName(name);  // 2.x no longer adds the name on its own
    adv->start();
    Serial.printf("BLE: advertising as \"%s\"\n", name);
}

void outputLoop(uint32_t) {}
bool outputConnected() { return g_connected; }

void outputSend(Action a) {
    if (!g_input) return;
    // HID media keys only have a toggle, so Play/Pause also send play/pause.
    uint8_t report = a == Action::Next ? KEY_NEXT : a == Action::Prev ? KEY_PREV : KEY_PLAY_PAUSE;
    g_input->setValue(&report, 1);
    g_input->notify();
    delay(30);
    report = 0;
    g_input->setValue(&report, 1);
    g_input->notify();
}

const char *outputName() { return "BLE key"; }
const char *outputKind() { return "Buttons"; }

uint8_t outputFeatures() { return kOutForget; }
void outputSeek(bool, bool) {}
void outputSetEq(uint8_t) {}
void outputSetAutoPlay(bool) {}
void outputSetPlayer(bool) {}
NowPlaying outputNowPlaying() { return {}; }

bool outputForgetPhones() { return NimBLEDevice::deleteAllBonds(); }
