#include "reconnect.h"
#include "wifi_manager.h"
#include "mqtt_client.h"
#include <esp_log.h>
#include <esp_timer.h>

static const char *TAG = "reconnect";

// Configuration
#define RECONNECT_INITIAL_DELAY_MS     1000
#define RECONNECT_MAX_DELAY_MS         60000
#define RECONNECT_BACKOFF_MULTIPLIER   2
#define RECONNECT_MAX_WIFI_ATTEMPTS    10
#define RECONNECT_MAX_MQTT_ATTEMPTS    20

// State
static reconnect_state_t s_state = RECONNECT_STATE_IDLE;
static uint32_t s_wifi_attempts = 0;
static uint32_t s_mqtt_attempts = 0;
static uint64_t s_last_reconnect_time = 0;
static uint32_t s_current_delay_ms = RECONNECT_INITIAL_DELAY_MS;
static bool s_wifi_requested = false;
static bool s_mqtt_requested = false;

esp_err_t reconnect_init(void)
{
    s_state = RECONNECT_STATE_IDLE;
    s_wifi_attempts = 0;
    s_mqtt_attempts = 0;
    s_current_delay_ms = RECONNECT_INITIAL_DELAY_MS;
    s_wifi_requested = false;
    s_mqtt_requested = false;

    ESP_LOGI(TAG, "Reconnect manager initialized");
    return ESP_OK;
}

void reconnect_wifi_request(void)
{
    if (s_wifi_attempts >= RECONNECT_MAX_WIFI_ATTEMPTS) {
        ESP_LOGW(TAG, "Max WiFi reconnection attempts reached");
        return;
    }

    s_wifi_requested = true;
    s_state = RECONNECT_STATE_PENDING;

    ESP_LOGI(TAG, "WiFi reconnection requested (attempt %lu)", (unsigned long)(s_wifi_attempts + 1));
}

void reconnect_mqtt_request(void)
{
    if (s_mqtt_attempts >= RECONNECT_MAX_MQTT_ATTEMPTS) {
        ESP_LOGW(TAG, "Max MQTT reconnection attempts reached");
        return;
    }

    s_mqtt_requested = true;
    s_state = RECONNECT_STATE_PENDING;

    ESP_LOGI(TAG, "MQTT reconnection requested (attempt %lu)", (unsigned long)(s_mqtt_attempts + 1));
}

esp_err_t reconnect_process(void)
{
    uint64_t current_time = esp_timer_get_time() / 1000; // ms

    // Check if we need to process reconnection
    if (s_state == RECONNECT_STATE_IDLE || s_state == RECONNECT_STATE_EXPONENTIAL_BACKOFF) {
        // Check if backoff period has elapsed
        if (current_time - s_last_reconnect_time < s_current_delay_ms) {
            return ESP_OK; // Still in backoff
        }

        // Check if any reconnection was requested
        if (!s_wifi_requested && !s_mqtt_requested) {
            return ESP_OK;
        }
    }

    // Process pending requests
    if (s_state == RECONNECT_STATE_PENDING || s_state == RECONNECT_STATE_IDLE) {
        s_state = RECONNECT_STATE_IN_PROGRESS;
        s_last_reconnect_time = current_time;

        // Process WiFi reconnection
        if (s_wifi_requested) {
            s_wifi_requested = false;

            if (!wifi_manager_is_connected()) {
                ESP_LOGI(TAG, "Attempting WiFi reconnection (attempt %lu)",
                         (unsigned long)(s_wifi_attempts + 1));

                esp_err_t ret = wifi_manager_connect(NULL, NULL);
                if (ret != ESP_OK) {
                    ESP_LOGW(TAG, "WiFi reconnect failed: %s", esp_err_to_name(ret));
                    s_wifi_attempts++;
                    s_wifi_requested = true; // Request retry
                } else {
                    s_wifi_attempts = 0; // Reset on successful start
                }
            } else {
                ESP_LOGI(TAG, "WiFi already connected");
                s_wifi_attempts = 0;
            }
        }

        // Process MQTT reconnection
        if (s_mqtt_requested) {
            s_mqtt_requested = false;

            if (!mqtt_client_is_connected()) {
                ESP_LOGI(TAG, "Attempting MQTT reconnection (attempt %lu)",
                         (unsigned long)(s_mqtt_attempts + 1));

                esp_err_t ret = mqtt_client_start();
                if (ret != ESP_OK) {
                    ESP_LOGW(TAG, "MQTT reconnect failed: %s", esp_err_to_name(ret));
                    s_mqtt_attempts++;
                    s_mqtt_requested = true; // Request retry
                } else {
                    s_mqtt_attempts = 0; // Reset on successful start
                }
            } else {
                ESP_LOGI(TAG, "MQTT already connected");
                s_mqtt_attempts = 0;
            }
        }

        // Check if we need exponential backoff
        if (s_wifi_requested || s_mqtt_requested) {
            s_state = RECONNECT_STATE_EXPONENTIAL_BACKOFF;

            // Increase delay for next attempt
            if (s_current_delay_ms < RECONNECT_MAX_DELAY_MS) {
                s_current_delay_ms *= RECONNECT_BACKOFF_MULTIPLIER;
                if (s_current_delay_ms > RECONNECT_MAX_DELAY_MS) {
                    s_current_delay_ms = RECONNECT_MAX_DELAY_MS;
                }
            }

            ESP_LOGI(TAG, "Reconnection backoff: %lu ms", (unsigned long)s_current_delay_ms);
        } else {
            s_state = RECONNECT_STATE_IDLE;
            s_current_delay_ms = RECONNECT_INITIAL_DELAY_MS;
        }

        return ESP_OK;
    }

    return ESP_OK;
}

void reconnect_reset(void)
{
    s_wifi_attempts = 0;
    s_mqtt_attempts = 0;
    s_current_delay_ms = RECONNECT_INITIAL_DELAY_MS;
    s_state = RECONNECT_STATE_IDLE;
    s_wifi_requested = false;
    s_mqtt_requested = false;

    ESP_LOGI(TAG, "Reconnection state reset");
}

reconnect_state_t reconnect_get_state(void)
{
    return s_state;
}

uint32_t reconnect_get_wifi_attempts(void)
{
    return s_wifi_attempts;
}

uint32_t reconnect_get_mqtt_attempts(void)
{
    return s_mqtt_attempts;
}

bool reconnect_is_in_progress(void)
{
    return s_state == RECONNECT_STATE_IN_PROGRESS ||
           s_state == RECONNECT_STATE_EXPONENTIAL_BACKOFF;
}
