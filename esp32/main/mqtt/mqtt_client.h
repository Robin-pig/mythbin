#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include <esp_err.h>
#include <mqtt_client.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MQTT_TELEMETRY_TOPIC     "iot/sensors/%s/telemetry"
#define MQTT_STATUS_TOPIC        "iot/sensors/%s/status"
#define MQTT_HEARTBEAT_TOPIC     "iot/sensors/%s/heartbeat"
#define MQTT_COMMANDS_TOPIC      "iot/sensors/%s/commands"
#define MQTT_RESPONSE_TOPIC      "iot/sensors/%s/responses"

// QoS settings
#define MQTT_QOS_0               0
#define MQTT_QOS_1               1
#define MQTT_QOS_2               2

/**
 * @brief MQTT client state
 */
typedef enum {
    MQTT_STATE_DISCONNECTED = 0,
    MQTT_STATE_CONNECTING,
    MQTT_STATE_CONNECTED,
    MQTT_STATE_ERROR
} mqtt_client_state_t;

/**
 * @brief MQTT connection status
 */
typedef struct {
    bool connected;
    mqtt_client_state_t state;
    uint32_t reconnect_count;
    uint64_t last_connected_time;
    uint64_t last_published_time;
} mqtt_status_t;

/**
 * @brief Initialize MQTT client
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_init(void);

/**
 * @brief Start MQTT client (connects to broker)
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_start(void);

/**
 * @brief Stop MQTT client (disconnects)
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_stop(void);

/**
 * @brief Check connection and reconnect if needed
 */
void mqtt_client_check_connection(void);

/**
 * @brief Event handler for MQTT events
 * @param handler_args Handler arguments
 * @param base Event base
 * @param event_id Event ID
 * @param event_data Event data
 * @return ESP_OK on success
 */
esp_err_t mqtt_event_handler(void *handler_args, esp_event_base_t base,
                              int32_t event_id, void *event_data);

/**
 * @brief Publish telemetry data (temperature/humidity)
 * @param temperature Temperature in Celsius
 * @param humidity Humidity in percent
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_publish_telemetry(float temperature, float humidity);

/**
 * @brief Publish status message
 * @param status JSON status string
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_publish_status(const char *status);

/**
 * @brief Publish heartbeat
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_publish_heartbeat(void);

/**
 * @brief Publish response to a command
 * @param command_id Command ID
 * @param response Response JSON string
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_publish_response(const char *command_id, const char *response);

/**
 * @brief Get current MQTT status
 * @param status Pointer to status structure
 * @return ESP_OK on success
 */
esp_err_t mqtt_client_get_status(mqtt_status_t *status);

/**
 * @brief Check if MQTT is connected
 * @return true if connected
 */
bool mqtt_client_is_connected(void);

#ifdef __cplusplus
}
#endif

#endif // MQTT_CLIENT_H
