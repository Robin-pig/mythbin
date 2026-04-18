#ifndef MQTT_COMMANDS_H
#define MQTT_COMMANDS_H

#include <stdint.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Command handler function type
 */
typedef esp_err_t (*command_handler_t)(const char *command_id, const char *params, char *response, size_t response_len);

/**
 * @brief Initialize command handlers
 */
void mqtt_commands_init(void);

/**
 * @brief Handle incoming MQTT command message
 * @param topic MQTT topic
 * @param topic_len Length of topic
 * @param data Command data
 * @param data_len Length of data
 * @return ESP_OK on success
 */
esp_err_t mqtt_commands_handle(const char *topic, int topic_len,
                               const char *data, int data_len);

/**
 * @brief Register a command handler
 * @param command Command name
 * @param handler Handler function
 * @return ESP_OK on success
 */
esp_err_t mqtt_commands_register(const char *command, command_handler_t handler);

/**
 * @brief Unregister a command handler
 * @param command Command name
 * @return ESP_OK on success
 */
esp_err_t mqtt_commands_unregister(const char *command);

#ifdef __cplusplus
}
#endif

#endif // MQTT_COMMANDS_H
