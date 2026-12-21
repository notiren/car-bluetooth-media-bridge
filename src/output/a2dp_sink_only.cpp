#include <esp_a2dp_api.h>

// ESP32-A2DP's shared end() references both roles, even on a sink-only build.
extern "C" esp_err_t esp_a2d_source_deinit(void) {
    return ESP_ERR_NOT_SUPPORTED;
}
