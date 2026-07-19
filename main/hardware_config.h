/**
 * @file hardware_config.h
 * @brief 硬件引脚配置文件
 * 
 * 在这个文件中修改硬件引脚配置，无需修改主程序代码
 */

#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H

#include "driver/gpio.h"
#include "driver/spi_common.h"

// ==================== ST7789 TFT显示屏配置 ====================
// 参考Arduino代码:
//   Arduino_ESP32SPI(5, GFX_NOT_DEFINED, 18, 23) -> (DC, CS, SCK, MOSI)
//   Arduino_ST7789(bus, 4, 0, false) -> RST=4
//   GFX_BL = 22

// SPI引脚配置
#define TFT_MOSI_PIN        23      // SPI MOSI (主出从入)
#define TFT_SCLK_PIN        18      // SPI 时钟
#define TFT_CS_PIN          GPIO_NUM_NC  // 片选 (未使用，GFX_NOT_DEFINED)

// 控制引脚
#define TFT_DC_PIN          5       // 数据/命令选择引脚
#define TFT_RST_PIN         4       // 复位引脚
#define TFT_BL_PIN          22      // 背光控制引脚

// SPI总线配置
#define TFT_SPI_HOST        SPI2_HOST
#define TFT_SPI_CLOCK_HZ    (60 * 1000 * 1000)  // 60 MHz; lower this if wiring is unstable

// 屏幕分辨率
#define TFT_WIDTH           240
#define TFT_HEIGHT          240

// Keep the controller in this module's native scan mode. Hardware MADCTL
// rotation exposes the ST7789's hidden 80 GRAM rows and splits the image.
#define TFT_MADCTL_VALUE          0x00
#define TFT_SOFTWARE_ROTATE_180   1

// ==================== SD卡模块配置 ====================
// SD卡使用独立的SPI引脚，不与TFT共用

// SPI引脚配置
#define SD_MOSI_PIN         13      // SPI MOSI
#define SD_MISO_PIN         12      // SPI MISO
#define SD_SCLK_PIN         14      // SPI 时钟
#define SD_CS_PIN           15      // 片选

// SPI总线配置
#define SD_SPI_HOST         SPI3_HOST
#define SD_MAX_FILES        5       // 最大同时打开文件数

// ==================== 其他配置 ====================

// 调试输出
#define ENABLE_DEBUG_LOG    1       // 1=启用调试日志, 0=禁用

#endif // HARDWARE_CONFIG_H

