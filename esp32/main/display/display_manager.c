#include "display_manager.h"
#include "ssd1306.h"
#include <esp_log.h>
#include <esp_timer.h>
#include <string.h>
#include <stdio.h>

static const char *TAG = "display_manager";

static bool s_initialized = false;
static bool s_display_available = true;
static display_state_t s_last_state = {0};

// Icon bitmaps
static const uint8_t icon_wifi[] = {
    0x00, 0x01, 0x03, 0x03, 0x01, 0x00, // 6 bytes for 12px wide icon
};

static const uint8_t icon_wifi_off[] = {
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
};

static const uint8_t icon_mqtt[] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static const uint8_t icon_mqtt_off[] = {
    0x01, 0x01, 0x01, 0x01, 0x01, 0x01,
};

// Temperature icon (thermometer style)
static const uint8_t icon_temp[] = {
    0x04, 0x0E, 0x0E, 0x0E, 0x1F, 0x1F, 0x1F, 0x0E,
};

// Humidity icon (droplet style)
static const uint8_t icon_humid[] = {
    0x04, 0x04, 0x0E, 0x1F, 0x1F, 0x0E, 0x00, 0x00,
};

static void draw_icon(int x, int y, const uint8_t *icon, int width, int height, bool on)
{
    for (int row = 0; row < height; row++) {
        for (int col = 0; col < width; col++) {
            int byte_idx = row * ((width + 7) / 8);
            int bit_idx = 7 - (col % 8);
            if (icon[byte_idx + col / 8] & (1 << bit_idx)) {
                ssd1306_set_pixel(x + col, y + row, on);
            }
        }
    }
}

static void draw_status_bar(const display_state_t *state)
{
    // Clear status bar area
    ssd1306_fill_rectangle(0, 0, 128, DISPLAY_STATUS_BAR_HEIGHT, false);

    // Draw time (top left)
    char time_str[16] = {0};
    time_t now = esp_timer_get_time() / 1000000;
    int minutes = (now / 60) % 60;
    int seconds = now % 60;
    snprintf(time_str, sizeof(time_str), "%02d:%02d", minutes, seconds);

    ssd1306_draw_string(0, 0, time_str, true);

    // Draw WiFi status icon (top right area)
    int wifi_x = 100;
    if (state->wifi_connected) {
        ssd1306_draw_string(wifi_x, 0, "W", true);
    } else {
        ssd1306_draw_string(wifi_x, 0, "W", false);
    }

    // Draw MQTT status icon
    int mqtt_x = 112;
    if (state->mqtt_connected) {
        ssd1306_draw_string(mqtt_x, 0, "M", true);
    } else {
        ssd1306_draw_string(mqtt_x, 0, "M", false);
    }

    // Separator line
    ssd1306_draw_line(0, DISPLAY_STATUS_BAR_HEIGHT - 1, 127, DISPLAY_STATUS_BAR_HEIGHT - 1, true);
}

static void draw_main_area(const display_state_t *state)
{
    int y_start = DISPLAY_STATUS_BAR_HEIGHT + 2;

    if (state->error_message != NULL) {
        // Show error message
        ssd1306_draw_string(0, y_start, "ERR:", true);
        ssd1306_draw_string(32, y_start, state->error_message, true);
        return;
    }

    if (!state->data_valid) {
        // Show waiting message
        ssd1306_draw_string(20, y_start + 10, "Waiting for", true);
        ssd1306_draw_string(30, y_start + 26, "sensor...", true);
        return;
    }

    // Draw temperature
    char temp_str[32] = {0};
    snprintf(temp_str, sizeof(temp_str), "Temp: %.1f C", state->temperature);

    // Temperature icon
    draw_icon(0, y_start + 8, icon_temp, 8, 16, true);
    ssd1306_draw_string(12, y_start + 10, temp_str, true);

    // Draw humidity
    char humid_str[32] = {0};
    snprintf(humid_str, sizeof(humid_str), "Humid: %.1f%%", state->humidity);

    // Humidity icon
    draw_icon(0, y_start + 26, icon_humid, 8, 16, true);
    ssd1306_draw_string(12, y_start + 28, humid_str, true);

    // Draw separator
    ssd1306_draw_line(0, 48, 127, 48, true);

    // Draw last update time
    char update_str[24] = {0};
    uint64_t age_sec = (esp_timer_get_time() / 1000000) - (state->last_update / 1000);
    snprintf(update_str, sizeof(update_str), "Update: %llus ago", (unsigned long long)age_sec);
    ssd1306_draw_string(0, y_start + 36, update_str, false);
}

esp_err_t display_manager_init(void)
{
    if (s_initialized) {
        return ESP_OK;
    }

    esp_err_t ret = ssd1306_init(I2C_MASTER_NUM);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SSD1306 init failed: %s", esp_err_to_name(ret));
        s_display_available = false;
        return ret;
    }

    // Turn on display
    ssd1306_display_on(true);
    ssd1306_clear();

    // Show splash
    display_manager_show_splash("IoT Sensor v1.0");

    s_initialized = true;
    s_display_available = true;

    ESP_LOGI(TAG, "Display manager initialized");
    return ESP_OK;
}

esp_err_t display_manager_deinit(void)
{
    if (!s_initialized) {
        return ESP_OK;
    }

    ssd1306_deinit();
    s_initialized = false;
    s_display_available = false;

    return ESP_OK;
}

esp_err_t display_manager_update(const display_state_t *state)
{
    if (!s_initialized || !s_display_available) {
        return ESP_ERR_INVALID_STATE;
    }

    if (state == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // Store last state
    memcpy(&s_last_state, state, sizeof(display_state_t));

    // Clear buffer
    ssd1306_clear();

    // Draw status bar
    draw_status_bar(state);

    // Draw main content
    draw_main_area(state);

    // Update display
    esp_err_t ret = ssd1306_update();
    if (ret != ESP_OK) {
        ESP_LOGW(TAG, "Display update failed: %s", esp_err_to_name(ret));
        s_display_available = false;
    }

    return ret;
}

esp_err_t display_manager_clear(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    ssd1306_clear();
    return ssd1306_update();
}

esp_err_t display_manager_show_splash(const char *message)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    ssd1306_clear();

    if (message != NULL) {
        ssd1306_draw_string(10, 20, message, true);
    }

    ssd1306_draw_string(30, 40, "Starting...", true);

    return ssd1306_update();
}

esp_err_t display_manager_show_error(const char *error)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    display_state_t error_state = {
        .temperature = 0,
        .humidity = 0,
        .wifi_connected = false,
        .mqtt_connected = false,
        .error_message = error,
        .last_update = 0,
        .data_valid = false
    };

    return display_manager_update(&error_state);
}

bool display_manager_is_available(void)
{
    return s_initialized && s_display_available;
}
