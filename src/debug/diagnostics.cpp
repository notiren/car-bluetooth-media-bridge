#include "diagnostics.h"

#if ENABLE_DIAGNOSTICS
#include <Arduino.h>
#include <atomic>
#include <esp_heap_caps.h>
#include <esp_rom_sys.h>
#include "dashboard/dashboard.h"
#include "output/output.h"
#if ENABLE_DASHBOARD
#include <WiFi.h>
#endif

namespace {
std::atomic<uint32_t> pcmBytes{0};
std::atomic<uint32_t> failures{0};
uint32_t lastReport;

void allocationFailed(size_t size, uint32_t caps, const char *fn) {
    failures.fetch_add(1, std::memory_order_relaxed);
    // Avoid heap allocation and Serial locks in the allocator callback.
    esp_rom_printf("ALLOC FAIL %u B caps 0x%x in %s\n", (unsigned)size, (unsigned)caps, fn ? fn : "?");
}

void printStack(const char *name, TaskHandle_t task) {
    Serial.printf("STACK %-14s min free %u B\n", name, (unsigned)uxTaskGetStackHighWaterMark(task));
}
}  // namespace

void diagnosticsBegin() {
    lastReport = millis();
    if (heap_caps_register_failed_alloc_callback(allocationFailed) != ESP_OK)
        Serial.println("Diagnostics: allocation failure hook unavailable");
}

void diagnosticsPcm(size_t bytes) {
    pcmBytes.fetch_add(bytes, std::memory_order_relaxed);
}

void diagnosticsLoop() {
    const uint32_t now = millis();
    const uint32_t elapsed = now - lastReport;
    if (elapsed < 2000) return;
    lastReport = now;
    const uint32_t bytes = pcmBytes.exchange(0, std::memory_order_relaxed);
    const bool wifi = dashboardWifiOn();
    unsigned clients = 0;
#if ENABLE_DASHBOARD
    if (wifi) clients = WiFi.softAPgetStationNum();
#endif
    constexpr uint32_t caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;
    Serial.printf("BT %s | PCM %lu B/s | Wi-Fi %s clients %u | HEAP free %u min %u big %u"
                  " | DMA free %u big %u | fails %u\n",
                  outputConnected() ? "connected" : "disconnected",
                  (unsigned long)(bytes * 1000ULL / elapsed), wifi ? "on" : "off", clients,
                  (unsigned)heap_caps_get_free_size(caps),
                  (unsigned)heap_caps_get_minimum_free_size(caps),
                  (unsigned)heap_caps_get_largest_free_block(caps),
                  (unsigned)heap_caps_get_free_size(MALLOC_CAP_DMA),
                  (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_DMA),
                  (unsigned)failures.load(std::memory_order_relaxed));
}

void diagnosticsCommand(char command) {
    if (command == 'h') heap_caps_print_heap_info(MALLOC_CAP_8BIT);
    if (command != 's') return;
    printStack("loopTask", nullptr);
    static const char *const tasks[] = {"portal", "can", "ibusrx", "ibus", "fakecan", "BTC_TASK",
                                        "BTU_TASK", "BtAppT", "tiT", "esp_timer", "Tmr Svc"};
    for (const char *name : tasks) {
        if (TaskHandle_t task = xTaskGetHandle(name)) printStack(name, task);
    }
}
#endif
