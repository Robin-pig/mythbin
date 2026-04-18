#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include <esp_err.h>
#include <esp_netif_types.h>

#ifdef __cplusplus
extern "C" {
#endif

// WiFi status
typedef enum {
    WIFI_STATUS_IDLE = 0,
    WIFI_STATUS_CONNECTING,
    WIFI_STATUS_CONNECTED,
    WIFI_STATUS_DISCONNECTED,
    WIFI_STATUS_FAILED
} wifi_status_t;

/**
 * @brief Initialize WiFi manager
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_init(void);

/**
 * @brief Connect to WiFi network
 * @param ssid Network SSID
 * @param password Network password
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_connect(const char *ssid, const char *password);

/**
 * @brief Disconnect from WiFi
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_disconnect(void);

/**
 * @brief Get current WiFi status
 * @return WiFi status
 */
wifi_status_t wifi_manager_get_status(void);

/**
 * @brief Check if WiFi is connected
 * @return true if connected
 */
bool wifi_manager_is_connected(void);

/**
 * @brief Get current RSSI
 * @return RSSI value or 0 if not connected
 */
int8_t wifi_manager_get_rssi(void);

/**
 * @brief Get current SSID
 * @param ssid Buffer for SSID
 * @param len Length of buffer
 * @return ESP_OK on success
 */
esp_err_t wifi_manager_get_ssid(char *ssid, size_t len);

/**
 * @brief WiFi event handler
 * @param arg Handler arguments
 * @param event_base Event base
 * @param event_id Event ID
 * @param event_data Event data
 */
void wifi_manager_event_handler(void *arg, esp_event_base_t event_base,
                                 int32_t event_id, void *event_data);

#ifdef __cplusplus
}
#endif

#endif // WIFI_MANAGER_H
