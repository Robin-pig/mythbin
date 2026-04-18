#include "ssd1306.h"
#include <esp_log.h>
#include <esp_rom_sys.h>

static const char *TAG = "ssd1306_driver";

static const uint8_t ssd1306_init_seq[] = {
    0xAE,           // Display off
    0xD5, 0x80,     // Clock divide ratio
    0xA8, 0x3F,     // Multiplex ratio (1/64)
    0xD3, 0x00,     // Display offset
    0x40,           // Start line
    0x8D, 0x14,     // Charge pump (enabled)
    0x20, 0x00,     // Memory mode (horizontal)
    0xA1,           // Segment remap (reverse)
    0xC8,           // COM output scan direction (reverse)
    0xDA, 0x12,     // COM pins hardware config
    0x81, 0xCF,     // Contrast
    0xD9, 0xF1,     // Pre-charge period
    0xDB, 0x40,     // VCOMH level
    0xA4,           // Entire display on (follow RAM)
    0xA6,           // Normal display
    0xAF,           // Display on
};

static esp_err_t i2c_write(ssd1306_handle_t *dev, const uint8_t *data, size_t len)
{
    return i2c_master_write_to_device(dev->i2c_port, dev->addr,
                                       data, len, pdMS_TO_TICKS(100));
}

ssd1306_handle_t *ssd1306_init(i2c_port_t i2c_port)
{
    ssd1306_handle_t *dev = malloc(sizeof(ssd1306_handle_t));
    if (dev == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory");
        return NULL;
    }

    dev->i2c_port = i2c_port;
    dev->addr = SSD1306_I2C_ADDR;
    memset(dev->buffer, 0, sizeof(dev->buffer));

    // Send initialization sequence
    for (size_t i = 0; i < sizeof(ssd1306_init_seq);) {
        uint8_t cmd = ssd1306_init_seq[i];
        if (cmd == 0xD5 || cmd == 0xA8 || cmd == 0xD3 ||
            cmd == 0x8D || cmd == 0x20 || cmd == 0x81 ||
            cmd == 0xD9 || cmd == 0xDB || cmd == 0xDA) {
            // Two-byte command
            uint8_t data[2] = {0x00, ssd1306_init_seq[i+1]};
            i2c_write(dev, data, 2);
            i += 2;
        } else {
            uint8_t data[2] = {0x00, cmd};
            i2c_write(dev, data, 2);
            i++;
        }
    }

    ESP_LOGI(TAG, "SSD1306 initialized on I2C port %d", i2c_port);
    return dev;
}

void ssd1306_deinit(ssd1306_handle_t *dev)
{
    if (dev != NULL) {
        // Turn off display
        ssd1306_command(dev, SSD1306_CMD_DISPLAY_OFF);
        free(dev);
    }
}

esp_err_t ssd1306_command(ssd1306_handle_t *dev, uint8_t cmd)
{
    uint8_t data[2] = {0x00, cmd};
    return i2c_write(dev, data, 2);
}

esp_err_t ssd1306_commands(ssd1306_handle_t *dev, const uint8_t *cmds, size_t len)
{
    for (size_t i = 0; i < len; i++) {
        esp_err_t ret = ssd1306_command(dev, cmds[i]);
        if (ret != ESP_OK) {
            return ret;
        }
    }
    return ESP_OK;
}

void ssd1306_clear(ssd1306_handle_t *dev)
{
    memset(dev->buffer, 0, sizeof(dev->buffer));
}

esp_err_t ssd1306_update(ssd1306_handle_t *dev)
{
    // Set column address
    uint8_t col_cmd[3] = {0x00, SSD1306_CMD_SET_COL_ADDR, 0, SSD1306_WIDTH - 1};
    // Set page address
    uint8_t page_cmd[3] = {0x00, SSD1306_CMD_SET_PAGE_ADDR, 0, 7};

    ssd1306_command(dev, SSD1306_CMD_SET_COL_ADDR);
    ssd1306_command(dev, 0);
    ssd1306_command(dev, SSD1306_WIDTH - 1);

    ssd1306_command(dev, SSD1306_CMD_SET_PAGE_ADDR);
    ssd1306_command(dev, 0);
    ssd1306_command(dev, 7);

    // Write buffer (with Co=0, D/C#=1 prefix for each byte)
    uint8_t *data = malloc(SSD1306_BUF_SIZE + 1);
    if (data == NULL) {
        return ESP_ERR_NO_MEM;
    }

    data[0] = 0x40; // Co=0, D/C#=1
    memcpy(&data[1], dev->buffer, SSD1306_BUF_SIZE);

    esp_err_t ret = i2c_write(dev, data, SSD1306_BUF_SIZE + 1);
    free(data);

    return ret;
}

void ssd1306_pixel(ssd1306_handle_t *dev, int x, int y, bool on)
{
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) {
        return;
    }

    int page = y / 8;
    int bit = y % 8;
    int index = page * SSD1306_WIDTH + x;

    if (on) {
        dev->buffer[index] |= (1 << bit);
    } else {
        dev->buffer[index] &= ~(1 << bit);
    }
}

bool ssd1306_get_pixel(ssd1306_handle_t *dev, int x, int y)
{
    if (x < 0 || x >= SSD1306_WIDTH || y < 0 || y >= SSD1306_HEIGHT) {
        return false;
    }

    int page = y / 8;
    int bit = y % 8;
    int index = page * SSD1306_WIDTH + x;

    return (dev->buffer[index] & (1 << bit)) != 0;
}

void ssd1306_fill(ssd1306_handle_t *dev, int x, int y, int w, int h, bool on)
{
    for (int dy = 0; dy < h; dy++) {
        for (int dx = 0; dx < w; dx++) {
            ssd1306_pixel(dev, x + dx, y + dy, on);
        }
    }
}
