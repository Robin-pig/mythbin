#ifndef SENSOR_READER_H
#define SENSOR_READER_H

#include <stdint.h>
#include <stdbool.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Sensor reading data structure
 */
typedef struct {
    float temperature;
    float humidity;
    uint64_t timestamp_ms;
    bool valid;
} sensor_reading_t;

/**
 * @brief Initialize sensor reader
 * @return ESP_OK on success
 */
esp_err_t sensor_reader_init(void);

/**
 * @brief Read sensor data (blocking)
 * @param reading Pointer to store reading
 * @return ESP_OK on success
 */
esp_err_t sensor_reader_read(sensor_reading_t *reading);

/**
 * @brief Get latest reading from queue (non-blocking)
 * @param reading Pointer to store reading
 * @param timeout_ms Timeout in ms, 0 for non-blocking
 * @return ESP_OK if data available, ESP_ERR_TIMEOUT if not
 */
esp_err_t sensor_reader_get_latest(sensor_reading_t *reading, uint32_t timeout_ms);

/**
 * @brief Check if sensor reader is operational
 * @return true if sensor is working
 */
bool sensor_reader_is_operational(void);

#ifdef __cplusplus
}
#endif

#endif // SENSOR_READER_H
