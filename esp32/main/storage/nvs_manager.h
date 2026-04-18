#ifndef NVS_MANAGER_H
#define NVS_MANAGER_H

#include <stdint.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

#define NVS_NAMESPACE "iot_sensor"

/**
 * @brief Initialize NVS manager
 * @return ESP_OK on success
 */
esp_err_t nvs_manager_init(void);

/**
 * @brief Get a string value from NVS
 * @param key Key name
 * @param value Buffer to store value
 * @param len Length of buffer
 * @return ESP_OK on success
 */
esp_err_t nvs_get_string(const char *key, char *value, size_t len);

/**
 * @brief Set a string value in NVS
 * @param key Key name
 * @param value Value to store
 * @return ESP_OK on success
 */
esp_err_t nvs_set_string(const char *key, const char *value);

/**
 * @brief Get an integer value from NVS
 * @param key Key name
 * @param value Pointer to store value
 * @return ESP_OK on success
 */
esp_err_t nvs_get_int(const char *key, int32_t *value);

/**
 * @brief Set an integer value in NVS
 * @param key Key name
 * @param value Value to store
 * @return ESP_OK on success
 */
esp_err_t nvs_set_int(const char *key, int32_t value);

/**
 * @brief Get a blob value from NVS
 * @param key Key name
 * @param value Buffer to store value
 * @param len Length of buffer
 * @param actual_len Actual length read
 * @return ESP_OK on success
 */
esp_err_t nvs_get_blob(const char *key, void *value, size_t len, size_t *actual_len);

/**
 * @brief Set a blob value in NVS
 * @param key Key name
 * @param value Value to store
 * @param len Length of value
 * @return ESP_OK on success
 */
esp_err_t nvs_set_blob(const char *key, const void *value, size_t len);

/**
 * @brief Erase a key from NVS
 * @param key Key name
 * @return ESP_OK on success
 */
esp_err_t nvs_erase_key(const char *key);

/**
 * @brief Commit NVS changes
 * @return ESP_OK on success
 */
esp_err_t nvs_commit(void);

/**
 * @brief Clear all keys in the namespace
 * @return ESP_OK on success
 */
esp_err_t nvs_clear_all(void);

#ifdef __cplusplus
}
#endif

#endif // NVS_MANAGER_H
