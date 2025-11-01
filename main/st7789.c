#include "st7789.h"
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"

static const char *TAG = "ST7789";

// 简单的8x8字体（用于调试文本显示）
static const uint8_t font8x8_basic[128][8] = {
    // 这里只包含部分ASCII字符，完整字体可以添加
    [' '] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    ['!'] = {0x18, 0x3C, 0x3C, 0x18, 0x18, 0x00, 0x18, 0x00},
    ['E'] = {0x7E, 0x60, 0x60, 0x7C, 0x60, 0x60, 0x7E, 0x00},
    ['O'] = {0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00},
    ['K'] = {0x66, 0x6C, 0x78, 0x70, 0x78, 0x6C, 0x66, 0x00},
    ['r'] = {0x00, 0x00, 0x6E, 0x70, 0x60, 0x60, 0x60, 0x00},
    ['o'] = {0x00, 0x00, 0x3C, 0x66, 0x66, 0x66, 0x3C, 0x00},
};

// SPI写命令
static void st7789_write_cmd(st7789_t *dev, uint8_t cmd)
{
    gpio_set_level(dev->dc_pin, 0); // 命令模式
    spi_transaction_t t = {
        .length = 8,
        .tx_buffer = &cmd,
    };
    spi_device_polling_transmit(dev->spi, &t);
}

// SPI写数据
static void st7789_write_data(st7789_t *dev, const uint8_t *data, size_t len)
{
    if (len == 0) return;
    
    gpio_set_level(dev->dc_pin, 1); // 数据模式
    spi_transaction_t t = {
        .length = len * 8,
        .tx_buffer = data,
    };
    spi_device_polling_transmit(dev->spi, &t);
}

// 写单字节数据
static void st7789_write_data_byte(st7789_t *dev, uint8_t data)
{
    st7789_write_data(dev, &data, 1);
}

