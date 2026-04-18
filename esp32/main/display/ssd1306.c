#include "ssd1306.h"
#include <esp_log.h>
#include <esp_rom_sys.h>

static const char *TAG = "ssd1306";

static i2c_port_t s_i2c_num = I2C_NUM_0;
static bool s_initialized = false;
static uint8_t s_buffer[SSD1306_BUFFER_SIZE];

// I2C transaction
static esp_err_t i2c_write_byte(uint8_t byte)
{
    uint8_t data[2] = {0x40, byte}; // 0x40 = Co=0, D/C#=1 (data)
    i2c_cmd_handle_t cmd = i2c_cmd_link_create_static(&data, 2);

    esp_err_t ret = i2c_master_write_to_device(s_i2c_num, SSD1306_I2C_ADDRESS,
                                                &data, 2, pdMS_TO_TICKS(100));
    i2c_cmd_link_delete_static(cmd);
    return ret;
}

static esp_err_t i2c_write_bytes(const uint8_t *data, size_t len)
{
    uint8_t *buf = malloc(len + 1);
    if (buf == NULL) {
        return ESP_ERR_NO_MEM;
    }

    buf[0] = 0x40; // Co=0, D/C#=1 (data)
    memcpy(&buf[1], data, len);

    esp_err_t ret = i2c_master_write_to_device(s_i2c_num, SSD1306_I2C_ADDRESS,
                                                buf, len + 1, pdMS_TO_TICKS(100));
    free(buf);
    return ret;
}

static esp_err_t i2c_write_cmd(uint8_t cmd)
{
    uint8_t data[2] = {0x00, cmd}; // Co=0, D/C#=0 (command)
    esp_err_t ret = i2c_master_write_to_device(s_i2c_num, SSD1306_I2C_ADDRESS,
                                                data, 2, pdMS_TO_TICKS(100));
    return ret;
}

esp_err_t ssd1306_init(i2c_port_t i2c_num)
{
    if (s_initialized) {
        return ESP_OK;
    }

    s_i2c_num = i2c_num;

    // Initialization sequence
    const uint8_t init_cmds[] = {
        0xAE,        // Display off
        0xD5, 0x80,  // Clock divide ratio
        0xA8, 0x3F,  // Multiplex ratio
        0xD3, 0x00,  // Display offset
        0x40,        // Start line
        0x8D, 0x14,  // Charge pump (enabled)
        0x20, 0x00,  // Memory mode: horizontal
        0xA1,        // Segment remap (reverse)
        0xC8,        // COM output scan direction (reverse)
        0xDA, 0x12,  // COM pins
        0x81, 0xCF,  // Contrast
        0xD9, 0xF1,  // Pre-charge period
        0xDB, 0x40,  // VCOMH level
        0xA4,        // Entire display on (follow RAM)
        0xA6,        // Normal display (not inverse)
        0xAF,        // Display on
    };

    for (size_t i = 0; i < sizeof(init_cmds); i++) {
        esp_err_t ret = i2c_write_cmd(init_cmds[i]);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Init command 0x%02x failed", init_cmds[i]);
            return ret;
        }
    }

    // Clear buffer
    memset(s_buffer, 0, sizeof(s_buffer));

    s_initialized = true;
    ESP_LOGI(TAG, "SSD1306 initialized on I2C port %d", i2c_num);
    return ESP_OK;
}

esp_err_t ssd1306_deinit(void)
{
    if (!s_initialized) {
        return ESP_OK;
    }

    // Turn display off
    ssd1306_display_on(false);

    s_initialized = false;
    memset(s_buffer, 0, sizeof(s_buffer));

    ESP_LOGI(TAG, "SSD1306 deinitialized");
    return ESP_OK;
}

esp_err_t ssd1306_send_command(uint8_t cmd)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    return i2c_write_cmd(cmd);
}

esp_err_t ssd1306_send_commands(const uint8_t *cmds, size_t len)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    for (size_t i = 0; i < len; i++) {
        esp_err_t ret = i2c_write_cmd(cmds[i]);
        if (ret != ESP_OK) {
            return ret;
        }
    }
    return ESP_OK;
}

