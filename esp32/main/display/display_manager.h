#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include <esp_err.h>

#ifdef __cplusplus
extern "C" {
#endif

// Status bar height in pixels
#define DISPLAY_STATUS_BAR_HEIGHT    16

// Display state structure
typedef struct {
    float temperature;
    float humidity;
    bool wifi_connected;
    bool mqtt_connected;
    const char *error_message;
    uint64_t last_update;
    bool data_valid;
} display_state_t;

/**
 * @brief Initialize display manager
 * @return ESP_OK on success
 */
esp_err_t display_manager_init(void);

/**
 * @brief Deinitialize display manager
 * @return ESP_OK on success
 */
esp_err_t display_manager_deinit(void);

/**
 * @brief Update display with current state
 * @param state Pointer to display state
 * @return ESP_OK on success
 */
esp_err_t display_manager_update(const display_state_t *state);

/**
 * @brief Clear display
 * @return ESP_OK on success
 */
esp_err_t display_manager_clear(void);

/**
 * @brief Show splash screen
 * @param message Message to show
 * @return ESP_OK on success
 */
esp_err_t display_manager_show_splash(const char *message);

/**
 * @brief Show error screen
 * @param error Error message
 * @return ESP_OK on success
 */
esp_err_t display_manager_show_error(const char *error);

/**
 * @brief Check if display is available
 * @return true if display is working
 */
bool display_manager_is_available(void);

#ifdef __cplusplus
}
#endif

#endif // DISPLAY_MANAGER_H
