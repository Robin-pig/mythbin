#include "dht11.h"
#include <esp_log.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "dht11_driver";

// DHT11 timing specifications
#define DHT11_START_TIME_US       18000   // Start signal low time
#define DHT11_RESPONSE_TIME_US    80      // Response signal time
#define DHT11_BIT_TIME_US         50      // Time for bit 0
#define DHT11_BIT_TIME_LONG_US    120     // Time for bit 1
#define DHT11_RELEASE_TIME_US     50      // Release line time

static esp_err_t dht11_wait_for_level(gpio_num_t pin, int level, uint32_t timeout_us)
{
    uint32_t start = esp_rom_cpu_get_cycle_count();

    while (gpio_get_level(pin) != level) {
        uint32_t elapsed = (esp_rom_cpu_get_cycle_count() - start) / (esp_rom_cpu_get_freq_hz() / 1000000);
        if (elapsed > timeout_us) {
            return ESP_ERR_TIMEOUT;
        }
    }
    return ESP_OK;
}

static esp_err_t dht11_read_bit(gpio_num_t pin)
{
    esp_err_t ret;

    // Wait for high
    ret = dht11_wait_for_level(pin, 1, 100);
    if (ret != ESP_OK) {
        return ret;
    }

    // Measure high pulse duration
    uint32_t start = esp_rom_cpu_get_cycle_count();
    ret = dht11_wait_for_level(pin, 0, 150);
    uint32_t high_time = (esp_rom_cpu_get_cycle_count() - start) / (esp_rom_cpu_get_freq_hz() / 1000000);

    if (ret != ESP_OK) {
        return ret;
    }

    // Bit is 1 if high pulse > 50us
    return (high_time > 50) ? 1 : 0;
}

esp_err_t dht11_init(gpio_num_t pin)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << pin),
        .mode = GPIO_MODE_INPUT_OUT_OD,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "GPIO config failed: %s", esp_err_to_name(ret));
        return ret;
    }

    gpio_set_level(pin, 1);

    ESP_LOGI(TAG, "DHT11 driver initialized on GPIO %d", pin);
    return ESP_OK;
}

esp_err_t dht11_read_data(gpio_num_t pin, float *temperature, float *humidity)
{
    if (temperature == NULL || humidity == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t data[5] = {0};
    esp_err_t ret;

    // Send start signal
    gpio_set_direction(pin, GPIO_MODE_OUTPUT_OD);
    gpio_set_level(pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20));

    gpio_set_level(pin, 1);
    esp_rom_delay_us(30);

    // Switch to input
    gpio_set_direction(pin, GPIO_MODE_INPUT);
    gpio_set_pull_mode(pin, GPIO_PULLUP_ONLY);

    // Wait for DHT response (low)
    ret = dht11_wait_for_level(pin, 0, 100);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "DHT11 no response (low)");
        return ESP_ERR_TIMEOUT;
    }

    // Wait for high
    ret = dht11_wait_for_level(pin, 1, 100);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "DHT11 no response (high)");
        return ESP_ERR_TIMEOUT;
    }

    // Wait for low (data start)
    ret = dht11_wait_for_level(pin, 0, 100);
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "DHT11 data start timeout");
        return ESP_ERR_TIMEOUT;
    }

    // Read 40 bits (5 bytes)
    for (int i = 0; i < 40; i++) {
        int bit = dht11_read_bit(pin);
        if (bit < 0) {
            ESP_LOGW(TAG, "DHT11 bit read error at bit %d", i);
            return ESP_ERR_TIMEOUT;
        }

        int byte_idx = i / 8;
        int bit_idx = 7 - (i % 8);
        if (bit == 1) {
            data[byte_idx] |= (1 << bit_idx);
        }
    }

    // Verify checksum
    uint8_t checksum = data[0] + data[1] + data[2] + data[3];
    if (checksum != data[4]) {
        ESP_LOGW(TAG, "DHT11 checksum mismatch: %02x vs %02x", checksum, data[4]);
        return DHT11_ERROR_CHECKSUM;
    }

    // DHT11 provides integer values
    *humidity = (float)data[0];
    *temperature = (float)data[2];

    ESP_LOGD(TAG, "DHT11: Humidity=%.0f%%, Temp=%.0fC", *humidity, *temperature);

    return ESP_OK;
}