esp_err_t ssd1306_set_contrast(uint8_t contrast)
{
    uint8_t cmds[2] = {SSD1306_CMD_SET_CONTRAST, contrast};
    return ssd1306_send_commands(cmds, 2);
}

esp_err_t ssd1306_clear(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    memset(s_buffer, 0, sizeof(s_buffer));
    return ESP_OK;
}

esp_err_t ssd1306_update(void)
{
    if (!s_initialized) {
        return ESP_ERR_INVALID_STATE;
    }

    // Set column address (0 to 127)
    uint8_t col_cmds[] = {SSD1306_CMD_SET_COL_START, 0, SSD1306_WIDTH - 1};
    esp_err_t ret = ssd1306_send_commands(col_cmds, 3);
    if (ret != ESP_OK) return ret;

    // Set page address (0 to 7 for 64px height)
    uint8_t page_end = (SSD1306_HEIGHT == 64) ? 0x07 : 0x03;
    uint8_t page_cmds[] = {SSD1306_CMD_SET_PAGE_START, 0, page_end};
    ret = ssd1306_send_commands(page_cmds, 3);
    if (ret != ESP_OK) return ret;

    // Write buffer
    return i2c_write_bytes(s_buffer, sizeof(s_buffer));
}

esp_err_t ssd1306_set_pixel(int x, int y, bool on)
{
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) {
        return ESP_ERR_INVALID_ARG;
    }

    int page = y / 8;
    int bit = y % 8;

    int index = page * SSD1306_WIDTH + x;

    if (on) {
        s_buffer[index] |= (1 << bit);
    } else {
        s_buffer[index] &= ~(1 << bit);
    }

    return ESP_OK;
}

bool ssd1306_get_pixel(int x, int y)
{
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) {
        return false;
    }

    int page = y / 8;
    int bit = y % 8;
    int index = page * SSD1306_WIDTH + x;

    return (s_buffer[index] & (1 << bit)) != 0;
}

esp_err_t ssd1306_draw_line(int x1, int y1, int x2, int y2, bool on)
{
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int sx = (x1 < x2) ? 1 : -1;
    int sy = (y1 < y2) ? 1 : -1;
    int err = dx - dy;

    while (1) {
        ssd1306_set_pixel(x1, y1, on);

        if (x1 == x2 && y1 == y2) {
            break;
        }

        int e2 = 2 * err;
        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }
        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }

    return ESP_OK;
}

esp_err_t ssd1306_draw_rectangle(int x, int y, int w, int h, bool on)
{
    // Top and bottom horizontal lines
    ssd1306_draw_line(x, y, x + w - 1, y, on);
    ssd1306_draw_line(x, y + h - 1, x + w - 1, y + h - 1, on);

    // Left and right vertical lines
    ssd1306_draw_line(x, y, x, y + h - 1, on);
    ssd1306_draw_line(x + w - 1, y, x + w - 1, y + h - 1, on);

    return ESP_OK;
}

esp_err_t ssd1306_fill_rectangle(int x, int y, int w, int h, bool on)
{
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            ssd1306_set_pixel(x + j, y + i, on);
        }
    }
    return ESP_OK;
}

