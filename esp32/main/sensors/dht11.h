#ifndef DHT11_H
#define DHT11_H

#include <stdint.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

#define DHT11_OK                   0
#define DHT11_ERROR_TIMEOUT        -1
#define DHT11_ERROR_CHECKSUM       -2
#define DHT11_ERROR_INVALID_DATA   -3

/**
 * @brief Initialize DHT11 sensor
 * @param pin GPIO pin number
 * @return ESP_OK on success
 */
esp_err_t dht11_init(gpio_num_t pin);

/**
 * @brief Read temperature and humidity from DHT11
 * @param temperature Pointer to store temperature (Celsius)
 * @param humidity Pointer to store humidity (percent)
 * @return ESP_OK on success
 */
esp_err_t dht11_read(float *temperature, float *humidity);

/**
 * @brief Check if DHT11 is initialized
 * @return true if initialized
 */
bool dht11_is_initialized(void);

#ifdef __cplusplus
}
#endif

#endif // DHT11_H
