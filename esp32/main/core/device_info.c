#include "device_info.h"
#include <esp_system.h>
#include <esp_mac.h>
#include <esp_log.h>
#include <esp_efuse.h>
#include <string.h>

static const char *TAG = "device_info";

static char s_device_id[32] = {0};
static char s_device_name[64] = {0};
static uint8_t s_mac[6] = {0};
static bool s_initialized = false;

esp_err_t device_info_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    // Get MAC address
    esp_err_t ret = esp_efuse_mac_get_default(s_mac);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Failed to get EFUSE MAC, using default");
        memset(s_mac, 0xFF, 6);
    }

    // Generate device ID from MAC
    snprintf(s_device_id, sizeof(s_device_id),
             "esp32_%02x%02x%02x%02x%02x%02x",
             s_mac[0], s_mac[1], s_mac[2],
             s_mac[3], s_mac[4], s_mac[5]);

    // Get device name from config or use default
    const char *config_name = CONFIG_DEVICE_NAME;
    if (config_name != NULL && strlen(config_name) > 0) {
        snprintf(s_device_name, sizeof(s_device_name), "%s", config_name);
    } else {
        snprintf(s_device_name, sizeof(s_device_name), "esp32_sensor_%02x%02x", s_mac[4], s_mac[5]);
    }

    ESP_LOGI(TAG, "Device ID: %s", s_device_id);
    ESP_LOGI(TAG, "Device Name: %s", s_device_name);
    ESP_LOGI(TAG, "MAC Address: %02x:%02x:%02x:%02x:%02x:%02x",
             s_mac[0], s_mac[1], s_mac[2], s_mac[3], s_mac[4], s_mac[5]);

    s_initialized = true;
    return ESP_OK;
}

const char* get_device_id(void)
{
    if (!s_initialized) {
        device_info_init();
    }
    return s_device_id;
}

const char* get_device_name(void)
{
    if (!s_initialized) {
        device_info_init();
    }
    return s_device_name;
}

esp_err_t get_device_mac_string(char *mac_str, size_t len)
{
    if (!s_initialized) {
        device_info_init();
    }

    if (mac_str == NULL || len < 18) {
        return ESP_ERR_INVALID_ARG;
    }

    snprintf(mac_str, len, "%02x:%02x:%02x:%02x:%02x:%02x",
             s_mac[0], s_mac[1], s_mac[2],
             s_mac[3], s_mac[4], s_mac[5]);

    return ESP_OK;
}

esp_err_t get_device_mac_bytes(uint8_t *mac)
{
    if (!s_initialized) {
        device_info_init();
    }

    if (mac == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    memcpy(mac, s_mac, 6);
    return ESP_OK;
}
