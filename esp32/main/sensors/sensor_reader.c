#include "sensor_reader.h"
#include "dht11.h"
#include <esp_log.h>
#include <esp_timer.h>

static const char *TAG = "sensor_reader";

static bool s_initialized = false;
static sensor_reading_t s_last_reading = {0};
static uint32_t s_read_count = 0;
static uint32_t s_error_count = 0;

esp_err_t sensor_reader_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    // DHT11 is initialized in main.c before sensor reader
    if (!dht11_is_initialized()) {
        ESP_LOGW(TAG, "DHT11 not initialized, sensor may not work");
    }

    s_initialized = true;
    s_last_reading.valid = false;

    ESP_LOGI(TAG, "Sensor reader initialized");
    return ESP_OK;
}

esp_err_t sensor_reader_read(sensor_reading_t *reading)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    float temperature = 0.0f;
    float humidity = 0.0f;

    esp_err_t ret = dht11_read(&temperature, &humidity);

    reading->timestamp_ms = esp_timer_get_time() / 1000;
    reading->valid = false;

    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Sensor read failed: %s", esp_err_to_name(ret));
        s_error_count++;
        return ret;
    }

    reading->temperature = temperature;
    reading->humidity = humidity;
    reading->valid = true;

    // Update last reading
    memcpy(&s_last_reading, reading, sizeof(sensor_reading_t));
    s_read_count++;

    ESP_LOGI(TAG, "Sensor reading #%lu: %.1f°C, %.1f%%",
             (unsigned long)s_read_count, temperature, humidity);

    return ESP_OK;
}

esp_err_t sensor_reader_get_latest(sensor_reading_t *reading, uint32_t timeout_ms)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    if (reading == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (timeout_ms == 0) {
        // Non-blocking - just return last reading
        if (!s_last_reading.valid) {
            return ESP_ERR_NOT_FOUND;
        }
        memcpy(reading, &s_last_reading, sizeof(sensor_reading_t));
        return ESP_OK;
    }

    // With timeout, try to get fresh reading
    uint32_t elapsed = 0;
    const uint32_t interval = 100;

    while (elapsed < timeout_ms) {
        if (s_last_reading.valid) {
            memcpy(reading, &s_last_reading, sizeof(sensor_reading_t));
            return ESP_OK;
        }
        vTaskDelay(pdMS_TO_TICKS(interval));
        elapsed += interval;
    }

    return ESP_ERR_TIMEOUT;
}

bool sensor_reader_is_operational(void)
{
    return s_initialized && s_last_reading.valid && s_error_count < s_read_count;
}
