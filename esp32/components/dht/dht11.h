#ifndef DHT11_DRIVER_H
#define DHT11_DRIVER_H

#include <stdint.h>
#include <esp_err.h>
#include <driver/gpio.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief DHT11 result codes
 */
#define DHT11_OK               0
#define DHT11_ERROR_TIMEOUT   -1
#define DHT11_ERROR_CHECKSUM   -2
#define DHT11_ERROR_NO_DATA    -3

/**
 * @brief Initialize DHT11 sensor on specified GPIO pin
 * @param pin GPIO pin number
 * @return ESP_OK on success
 */
esp_err_t dht11_init(gpio_num_t pin);

/**
 * @brief Read temperature and humidity from DHT11
 * @param pin GPIO pin number
 * @param temperature Pointer to store temperature (Celsius)
 * @param humidity Pointer to store humidity (percent)
 * @return ESP_OK on success
 */
esp_err_t dht11_read_data(gpio_num_t pin, float *temperature, float *humidity);

#ifdef __cplusplus
}
#endif

#endif // DHT11_DRIVER_H
