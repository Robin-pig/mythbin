#ifndef JSON_HELPER_H
#define JSON_HELPER_H

#include <stdint.h>
#include <stddef.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Build telemetry JSON payload
 * @param buffer Buffer to store JSON
 * @param len Length of buffer
 * @param temperature Temperature value
 * @param humidity Humidity value
 * @return Number of bytes written, or -1 on error
 */
int json_build_telemetry(char *buffer, size_t len, float temperature, float humidity);

/**
 * @brief Build heartbeat JSON payload
 * @param buffer Buffer to store JSON
 * @param len Length of buffer
 * @return Number of bytes written, or -1 on error
 */
int json_build_heartbeat(char *buffer, size_t len);

/**
 * @brief Build command response JSON payload
 * @param buffer Buffer to store JSON
 * @param len Length of buffer
 * @param command_id Command ID
 * @param response Response data
 * @return Number of bytes written, or -1 on error
 */
int json_build_response(char *buffer, size_t len, const char *command_id, const char *response);

/**
 * @brief Parse command JSON
 * @param data Input JSON data
 * @param data_len Length of data
 * @param command Buffer for command name
 * @param command_len Length of command buffer
 * @param command_id Buffer for command ID
 * @param command_id_len Length of command_id buffer
 * @param params Buffer for params
 * @param params_len Length of params buffer
 * @return Number of bytes parsed, or -1 on error
 */
int json_parse_command(const char *data, size_t data_len,
                       char *command, size_t command_len,
                       char *command_id, size_t command_id_len,
                       char *params, size_t params_len);

/**
 * @brief Parse key-value from JSON params string
 * @param params JSON params string
 * @param key Key to find
 * @param value Buffer for value
 * @param value_len Length of value buffer
 * @return Number of bytes written, or -1 on error
 */
int json_parse_key_value(const char *params, const char *key, char *value, size_t value_len);

/**
 * @brief Get JSON string value (safe string copy)
 * @param json JSON string
 * @param key Key to find
 * @param value Buffer for value
 * @param value_len Length of buffer
 * @return ESP_OK on success
 */
esp_err_t json_get_string(const char *json, const char *key, char *value, size_t value_len);

/**
 * @brief Get JSON number value
 * @param json JSON string
 * @param key Key to find
 * @param value Pointer to store value
 * @return ESP_OK on success
 */
esp_err_t json_get_number(const char *json, const char *key, double *value);

#ifdef __cplusplus
}
#endif

#endif // JSON_HELPER_H
