#include "ibus.h"

// UART2 on the classic ESP32; UART1 on chips with two UARTs (ESP32-C3).
#ifndef IBUS_UART
#if SOC_UART_NUM > 2
#define IBUS_UART 2
#else
#define IBUS_UART 1
#endif
#endif

namespace {
constexpr uint32_t kBaud = 9600;
constexpr uint32_t kGapResetMs = 10;   // a gap this long ends a partial message
constexpr uint32_t kIdleBeforeTxMs = 10;
constexpr uint8_t kMaxTries = 3;
constexpr size_t kBufSize = 2 + 255;   // source + length + up to 255 bytes

struct TxMessage {
    uint8_t n;
    uint8_t b[kIbusMaxData + 4];
};

HardwareSerial g_uart(IBUS_UART);
QueueHandle_t g_rxQueue = nullptr;
QueueHandle_t g_txQueue = nullptr;
IbusStatus g_status{};

uint8_t g_buf[kBufSize];
size_t g_n = 0;
uint32_t g_lastByteMs = 0;

// Message being sent: waits for a quiet bus, then for its own echo.
TxMessage g_tx;
bool g_txPending = false;
bool g_txWritten = false;
uint8_t g_txTries = 0;
uint32_t g_txAtMs = 0;  // written at / earliest next try

uint8_t xorOf(const uint8_t *b, size_t n) {
    uint8_t c = 0;
    for (size_t i = 0; i < n; ++i) c ^= b[i];
    return c;
}

void drop(size_t count) {
    memmove(g_buf, g_buf + count, g_n - count);
    g_n -= count;
}

void onMessage(const uint8_t *b, size_t total) {
    if (g_txPending && g_txWritten && total == g_tx.n && memcmp(b, g_tx.b, total) == 0) {
        g_txPending = false;  // own echo: sent cleanly
        g_status.sent++;
        return;
    }
    IbusMessage m;
    m.src = b[0];
    m.dst = b[2];
    const size_t dataLen = total - 4;
    m.len = dataLen > kIbusMaxData ? kIbusMaxData : dataLen;
    memcpy(m.data, b + 3, m.len);
    g_status.received++;
    xQueueSend(g_rxQueue, &m, 0);
}

void onByte(uint8_t byte, uint32_t now) {
    if (g_n > 0 && now - g_lastByteMs > kGapResetMs) g_n = 0;
    g_lastByteMs = now;
    if (g_n >= kBufSize) drop(1);
    g_buf[g_n++] = byte;
    while (g_n >= 2) {
        const size_t total = (size_t)g_buf[1] + 2;
        if (g_buf[1] < 2) {  // needs at least destination + checksum
            drop(1);
            continue;
        }
        if (g_n < total) break;
        if (xorOf(g_buf, total) == 0) {
            onMessage(g_buf, total);
            drop(total);
        } else {
            g_status.badChecksum++;
            drop(1);  // resync
        }
    }
}

void txStep(uint32_t now) {
    if (!g_txPending) {
        if (xQueueReceive(g_txQueue, &g_tx, 0) != pdTRUE) return;
        g_txPending = true;
        g_txWritten = false;
        g_txTries = 0;
        g_txAtMs = now;
    }
    if (!g_txWritten) {
        const bool quiet = g_n == 0 && !g_uart.available() &&
                           now - g_lastByteMs >= kIdleBeforeTxMs &&
                           (int32_t)(now - g_txAtMs) >= 0;
        if (!quiet) return;
        g_uart.write(g_tx.b, g_tx.n);
        g_txWritten = true;
        g_txTries++;
        g_txAtMs = now;
        return;
    }
    // ~1.15 ms per byte at 9600 8E1, plus margin for the echo.
    if (now - g_txAtMs < 30u + 2u * g_tx.n) return;
    if (g_txTries >= kMaxTries) {
        g_status.sendFailed++;
        g_txPending = false;
    } else {
        g_txWritten = false;
        g_txAtMs = now + (esp_random() % 20);  // random back-off after a collision
    }
}

void ibusTask(void *) {
    for (;;) {
        while (g_uart.available()) onByte((uint8_t)g_uart.read(), millis());
        txStep(millis());
        vTaskDelay(1);
    }
}
}  // namespace

bool ibusBegin(int rxPin, int txPin) {
    if (g_rxQueue) return true;
    g_rxQueue = xQueueCreate(32, sizeof(IbusMessage));
    g_txQueue = xQueueCreate(8, sizeof(TxMessage));
    if (g_rxQueue && g_txQueue) {
        g_uart.begin(kBaud, SERIAL_8E1, rxPin, txPin);
        if (xTaskCreate(ibusTask, "ibus", 4096, nullptr, 3, nullptr) == pdPASS) return true;
        g_uart.end();
    }
    if (g_rxQueue) vQueueDelete(g_rxQueue);
    if (g_txQueue) vQueueDelete(g_txQueue);
    g_rxQueue = g_txQueue = nullptr;
    return false;
}

bool ibusRead(IbusMessage &msg, uint32_t timeoutMs) {
    return g_rxQueue && xQueueReceive(g_rxQueue, &msg, pdMS_TO_TICKS(timeoutMs)) == pdTRUE;
}

bool ibusSend(uint8_t src, uint8_t dst, const uint8_t *data, uint8_t len) {
    if (!g_txQueue || len == 0 || len > kIbusMaxData) return false;
    TxMessage t;
    t.b[0] = src;
    t.b[1] = len + 2;
    t.b[2] = dst;
    memcpy(t.b + 3, data, len);
    t.b[3 + len] = xorOf(t.b, 3 + len);
    t.n = len + 4;
    return xQueueSend(g_txQueue, &t, 0) == pdTRUE;
}

void ibusGetStatus(IbusStatus &out) { out = g_status; }
