#ifndef CREDENTIALS_H
#define CREDENTIALS_H

#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CREDENTIALS_WIFI_SSID_MAX_LEN    32
#define CREDENTIALS_WIFI_PASSWORD_MAX_LEN 64
#define CREDENTIALS_MQTT_URL_MAX_LEN      128

/**
 * @brief Structure to hold all credentials
 */
typedef struct {
    char wifi_ssid[CREDENTIALS_WIFI_SSID_MAX_LEN];
    char wifi_password[CREDENTIALS_WIFI_PASSWORD_MAX_LEN];
    char mqtt_broker_url[CREDENTIALS_MQTT_URL_MAX_LEN];
    char mqtt_username[64];
    char mqtt_password[64];
} credentials_t;

/**
 * @brief Get WiFi credentials
 * @param ssid Buffer for SSID
 * @param ssid_len Length of SSID buffer
 * @param password Buffer for password
 * @param password_len Length of password buffer
 * @return ESP_OK on success
 */
esp_err_t get_wifi_credentials(char *ssid, size_t ssid_len,
                                char *password, size_t password_len);

/**
 * @brief Set WiFi credentials
 * @param ssid WiFi SSID
 * @param password WiFi password
 * @return ESP_OK on success
 */
esp_err_t set_wifi_credentials(const char *ssid, const char *password);

/**
 * @brief Get MQTT broker URL
 * @param url Buffer for URL
 * @param len Length of buffer
 * @return ESP_OK on success
 */
esp_err_t get_mqtt_broker_url(char *url, size_t len);

/**
 * @brief Set MQTT broker URL
 * @param url MQTT broker URL
 * @return ESP_OK on success
 */
esp_err_t set_mqtt_broker_url(const char *url);

/**
 * @brief Get MQTT credentials (username/password)
 * @param username Buffer for username
 * @param username_len Length of username buffer
 * @param password Buffer for password
 * @param password_len Length of password buffer
 * @return ESP_OK on success
 */
esp_err_t get_mqtt_credentials(char *username, size_t username_len,
                                char *password, size_t password_len);

/**
 * @brief Set MQTT credentials
 * @param username MQTT username
 * @param password MQTT password
 * @return ESP_OK on success
 */
esp_err_t set_mqtt_credentials(const char *username, const char *password);

/**
 * @brief Load credentials from NVS
 * @return ESP_OK on success
 */
esp_err_t credentials_load_from_nvs(void);

/**
 * @brief Save credentials to NVS
 * @return ESP_OK on success
 */
esp_err_t credentials_save_to_nvs(void);

/**
 * @brief Clear all credentials from NVS
 * @return ESP_OK on success
 */
esp_err_t credentials_clear_nvs(void);

/**
 * @brief Initialize credentials subsystem
 * @return ESP_OK on success
 */
esp_err_t credentials_init(void);

#ifdef __cplusplus
}
#endif

#endif // CREDENTIALS_H
