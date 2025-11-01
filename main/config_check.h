/**
 * @file config_check.h
 * @brief 编译时配置检查
 * 
 * 在编译时检查硬件配置是否合理
 */

#ifndef CONFIG_CHECK_H
#define CONFIG_CHECK_H

#include "hardware_config.h"

// 检查TFT和SD的CS引脚是否冲突
#if defined(TFT_CS_PIN) && defined(SD_CS_PIN)
    #if (TFT_CS_PIN != GPIO_NUM_NC) && (TFT_CS_PIN == SD_CS_PIN)
        #warning "TFT CS and SD CS are using the same pin! This will cause conflicts!"
    #endif
#endif

// 检查SPI引脚是否有效
#if TFT_MOSI_PIN < 0 || TFT_MOSI_PIN >= 40
    #error "Invalid TFT_MOSI_PIN"
#endif

#if TFT_SCLK_PIN < 0 || TFT_SCLK_PIN >= 40
    #error "Invalid TFT_SCLK_PIN"
#endif

#if SD_MOSI_PIN < 0 || SD_MOSI_PIN >= 40
    #error "Invalid SD_MOSI_PIN"
#endif

#if SD_MISO_PIN < 0 || SD_MISO_PIN >= 40
    #error "Invalid SD_MISO_PIN"
#endif

#if SD_SCLK_PIN < 0 || SD_SCLK_PIN >= 40
    #error "Invalid SD_SCLK_PIN"
#endif

// 检查屏幕分辨率
#if TFT_WIDTH <= 0 || TFT_HEIGHT <= 0
    #error "Invalid TFT resolution"
#endif

// 打印配置信息（编译时）
#pragma message "=== Hardware Configuration ==="
#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)

#pragma message "TFT MOSI: " TOSTRING(TFT_MOSI_PIN)
#pragma message "TFT SCLK: " TOSTRING(TFT_SCLK_PIN)
#pragma message "TFT CS:   " TOSTRING(TFT_CS_PIN)
#pragma message "TFT DC:   " TOSTRING(TFT_DC_PIN)
#pragma message "TFT RST:  " TOSTRING(TFT_RST_PIN)
#pragma message "TFT BL:   " TOSTRING(TFT_BL_PIN)
#pragma message "SD MOSI:  " TOSTRING(SD_MOSI_PIN)
#pragma message "SD MISO:  " TOSTRING(SD_MISO_PIN)
#pragma message "SD SCLK:  " TOSTRING(SD_SCLK_PIN)
#pragma message "SD CS:    " TOSTRING(SD_CS_PIN)

#endif // CONFIG_CHECK_H

