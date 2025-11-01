#ifndef ST7789_H
#define ST7789_H

#include <stdint.h>
#include <stdbool.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"

// ST7789 命令定义
#define ST7789_NOP     0x00
#define ST7789_SWRESET 0x01
#define ST7789_RDDID   0x04
#define ST7789_RDDST   0x09

#define ST7789_SLPIN   0x10
#define ST7789_SLPOUT  0x11
#define ST7789_PTLON   0x12
#define ST7789_NORON   0x13

#define ST7789_INVOFF  0x20
#define ST7789_INVON   0x21
#define ST7789_DISPOFF 0x28
#define ST7789_DISPON  0x29
#define ST7789_CASET   0x2A
#define ST7789_RASET   0x2B
#define ST7789_RAMWR   0x2C
#define ST7789_RAMRD   0x2E

#define ST7789_PTLAR   0x30
#define ST7789_COLMOD  0x3A
#define ST7789_MADCTL  0x36

// 颜色定义 (RGB565)
#define ST7789_BLACK   0x0000
#define ST7789_WHITE   0xFFFF
#define ST7789_RED     0xF800
#define ST7789_GREEN   0x07E0
#define ST7789_BLUE    0x001F
#define ST7789_CYAN    0x07FF
#define ST7789_MAGENTA 0xF81F
#define ST7789_YELLOW  0xFFE0
#define ST7789_ORANGE  0xFC00

// ST7789 配置结构体
typedef struct {
    spi_device_handle_t spi;
    gpio_num_t dc_pin;      // 数据/命令引脚
    gpio_num_t rst_pin;     // 复位引脚
    gpio_num_t bl_pin;      // 背光引脚
    uint16_t width;
    uint16_t height;
    uint16_t col_offset;    // 列偏移
    uint16_t row_offset;    // 行偏移
} st7789_t;

// ST7789 初始化配置
typedef struct {
    spi_host_device_t spi_host;
    gpio_num_t mosi_pin;
    gpio_num_t sclk_pin;
    gpio_num_t cs_pin;
    gpio_num_t dc_pin;
    gpio_num_t rst_pin;
    gpio_num_t bl_pin;
    uint16_t width;
    uint16_t height;
    uint16_t col_offset;    // 列偏移（默认0）
    uint16_t row_offset;    // 行偏移（默认80）
    int clock_speed_hz;
} st7789_config_t;

/**
 * @brief 初始化ST7789显示屏
 * 
 * @param dev ST7789设备句柄
 * @param config 配置参数
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t st7789_init(st7789_t *dev, const st7789_config_t *config);

/**
 * @brief 填充整个屏幕为指定颜色
 * 
 * @param dev ST7789设备句柄
 * @param color RGB565颜色值
 */
void st7789_fill_screen(st7789_t *dev, uint16_t color);

/**
 * @brief 绘制像素点
 * 
 * @param dev ST7789设备句柄
 * @param x X坐标
 * @param y Y坐标
 * @param color RGB565颜色值
 */
void st7789_draw_pixel(st7789_t *dev, uint16_t x, uint16_t y, uint16_t color);

/**
 * @brief 绘制矩形
 * 
 * @param dev ST7789设备句柄
 * @param x 起始X坐标
 * @param y 起始Y坐标
 * @param w 宽度
 * @param h 高度
 * @param color RGB565颜色值
 */
void st7789_fill_rect(st7789_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/**
 * @brief 绘制RGB565图像数据
 * 
 * @param dev ST7789设备句柄
 * @param x 起始X坐标
 * @param y 起始Y坐标
 * @param w 宽度
 * @param h 高度
 * @param data RGB565图像数据
 */
void st7789_draw_bitmap(st7789_t *dev, uint16_t x, uint16_t y, uint16_t w, uint16_t h, const uint16_t *data);

/**
 * @brief 设置背光亮度
 * 
 * @param dev ST7789设备句柄
 * @param on true为开启，false为关闭
 */
void st7789_set_backlight(st7789_t *dev, bool on);

/**
 * @brief 显示简单文本消息（用于调试）
 * 
 * @param dev ST7789设备句柄
 * @param x X坐标
 * @param y Y坐标
 * @param text 文本内容
 * @param color 文本颜色
 * @param bg_color 背景颜色
 */
void st7789_draw_text(st7789_t *dev, uint16_t x, uint16_t y, const char *text, uint16_t color, uint16_t bg_color);

#endif // ST7789_H