// 硬件复位
static void st7789_hard_reset(st7789_t *dev)
{
    if (dev->rst_pin != GPIO_NUM_NC) {
        gpio_set_level(dev->rst_pin, 0);
        vTaskDelay(pdMS_TO_TICKS(100));
        gpio_set_level(dev->rst_pin, 1);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

// 设置显示窗口
static void st7789_set_window(st7789_t *dev, uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint8_t data[4];

    // 应用偏移量
    x0 += dev->col_offset;
    x1 += dev->col_offset;
    y0 += dev->row_offset;
    y1 += dev->row_offset;

    // 列地址设置
    st7789_write_cmd(dev, ST7789_CASET);
    data[0] = x0 >> 8;
    data[1] = x0 & 0xFF;
    data[2] = x1 >> 8;
    data[3] = x1 & 0xFF;
    st7789_write_data(dev, data, 4);

    // 行地址设置
    st7789_write_cmd(dev, ST7789_RASET);
    data[0] = y0 >> 8;
    data[1] = y0 & 0xFF;
    data[2] = y1 >> 8;
    data[3] = y1 & 0xFF;
    st7789_write_data(dev, data, 4);

    // 写RAM命令
    st7789_write_cmd(dev, ST7789_RAMWR);
}

esp_err_t st7789_init(st7789_t *dev, const st7789_config_t *config)
{
    esp_err_t ret;

    ESP_LOGI(TAG, "Initializing ST7789 (%dx%d, offset: %d,%d)",
             config->width, config->height, config->col_offset, config->row_offset);

    // 保存配置
    dev->dc_pin = config->dc_pin;
    dev->rst_pin = config->rst_pin;
    dev->bl_pin = config->bl_pin;
    dev->width = config->width;
    dev->height = config->height;
    dev->col_offset = config->col_offset;
    dev->row_offset = config->row_offset;

    // 配置GPIO
    ESP_LOGI(TAG, "Configuring GPIO pins...");
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << config->dc_pin),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure DC pin: %s", esp_err_to_name(ret));
        return ret;
    }
    ESP_LOGI(TAG, "  DC pin configured");
    
    if (config->rst_pin != GPIO_NUM_NC) {
        io_conf.pin_bit_mask = (1ULL << config->rst_pin);
        ret = gpio_config(&io_conf);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure RST pin: %s", esp_err_to_name(ret));
            return ret;
        }
        ESP_LOGI(TAG, "  RST pin configured");
    } else {
        ESP_LOGI(TAG, "  RST pin not used");
    }

    if (config->bl_pin != GPIO_NUM_NC) {
        io_conf.pin_bit_mask = (1ULL << config->bl_pin);
        ret = gpio_config(&io_conf);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to configure BL pin: %s", esp_err_to_name(ret));
            return ret;
        }
        ESP_LOGI(TAG, "  BL pin configured");
    } else {
        ESP_LOGI(TAG, "  BL pin not used");
    }

    // 配置SPI总线
    ESP_LOGI(TAG, "Initializing SPI bus...");
    spi_bus_config_t buscfg = {
        .mosi_io_num = config->mosi_pin,
        .miso_io_num = -1,
        .sclk_io_num = config->sclk_pin,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = config->width * config->height * 2 + 8,
    };

    ret = spi_bus_initialize(config->spi_host, &buscfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SPI bus: %s", esp_err_to_name(ret));
        return ret;
    }
    ESP_LOGI(TAG, "SPI bus initialized successfully");
    
    // 配置SPI设备
    ESP_LOGI(TAG, "Adding SPI device...");
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = config->clock_speed_hz,
        .mode = 3,                       // SPI模式3 (CPOL=1, CPHA=1) - ST7789要求
        .spics_io_num = config->cs_pin,  // 可以是GPIO_NUM_NC (-1)
        .queue_size = 7,
        .flags = 0,
        .pre_cb = NULL,
    };

    // 当CS引脚未使用时，需要特殊配置
    if (config->cs_pin == GPIO_NUM_NC) {
        devcfg.flags = SPI_DEVICE_NO_DUMMY | SPI_DEVICE_3WIRE;  // 3线SPI模式
        ESP_LOGI(TAG, "CS pin not used - configured for 3-wire SPI mode");
    }

    ret = spi_bus_add_device(config->spi_host, &devcfg, &dev->spi);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add SPI device: %s", esp_err_to_name(ret));
        return ret;
    }
    ESP_LOGI(TAG, "SPI device added successfully");

    // 硬件复位
    ESP_LOGI(TAG, "Performing hardware reset...");
    st7789_hard_reset(dev);

    // 初始化序列
    ESP_LOGI(TAG, "Sending initialization commands...");
    st7789_write_cmd(dev, ST7789_SWRESET);
    vTaskDelay(pdMS_TO_TICKS(150));
    ESP_LOGI(TAG, "  Software reset done");

    st7789_write_cmd(dev, ST7789_SLPOUT);
    vTaskDelay(pdMS_TO_TICKS(120));
    ESP_LOGI(TAG, "  Sleep out done");

    st7789_write_cmd(dev, ST7789_COLMOD);
    st7789_write_data_byte(dev, 0x55); // 16位色 (RGB565)
    ESP_LOGI(TAG, "  Color mode set to 16-bit");

    st7789_write_cmd(dev, ST7789_MADCTL);
    // rotation=2, IPS=true: 0xC0 (MY=1, MX=1, MV=0, ML=0, RGB=0, MH=0)
    st7789_write_data_byte(dev, 0xC0);
    ESP_LOGI(TAG, "  Memory access control set (rotation=2, IPS mode)");

    // IPS屏幕需要反转显示
    st7789_write_cmd(dev, ST7789_INVON);
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_LOGI(TAG, "  Display inversion on (IPS mode)");

    st7789_write_cmd(dev, ST7789_NORON);
    vTaskDelay(pdMS_TO_TICKS(10));
    ESP_LOGI(TAG, "  Normal display mode on");

    st7789_write_cmd(dev, ST7789_DISPON);
    vTaskDelay(pdMS_TO_TICKS(120));
    ESP_LOGI(TAG, "  Display on");

    // 开启背光
    ESP_LOGI(TAG, "Turning on backlight...");
    st7789_set_backlight(dev, true);

    ESP_LOGI(TAG, "ST7789 initialized successfully");
    return ESP_OK;
}

