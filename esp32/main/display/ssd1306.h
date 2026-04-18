#ifndef SSD1306_H
#define SSD1306_H

#include <stdint.h>
#include <esp_err.h>
#include <driver/i2c.h>

#ifdef __cplusplus
extern "C" {
#endif

// SSD1306 I2C Address (default)
#define SSD1306_I2C_ADDRESS         CONFIG_ESP_SSD1306_I2C_ADDRESS

// Display dimensions
#define SSD1306_WIDTH              128
#define SSD1306_HEIGHT             CONFIG_SSD1306_DISPLAY_HEIGHT

// SSD1306 Commands
#define SSD1306_CMD_SET_COL_START     0x21
#define SSD1306_CMD_SET_PAGE_START     0x22
#define SSD1306_CMD_SET_CONTRAST       0x81
#define SSD1306_CMD_SET_ENTIRE_ON      0xA4
#define SSD1306_CMD_SET_ALL_ON         0xA5
#define SSD1306_CMD_SET_INV_OFF        0xA6
#define SSD1306_CMD_SET_INV_ON         0xA7
#define SSD1306_CMD_SET_SLEEP          0xAE
#define SSD1306_CMD_SET_SLEEP_ON       0xAE
#define SSD1306_CMD_SET_SLEEP_OFF      0xAF
#define SSD1306_CMD_SET_PAGE_ADDR      0xB0
#define SSD1306_CMD_SET_COM_OUT_DIR    0xC8
#define SSD1306_CMD_SET_COM_REMAP      0xA1
#define SSD1306_CMD_SET_DISP_DIV       0xD3
#define SSD1306_CMD_SET_COM_PIN_CFG    0xDA
#define SSD1306_CMD_SET_VCOM_DETECT    0xDB
#define SSD1306_CMD_SET_CLOCK_DIV      0xD5
#define SSD1306_CMD_SET_PRECHARGE      0xD9
#define SSD1306_CMD_SET_CHARGE_PUMP    0x8D

// Display buffer size
#define SSD1306_BUFFER_SIZE        (SSD1306_WIDTH * SSD1306_HEIGHT / 8)

// Display orientation
typedef enum {
    SSD1306_NORMAL_MODE = 0,
    SSD1306_INVERSE_MODE = 1
} ssd1306_mode_t;

/**
 * @brief Initialize SSD1306 display
 * @param i2c_num I2C port number
 * @return ESP_OK on success
 */
esp_err_t ssd1306_init(i2c_port_t i2c_num);

/**
 * @brief Deinitialize SSD1306 display
 * @return ESP_OK on success
 */
esp_err_t ssd1306_deinit(void);

/**
 * @brief Send command to display
 * @param cmd Command byte
 * @return ESP_OK on success
 */
esp_err_t ssd1306_send_command(uint8_t cmd);

/**
 * @brief Send multiple commands to display
 * @param cmds Array of commands
 * @param len Number of commands
 * @return ESP_OK on success
 */
esp_err_t ssd1306_send_commands(const uint8_t *cmds, size_t len);

/**
 * @brief Set display contrast
 * @param contrast Contrast value (0-255)
 * @return ESP_OK on success
 */
esp_err_t ssd1306_set_contrast(uint8_t contrast);

/**
 * @brief Clear the display buffer
 * @return ESP_OK on success
 */
esp_err_t ssd1306_clear(void);

/**
 * @brief Update display from buffer
 * @return ESP_OK on success
 */
esp_err_t ssd1306_update(void);

/**
 * @brief Set a pixel in the buffer
 * @param x X coordinate
 * @param y Y coordinate
 * @param on true to turn on pixel, false to turn off
 * @return ESP_OK on success
 */
esp_err_t ssd1306_set_pixel(int x, int y, bool on);

/**
 * @brief Get a pixel from the buffer
 * @param x X coordinate
 * @param y Y coordinate
 * @return true if pixel is on
 */
bool ssd1306_get_pixel(int x, int y);

/**
 * @brief Draw a line
 * @param x1 Start X
 * @param y1 Start Y
 * @param x2 End X
 * @param y2 End Y
 * @param on true to draw
 * @return ESP_OK on success
 */
esp_err_t ssd1306_draw_line(int x1, int y1, int x2, int y2, bool on);

/**
 * @brief Draw a rectangle
 * @param x Top-left X
 * @param y Top-left Y
 * @param w Width
 * @param h Height
 * @param on true to draw outline
 * @return ESP_OK on success
 */
esp_err_t ssd1306_draw_rectangle(int x, int y, int w, int h, bool on);

/**
 * @brief Fill a rectangle
 * @param x Top-left X
 * @param y Top-left Y
 * @param w Width
 * @param h Height
 * @param on true to fill
 * @return ESP_OK on success
 */
esp_err_t ssd1306_fill_rectangle(int x, int y, int w, int h, bool on);

/**
 * @brief Draw a string (basic, 8x16 font)
 * @param x X coordinate (column)
 * @param y Y coordinate (page)
 * @param str String to draw (null-terminated)
 * @param on true for normal, false for inverse
 * @return ESP_OK on success
 */
esp_err_t ssd1306_draw_string(int x, int y, const char *str, bool on);

/**
 * @brief Set display mode
 * @param mode Normal or inverse
 * @return ESP_OK on success
 */
esp_err_t ssd1306_set_mode(ssd1306_mode_t mode);

/**
 * @brief Turn display on/off
 * @param on true to turn on
 * @return ESP_OK on success
 */
esp_err_t ssd1306_display_on(bool on);

/**
 * @brief Check if display is initialized
 * @return true if initialized
 */
bool ssd1306_is_initialized(void);

#ifdef __cplusplus
}
#endif

#endif // SSD1306_H
