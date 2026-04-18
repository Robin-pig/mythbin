#ifndef SSD1306_DRIVER_H
#define SSD1306_DRIVER_H

#include <stdint.h>
#include <esp_err.h>
#include <driver/i2c.h>

#ifdef __cplusplus
extern "C" {
#endif

// SSD1306 display dimensions
#define SSD1306_WIDTH      128
#define SSD1306_HEIGHT     64

// I2C address (default 0x3C)
#define SSD1306_I2C_ADDR   0x3C

// Display buffer size
#define SSD1306_BUF_SIZE   (SSD1306_WIDTH * SSD1306_HEIGHT / 8)

// SSD1306 commands
#define SSD1306_CMD_DISPLAY_OFF       0xAE
#define SSD1306_CMD_DISPLAY_ON        0xAF
#define SSD1306_CMD_SET_CONTRAST      0x81
#define SSD1306_CMD_SET_SEG_REMAP     0xA1
#define SSD1306_CMD_SET_COM_DIR       0xC8
#define SSD1306_CMD_SET_MULTIPLEX     0xA8
#define SSD1306_CMD_SET_OFFSET        0xD3
#define SSD1306_CMD_SET_CLOCK_DIV     0xD5
#define SSD1306_CMD_SET_PRECHARGE     0xD9
#define SSD1306_CMD_SET_COM_PIN       0xDA
#define SSD1306_CMD_SET_VCOMH         0xDB
#define SSD1306_CMD_CHARGE_PUMP       0x8D
#define SSD1306_CMD_SET_MEM_MODE      0x20
#define SSD1306_CMD_SET_COL_ADDR      0x21
#define SSD1306_CMD_SET_PAGE_ADDR     0x22
#define SSD1306_CMD_SET_PAGE_START    0xB0

/**
 * @brief SSD1306 handle structure
 */
typedef struct {
    i2c_port_t i2c_port;
    uint8_t addr;
    uint8_t buffer[SSD1306_BUF_SIZE];
} ssd1306_handle_t;

/**
 * @brief Initialize SSD1306 display
 * @param i2c_port I2C port number
 * @return Display handle or NULL on error
 */
ssd1306_handle_t *ssd1306_init(i2c_port_t i2c_port);

/**
 * @brief Deinitialize SSD1306 display
 * @param dev Display handle
 */
void ssd1306_deinit(ssd1306_handle_t *dev);

/**
 * @brief Send command to display
 * @param dev Display handle
 * @param cmd Command byte
 * @return ESP_OK on success
 */
esp_err_t ssd1306_command(ssd1306_handle_t *dev, uint8_t cmd);

/**
 * @brief Send multiple commands
 * @param dev Display handle
 * @param cmds Command array
 * @param len Number of commands
 * @return ESP_OK on success
 */
esp_err_t ssd1306_commands(ssd1306_handle_t *dev, const uint8_t *cmds, size_t len);

/**
 * @brief Clear display buffer
 * @param dev Display handle
 */
void ssd1306_clear(ssd1306_handle_t *dev);

/**
 * @brief Update display from buffer
 * @param dev Display handle
 * @return ESP_OK on success
 */
esp_err_t ssd1306_update(ssd1306_handle_t *dev);

/**
 * @brief Set pixel in buffer
 * @param dev Display handle
 * @param x X coordinate (0-127)
 * @param y Y coordinate (0-63)
 * @param on Pixel on/off
 */
void ssd1306_pixel(ssd1306_handle_t *dev, int x, int y, bool on);

/**
 * @brief Get pixel from buffer
 * @param dev Display handle
 * @param x X coordinate
 * @param y Y coordinate
 * @return true if pixel is on
 */
bool ssd1306_get_pixel(ssd1306_handle_t *dev, int x, int y);

/**
 * @brief Fill rectangle
 * @param dev Display handle
 * @param x Top-left X
 * @param y Top-left Y
 * @param w Width
 * @param h Height
 * @param on Fill on/off
 */
void ssd1306_fill(ssd1306_handle_t *dev, int x, int y, int w, int h, bool on);

#ifdef __cplusplus
}
#endif

#endif // SSD1306_DRIVER_H
