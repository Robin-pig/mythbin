#ifndef DEVICE_INFO_H
#define DEVICE_INFO_H

#include <stdint.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Get the device's unique identifier (MAC-based)
 * @return Pointer to static device ID string (do not free)
 */
const char* get_device_id(void);

/**
 * @brief Get the device's MAC address as string
 * @param mac_str Buffer to store MAC string (at least 18 bytes)
 * @param len Length of buffer
 * @return ESP_OK on success
 */
esp_err_t get_device_mac_string(char *mac_str, size_t len);

/**
 * @brief Get the device's MAC address as bytes
 * @param mac Buffer to store 6-byte MAC address
 * @return ESP_OK on success
 */
esp_err_t get_device_mac_bytes(uint8_t *mac);

/**
 * @brief Get the device's friendly name from config
 * @return Pointer to static name string (do not free)
 */
const char* get_device_name(void);

/**
 * @brief Initialize device info subsystem
 * @return ESP_OK on success
 */
esp_err_t device_info_init(void);

#ifdef __cplusplus
}
#endif

#endif // DEVICE_INFO_H
