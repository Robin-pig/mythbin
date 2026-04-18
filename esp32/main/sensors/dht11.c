#include "dht11.h"
#include <esp_log.h>
#include <esp_timer.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

static const char *TAG = "dht11";

static gpio_num_t s_dht11_pin = GPIO_NUM_NC;
static bool s_initialized = false;

// DHT11 timing constants
#define DHT11_START_SIGNAL_US      18000
#define DHT11_RESPONSE_US         80
#define DHT11_BIT_0_US            50
#define DHT11_BIT_1_US            120
#define DHT11_RELEASE_US          50

// Helper function for microsecond delay (blocking)
static void dht11_delay_us(uint32_t us)
{
    esp_rom_delay_us(us);
}

// Helper to read a single bit
static int dht11_read_bit(void)
{
    uint32_t low_time = 0;
    uint32_t high_time = 0;

    // Wait for rising edge (or start of data)
    // GPIO interrupt could be used here, but simple polling for reliability

    // Wait for pin to go HIGH
    uint64_t start = esp_timer_get_time();
    while (gpio_get_level(s_dht11_pin) == 0) {
        if (esp_timer_get_time() - start > 100) {
            return -1; // Timeout waiting for high
        }
    }

    // Measure high pulse width
    start = esp_timer_get_time();
    while (gpio_get_level(s_dht11_pin) == 1) {
        if (esp_timer_get_time() - start > 150) {
            return -1; // Timeout waiting for low
        }
        high_time = esp_timer_get_time() - start;
    }

    // Bit is 0 if high pulse is short, 1 if long
    return (high_time > 50) ? 1 : 0;
}

esp_err_t dht11_init(gpio_num_t pin)
{
    if (s_initialized && s_dht11_pin == pin) {
        return ESP_OK;
    }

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

    // Disable pull-up to allow external pull-up or sensor's pull-up
    // Some DHT11 modules have built-in pull-up

    s_dht11_pin = pin;
    s_initialized = true;

    ESP_LOGI(TAG, "DHT11 initialized on GPIO %d", pin);
    return ESP_OK;
}

esp_err_t dht11_read(float *temperature, float *humidity)
{
    if (!s_initialized) {
        ESP_LOGE(TAG, "DHT11 not initialized");
        return ESP_ERR_INVALID_STATE;
    }

    if (temperature == NULL || humidity == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t data[5] = {0};
    int bit_value = 0;

    // Send start signal
    gpio_set_direction(s_dht11_pin, GPIO_MODE_OUTPUT_OD);
    gpio_set_pull_mode(s_dht11_pin, GPIO_PULLUP_ONLY);

    // Pull low for 18ms
    gpio_set_level(s_dht11_pin, 0);
    vTaskDelay(pdMS_TO_TICKS(20)); // Slightly more than 18ms to be safe

    // Release and switch to input
    gpio_set_level(s_dht11_pin, 1);
    esp_rom_delay_us(30); // Small delay before switching to input

    gpio_set_direction(s_dht11_pin, GPIO_MODE_INPUT);
    gpio_set_pull_mode(s_dht11_pin, GPIO_PULLUP_ONLY);

    // Wait for DHT response
    uint64_t start = esp_timer_get_time();

    // Wait for low (response signal)
    while (gpio_get_level(s_dht11_pin) == 1) {
        if (esp_timer_get_time() - start > 100) {
            ESP_LOGW(TAG, "DHT11 timeout waiting for response (high)");
            return ESP_ERR_TIMEOUT;
        }
    }

    // Wait for high
    start = esp_timer_get_time();
    while (gpio_get_level(s_dht11_pin) == 0) {
        if (esp_timer_get_time() - start > 100) {
            ESP_LOGW(TAG, "DHT11 timeout waiting for response (low)");
            return ESP_ERR_TIMEOUT;
        }
    }

    // Wait for low again (second part of response)
    start = esp_timer_get_time();
    while (gpio_get_level(s_dht11_pin) == 1) {
        if (esp_timer_get_time() - start > 100) {
            ESP_LOGW(TAG, "DHT11 timeout waiting for data start");
            return ESP_ERR_TIMEOUT;
        }
    }

    // Read 40 bits (5 bytes)
    for (int i = 0; i < 40; i++) {
        // Wait for high
        start = esp_timer_get_time();
        while (gpio_get_level(s_dht11_pin) == 0) {
            if (esp_timer_get_time() - start > 100) {
                ESP_LOGW(TAG, "DHT11 timeout waiting for bit %d", i);
                return ESP_ERR_TIMEOUT;
            }
        }

        // Measure high pulse
        start = esp_timer_get_time();
        while (gpio_get_level(s_dht11_pin) == 1) {
            if (esp_timer_get_time() - start > 150) {
                ESP_LOGW(TAG, "DHT11 timeout in bit %d", i);
                return ESP_ERR_TIMEOUT;
            }
        }

        uint32_t high_time = esp_timer_get_time() - start;

        // Determine bit value based on high pulse width
        bit_value = (high_time > 50) ? 1 : 0;

        // Store bit in data array
        int byte_index = i / 8;
        int bit_index = 7 - (i % 8);
        if (bit_value) {
            data[byte_index] |= (1 << bit_index);
        }
    }

    // Verify checksum
    uint8_t checksum = data[0] + data[1] + data[2] + data[3];
    if (checksum != data[4]) {
        ESP_LOGW(TAG, "DHT11 checksum mismatch: expected %02x, got %02x", checksum, data[4]);
        ESP_LOGD(TAG, "Data: %02x %02x %02x %02x %02x",
                  data[0], data[1], data[2], data[3], data[4]);
        return ESP_ERR_INVALID_CRC;
    }

    // Extract temperature and humidity
    // DHT11 provides integer values only
    *humidity = (float)data[0];
    *temperature = (float)data[2];

    ESP_LOGD(TAG, "DHT11 read: Humidity=%.0f%%, Temperature=%.0f°C",
             *humidity, *temperature);

    return ESP_OK;
}

bool dht11_is_initialized(void)
{
    return s_initialized;
}
