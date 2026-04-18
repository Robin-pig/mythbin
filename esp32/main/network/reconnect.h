#ifndef RECONNECT_H
#define RECONNECT_H

#include <stdint.h>
#include <stdbool.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

// Reconnection state
typedef enum {
    RECONNECT_STATE_IDLE = 0,
    RECONNECT_STATE_PENDING,
    RECONNECT_STATE_IN_PROGRESS,
    RECONNECT_STATE_EXPONENTIAL_BACKOFF
} reconnect_state_t;

/**
 * @brief Initialize reconnection manager
 * @return ESP_OK on success
 */
esp_err_t reconnect_init(void);

/**
 * @brief Request WiFi reconnection
 */
void reconnect_wifi_request(void);

/**
 * @brief Request MQTT reconnection
 */
void reconnect_mqtt_request(void);

/**
 * @brief Process reconnection (call periodically)
 * @return ESP_OK if reconnection triggered
 */
esp_err_t reconnect_process(void);

/**
 * @brief Reset reconnection state (on successful connection)
 */
void reconnect_reset(void);

/**
 * @brief Get current reconnection state
 * @return Current state
 */
reconnect_state_t reconnect_get_state(void);

/**
 * @brief Get number of WiFi reconnection attempts
 * @return Attempt count
 */
uint32_t reconnect_get_wifi_attempts(void);

/**
 * @brief Get number of MQTT reconnection attempts
 * @return Attempt count
 */
uint32_t reconnect_get_mqtt_attempts(void);

/**
 * @brief Check if reconnection is in progress
 * @return true if reconnecting
 */
bool reconnect_is_in_progress(void);

#ifdef __cplusplus
}
#endif

#endif // RECONNECT_H