void st7789_fill_screen(st7789_t *dev, uint16_t color)
{
    st7789_fill_rect(dev, 0, 0, dev->width, dev->height, color);
}

void st7789_draw_pixel(st7789_t *dev, uint16_t x, uint16_t y, uint16_t color)
{
    if (x >= dev->width || y >= dev->height) return;
    
    st7789_set_window(dev, x, y, x, y);
    
    uint8_t data[2] = {color >> 8, color & 0xFF};
    st7789_write_data(dev, data, 2);
}

void st7789_fill_rect(st7789_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if (x >= dev->width || y >= dev->height) return;
    if (x + w > dev->width) w = dev->width - x;
    if (y + h > dev->height) h = dev->height - y;

    st7789_set_window(dev, x, y, x + w - 1, y + h - 1);

    // 准备颜色数据（大端序）
    uint8_t color_hi = color >> 8;
    uint8_t color_lo = color & 0xFF;

    gpio_set_level(dev->dc_pin, 1); // 数据模式

    // 使用缓冲区批量发送以提高效率
    #define FILL_BUFFER_SIZE 64
    uint8_t buffer[FILL_BUFFER_SIZE * 2];
    for (int i = 0; i < FILL_BUFFER_SIZE * 2; i += 2) {
        buffer[i] = color_hi;
        buffer[i + 1] = color_lo;
    }

    uint32_t total_pixels = w * h;
    uint32_t remaining = total_pixels;

    while (remaining > 0) {
        uint32_t chunk = (remaining > FILL_BUFFER_SIZE) ? FILL_BUFFER_SIZE : remaining;
        spi_transaction_t t = {
            .length = chunk * 16,  // 位数
            .tx_buffer = buffer,
        };
        esp_err_t ret = spi_device_polling_transmit(dev->spi, &t);
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "SPI transmit failed: %s", esp_err_to_name(ret));
            return;
        }
        remaining -= chunk;
    }
}

void st7789_draw_bitmap(st7789_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data)
{
    if (x >= dev->width || y >= dev->height) return;
    if (x + w > dev->width) w = dev->width - x;
    if (y + h > dev->height) h = dev->height - y;
    
    st7789_set_window(dev, x, y, x + w - 1, y + h - 1);
    
    // 转换为大端序并发送
    gpio_set_level(dev->dc_pin, 1);
    for (uint32_t i = 0; i < w * h; i++) {
        uint8_t color_data[2] = {data[i] >> 8, data[i] & 0xFF};
        spi_transaction_t t = {
            .length = 16,
            .tx_buffer = color_data,
        };
        spi_device_polling_transmit(dev->spi, &t);
    }
}

void st7789_set_backlight(st7789_t *dev, bool on)
{
    if (dev->bl_pin != GPIO_NUM_NC) {
        gpio_set_level(dev->bl_pin, on ? 1 : 0);
    }
}

void st7789_draw_text(st7789_t *dev, uint16_t x, uint16_t y, const char *text, uint16_t color, uint16_t bg_color)
{
    uint16_t orig_x = x;
    
    while (*text) {
        char c = *text++;
        
        // 换行处理
        if (c == '\n') {
            y += 8;
            x = orig_x;
            continue;
        }
        
        // 绘制字符
        for (int row = 0; row < 8; row++) {
            uint8_t line = (c < 128) ? font8x8_basic[(int)c][row] : 0;
            for (int col = 0; col < 8; col++) {
                if (line & (1 << col)) {
                    st7789_draw_pixel(dev, x + col, y + row, color);
                } else {
                    st7789_draw_pixel(dev, x + col, y + row, bg_color);
                }
            }
        }
        x += 8;
        
        // 自动换行
        if (x + 8 > dev->width) {
            x = orig_x;
            y += 8;
        }
    }
}