// Simple 8x16 font (ASCII 0x20-0x7E)
static const uint8_t s_font_8x16[95][16] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // space
    {0x00,0x00,0x00,0xF8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x33,0x30,0x00,0x00,0x00}, // !
    {0x00,0x10,0xEC,0x10,0xEC,0x10,0xEC,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // "
    {0x00,0x40,0xA4,0xA4,0xA4,0xA4,0xFC,0x24,0xF4,0x24,0x24,0xFC,0x00,0x00,0x00,0x00}, // #
    {0x00,0x00,0x20,0x74,0xCC,0xC8,0x20,0x00,0x00,0xF8,0x24,0x24,0xC8,0xF8,0x00,0x00}, // $
    {0x00,0x00,0x00,0xC0,0xC8,0x30,0x60,0xC8,0x06,0x18,0x06,0xC6,0x02,0x00,0x00,0x00}, // %
    {0x00,0x00,0x80,0x98,0x98,0x98,0x98,0x00,0x00,0xC4,0x2C,0x18,0x30,0xC4,0x00,0x00}, // &
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // '
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x1C,0x30,0x60,0x60,0x00}, // (
    {0x00,0x00,0x00,0x60,0x30,0x1C,0x00,0x00,0x00,0x00,0x60,0x30,0x1C,0x00,0x00,0x00}, // )
    {0x00,0x00,0x80,0x40,0xA0,0x50,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // *
    {0x00,0x00,0x00,0x00,0x80,0x80,0x70,0x00,0x00,0x00,0x00,0x1C,0x00,0x00,0x00,0x00}, // +
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // ,
    {0x00,0x00,0x00,0x00,0x00,0x00,0xF8,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // -
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x30,0x30,0x00,0x00,0x00}, // .
    {0x00,0x00,0x00,0x00,0x00,0x80,0x40,0x30,0x08,0x04,0x02,0x01,0x00,0x00,0x00,0x00}, // /
    {0x00,0x00,0x70,0x8C,0x04,0x04,0x84,0x8C,0x70,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 0
    {0x00,0x00,0x00,0x00,0x00,0x24,0x24,0xFC,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 1
    {0x00,0x00,0x00,0x00,0x80,0xC4,0x44,0x44,0x38,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 2
    {0x00,0x00,0x00,0x00,0x00,0x44,0xC4,0x44,0x38,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 3
    {0x00,0x00,0x00,0x00,0x00,0x30,0x28,0x24,0xFC,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 4
    {0x00,0x00,0x00,0x00,0x00,0xC4,0x44,0x44,0x38,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 5
    {0x00,0x00,0x00,0x00,0x00,0x70,0x44,0x44,0x38,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 6
    {0x00,0x00,0x00,0x00,0x80,0x04,0x04,0x04,0xFC,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 7
    {0x00,0x00,0x00,0x00,0x00,0x38,0x44,0x44,0x38,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 8
    {0x00,0x00,0x00,0x00,0x00,0x38,0x44,0x44,0x38,0x00,0x00,0x00,0x00,0x00,0x00,0x00}, // 9
};

esp_err_t ssd1306_draw_string(int x, int y, const char *str, bool on)
{
    if (!s_initialized || str == NULL) {
        return ESP_ERR_INVALID_STATE;
    }

    int col = x;
    int page = y;

    if (page > 3) {
        page = 3; // Clamp to display height
    }

    uint8_t c;
    while ((c = *str) != '\0' && col < SSD1306_WIDTH - 8) {
        if (c >= 0x20 && c <= 0x7E) {
            c -= 0x20;
            for (int i = 0; i < 8; i++) {
                ssd1306_set_pixel(col + i, page * 8, on);
                ssd1306_set_pixel(col + i, page * 8 + 1, on);
            }
            for (int row = 0; row < 16; row++) {
                uint8_t glyph_row = s_font_8x16[c][row];
                for (int bit = 0; bit < 8; bit++) {
                    ssd1306_set_pixel(col + bit, page * 8 + row,
                                     (glyph_row & (1 << (7 - bit))) ? on : !on);
                }
            }
        }
        str++;
        col += 8;
    }

    return ESP_OK;
}

esp_err_t ssd1306_set_mode(ssd1306_mode_t mode)
{
    uint8_t cmd = (mode == SSD1306_INVERSE_MODE) ? SSD1306_CMD_SET_INV_ON : SSD1306_CMD_SET_INV_OFF;
    return ssd1306_send_command(cmd);
}

esp_err_t ssd1306_display_on(bool on)
{
    uint8_t cmd = on ? SSD1306_CMD_SET_SLEEP_OFF : SSD1306_CMD_SET_SLEEP_ON;
    return ssd1306_send_command(cmd);
}

bool ssd1306_is_initialized(void)
{
    return s_initialized;
}
