#pragma once
#include <Arduino.h>

// BMW I-Bus / K-Bus (E38/E39/E46/E53/E83/E85): one wire, 9600 baud 8E1,
// through a transceiver (MCP2025, TH3122, ...) on a UART.
//
// Message: source, length, destination, data..., checksum
//   length   = number of bytes after it (destination + data + checksum)
//   checksum = XOR of all bytes before it
//
// The bus is shared and every node hears its own bytes: messages are sent
// only after the bus has been quiet, checked against the echo and retried
// on a collision. Own messages are not returned by ibusRead().

constexpr uint8_t kIbusMaxData = 32;  // longer messages are cut to this

struct IbusMessage {
    uint8_t src;
    uint8_t dst;
    uint8_t len;  // number of data bytes in data[] (command first)
    uint8_t data[kIbusMaxData];
};

// Starts the UART and the I-Bus task. rxPin/txPin go to the transceiver.
bool ibusBegin(int rxPin, int txPin);
// Returns true if a message was received within timeoutMs.
bool ibusRead(IbusMessage &msg, uint32_t timeoutMs);
// Queues a message (data = command + parameters). Safe from any task.
bool ibusSend(uint8_t src, uint8_t dst, const uint8_t *data, uint8_t len);

struct IbusStatus {
    uint32_t received;
    uint32_t sent;
    uint32_t sendFailed;   // no clean echo after all retries
    uint32_t badChecksum;  // noise or collisions
};
void ibusGetStatus(IbusStatus &out);
