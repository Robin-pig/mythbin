#include "wifi_manager.h"
#include "reconnect.h"
#include <esp_log.h>
#include <esp_err.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include <esp_event.h>
#include <string.h>

static const char *TAG = "wifi_manager";

static wifi_status_t s_status = WIFI_STATUS_IDLE;
static char s_current_ssid[32] = {0};
static int8_t s_current_rssi = 0;

static bool s_initialized = false;
static esp_netif_t *s_netif = NULL;

esp_err_t wifi_manager_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    // Initialize TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());

    // Create default event loop
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Create default WiFi netif
    s_netif = esp_netif_create_default_wifi_sta();
    if (s_netif == NULL) {
        ESP_LOGE(TAG, "Failed to create netif");
        return ESP_FAIL;
    }

    // WiFi configuration
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register event handler
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                                 &wifi_manager_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                                 &wifi_manager_event_handler, NULL));

    // Set WiFi mode
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    s_initialized = true;
    s_status = WIFI_STATUS_IDLE;

    ESP_LOGI(TAG, "WiFi manager initialized");
    return ESP_OK;
}

esp_err_t wifi_manager_connect(const char *ssid, const char *password)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (ssid == NULL || strlen(ssid) == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    // Store SSID
    strncpy(s_current_ssid, ssid, sizeof(s_current_ssid) - 1);

    wifi_config_t wifi_config = {0};
    strncpy((char *)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);

    if (password != NULL && strlen(password) > 0) {
        strncpy((char *)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);
    }

    // Set configuration
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));

    // Start WiFi
    ESP_ERROR_CHECK(esp_wifi_start());

    // Connect
    esp_err_t ret = esp_wifi_connect();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi connect failed: %s", esp_err_to_name(ret));
        s_status = WIFI_STATUS_FAILED;
        return ret;
    }

    s_status = WIFI_STATUS_CONNECTING;

    ESP_LOGI(TAG, "WiFi connecting to: %s", ssid);
    return ESP_OK;
}

esp_err_t wifi_manager_disconnect(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    esp_err_t ret = esp_wifi_disconnect();
    if (ret != ESP_OK && ret != ESP_ERR_WIFI_NOT_STARTED) {
        ESP_LOGE(TAG, "WiFi disconnect failed: %s", esp_err_to_name(ret));
        return ret;
    }

    s_status = WIFI_STATUS_DISCONNECTED;

    ESP_LOGI(TAG, "WiFi disconnected");
    return ESP_OK;
}

wifi_status_t wifi_manager_get_status(void)
{
    return s_status;
}

bool wifi_manager_is_connected(void)
{
    return s_status == WIFI_STATUS_CONNECTED;
}

int8_t wifi_manager_get_rssi(void)
{
    return s_current_rssi;
}

esp_err_t wifi_manager_get_ssid(char *ssid, size_t len)
{
    if (ssid == NULL || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    if (s_status != WIFI_STATUS_CONNECTED) {
        return ESP_ERR_INVALID_STATE;
    }

    strncpy(ssid, s_current_ssid, len - 1);
    ssid[len - 1] = '\0';

    return ESP_OK;
}

void wifi_manager_event_handler(void *arg, esp_event_base_t event_base,
                                 int32_t event_id, void *event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
        case WIFI_EVENT_STA_START:
            ESP_LOGI(TAG, "WiFi station started");
            break;

        case WIFI_EVENT_STA_CONNECTED:
            ESP_LOGI(TAG, "WiFi connected to AP");
            s_status = WIFI_STATUS_CONNECTING;
            break;

        case WIFI_EVENT_STA_DISCONNECTED: {
            ESP_LOGI(TAG, "WiFi disconnected from AP");
            s_status = WIFI_STATUS_DISCONNECTED;

            wifi_event_sta_disconnected_t *disconn = (wifi_event_sta_disconnected_t *)event_data;
            ESP_LOGI(TAG, "Disconnect reason: %d", disconn->reason);

            // Clear RSSI
            s_current_rssi = 0;

            // Clear system event bits
            extern EventGroupHandle_t xSystemEventGroup;
            if (xSystemEventGroup) {
                xEventGroupClearBits(xSystemEventGroup, WIFI_CONNECTED_BIT);
            }

            // Start reconnect logic
            reconnect_wifi_request();
            break;
        }

        default:
            break;
        }
    } else if (event_base == IP_EVENT) {
        switch (event_id) {
        case IP_EVENT_STA_GOT_IP: {
            ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
            ESP_LOGI(TAG, "Got IP: " IPSTR, IP2STR(&event->ip_info.ip));

            s_status = WIFI_STATUS_CONNECTED;

            // Set system event bit
            extern EventGroupHandle_t xSystemEventGroup;
            if (xSystemEventGroup) {
                xEventGroupSetBits(xSystemEventGroup, WIFI_CONNECTED_BIT);
            }

            // Reset reconnect attempts on successful connection
            reconnect_reset();

            // Get RSSI
            wifi_ap_record_t ap_info;
            if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
                s_current_rssi = ap_info.rssi;
                ESP_LOGI(TAG, "Signal strength: %d dBm", s_current_rssi);
            }
            break;
        }

        case IP_EVENT_STA_LOST_IP:
            ESP_LOGI(TAG, "Lost IP address");
            s_status = WIFI_STATUS_DISCONNECTED;
            break;

        default:
            break;
        }
    }
}
