/*
 * ST7789 TFT Display and SD Card Demo
 * 基于ESP-IDF的ST7789显示屏和SD卡测试程序
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "st7789.h"
#include "fontx.h"
#include "sd_manager.h"
#include "hardware_config.h"

static const char *TAG = "DEMO";

// 全局设备句柄
static TFT_t tft_dev;
static sd_manager_t sd_mgr;

/**
 * @brief 测试显示屏功能
 */
static void test_display(void)
{
    ESP_LOGI(TAG, "=== Testing TFT Display ===");

    // 测试1: 填充不同颜色
    ESP_LOGI(TAG, "Test 1: Fill screen with colors");
    ESP_LOGI(TAG, "  Filling RED...");
    lcdFillScreen(&tft_dev, RED);
    lcdDrawFinish(&tft_dev);
    vTaskDelay(pdMS_TO_TICKS(1000));

    ESP_LOGI(TAG, "  Filling GREEN...");
    lcdFillScreen(&tft_dev, GREEN);
    lcdDrawFinish(&tft_dev);
    vTaskDelay(pdMS_TO_TICKS(1000));

    ESP_LOGI(TAG, "  Filling BLUE...");
    lcdFillScreen(&tft_dev, BLUE);
    lcdDrawFinish(&tft_dev);
    vTaskDelay(pdMS_TO_TICKS(1000));

    // 测试2: 绘制矩形
    ESP_LOGI(TAG, "Test 2: Draw rectangles");
    lcdFillScreen(&tft_dev, BLACK);
    ESP_LOGI(TAG, "  Drawing RED rectangle at (20,20)");
    lcdDrawFillRect(&tft_dev, 20, 20, 99, 79, RED);
    ESP_LOGI(TAG, "  Drawing GREEN rectangle at (60,60)");
    lcdDrawFillRect(&tft_dev, 60, 60, 139, 119, GREEN);
    ESP_LOGI(TAG, "  Drawing BLUE rectangle at (100,100)");
    lcdDrawFillRect(&tft_dev, 100, 100, 179, 159, BLUE);
    lcdDrawFinish(&tft_dev);
    vTaskDelay(pdMS_TO_TICKS(2000));

    // 测试3: 显示文本 (需要字体文件,暂时跳过)
    ESP_LOGI(TAG, "Test 3: Draw text (skipped - requires font files)");
    lcdFillScreen(&tft_dev, BLACK);
    lcdDrawFinish(&tft_dev);
    vTaskDelay(pdMS_TO_TICKS(2000));
}

/**
 * @brief 测试SD卡功能
 */
static void test_sd_card(void)
{
    ESP_LOGI(TAG, "=== Testing SD Card ===");

    // 显示SD卡信息
    ESP_LOGI(TAG, "Getting SD card info...");
    sd_manager_get_info(&sd_mgr);

    // 列出根目录
    ESP_LOGI(TAG, "Listing root directory:");
    sd_manager_list_dir(&sd_mgr, "/");

    // 测试文件写入和读取
    const char *test_file = "/test.txt";
    const char *test_content = "Hello from ESP32!\nSD Card Test OK!\n";

    ESP_LOGI(TAG, "Writing test file: %s", test_file);
    if (sd_manager_write_file(&sd_mgr, test_file, (uint8_t *)test_content, strlen(test_content)) == ESP_OK) {
        ESP_LOGI(TAG, "File written successfully");

        // 读取文件
        ESP_LOGI(TAG, "Reading test file...");
        uint8_t read_buffer[128];
        int bytes_read = sd_manager_read_file(&sd_mgr, test_file, read_buffer, sizeof(read_buffer) - 1);
        if (bytes_read > 0) {
            read_buffer[bytes_read] = '\0';
            ESP_LOGI(TAG, "File content (%d bytes): %s", bytes_read, read_buffer);
        } else {
            ESP_LOGE(TAG, "Failed to read file");
        }
    } else {
        ESP_LOGE(TAG, "Failed to write file");
    }

    // 测试I/O性能
    ESP_LOGI(TAG, "Testing I/O performance...");
    sd_manager_test_io(&sd_mgr, "/iotest.bin");

    // 在屏幕上显示SD卡状态
    ESP_LOGI(TAG, "Displaying SD card status on screen...");
    lcdFillScreen(&tft_dev, BLACK);
    lcdDrawFinish(&tft_dev);
    ESP_LOGI(TAG, "SD card test completed");
}

/**
 * @brief 彩色渐变演示
 */
static void demo_gradient(void)
{
    ESP_LOGI(TAG, "Drawing gradient...");

    for (int y = 0; y < TFT_HEIGHT; y++) {
        uint16_t color = ((y * 31) / TFT_HEIGHT) << 11; // 红色渐变
        lcdDrawFillRect(&tft_dev, 0, y, TFT_WIDTH / 3 - 1, y, color);

        color = ((y * 63) / TFT_HEIGHT) << 5; // 绿色渐变
        lcdDrawFillRect(&tft_dev, TFT_WIDTH / 3, y, TFT_WIDTH * 2 / 3 - 1, y, color);

        color = (y * 31) / TFT_HEIGHT; // 蓝色渐变
        lcdDrawFillRect(&tft_dev, TFT_WIDTH * 2 / 3, y, TFT_WIDTH - 1, y, color);
    }
    lcdDrawFinish(&tft_dev);

    ESP_LOGI(TAG, "Gradient completed");
    vTaskDelay(pdMS_TO_TICKS(3000));
}

void app_main(void)
{
    ESP_LOGI(TAG, "=== ST7789 & SD Card Demo ===");
    ESP_LOGI(TAG, "ESP-IDF Version: %s", esp_get_idf_version());

    // 打印硬件配置信息
    ESP_LOGI(TAG, "Hardware Configuration:");
    ESP_LOGI(TAG, "  TFT - MOSI:%d SCLK:%d CS:%d DC:%d RST:%d BL:%d",
             TFT_MOSI_PIN, TFT_SCLK_PIN, TFT_CS_PIN, TFT_DC_PIN, TFT_RST_PIN, TFT_BL_PIN);
    ESP_LOGI(TAG, "  SD  - MOSI:%d MISO:%d SCLK:%d CS:%d",
             SD_MOSI_PIN, SD_MISO_PIN, SD_SCLK_PIN, SD_CS_PIN);

    // 检查引脚冲突
    if (TFT_CS_PIN != GPIO_NUM_NC && TFT_CS_PIN == SD_CS_PIN) {
        ESP_LOGW(TAG, "WARNING: TFT CS and SD CS are using the same pin (%d)!", TFT_CS_PIN);
        ESP_LOGW(TAG, "This will cause conflicts! Please check your hardware configuration.");
    }

    // 初始化ST7789显示屏
    ESP_LOGI(TAG, "Initializing ST7789 display...");

    // 设置SPI时钟速度 (在spi_master_init之前调用)
    spi_clock_speed(TFT_SPI_CLOCK_HZ);

    // 初始化SPI和ST7789
    spi_master_init(&tft_dev, TFT_MOSI_PIN, TFT_SCLK_PIN,
                    TFT_CS_PIN == GPIO_NUM_NC ? -1 : TFT_CS_PIN,
                    TFT_DC_PIN,
                    TFT_RST_PIN == GPIO_NUM_NC ? -1 : TFT_RST_PIN,
                    TFT_BL_PIN == GPIO_NUM_NC ? -1 : TFT_BL_PIN);

    // 初始化LCD,240x240屏幕无需偏移量
    lcdInit(&tft_dev, TFT_WIDTH, TFT_HEIGHT, 0, 0);

    ESP_LOGI(TAG, "ST7789 initialized successfully at %d MHz", TFT_SPI_CLOCK_HZ / 1000000);

    // 显示初始化信息
    ESP_LOGI(TAG, "Displaying initialization message...");
    lcdFillScreen(&tft_dev, BLACK);
    lcdDrawFinish(&tft_dev);
    vTaskDelay(pdMS_TO_TICKS(500));
    
    // 初始化SD卡
    ESP_LOGI(TAG, "Initializing SD card...");
    sd_manager_config_t sd_config = {
        .spi_host = SD_SPI_HOST,
        .mosi_pin = SD_MOSI_PIN,
        .miso_pin = SD_MISO_PIN,
        .sclk_pin = SD_SCLK_PIN,
        .cs_pin = SD_CS_PIN,
        .max_files = SD_MAX_FILES,
    };

    if (sd_manager_init(&sd_mgr, &sd_config) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize SD card");
        lcdFillScreen(&tft_dev, BLACK);
        lcdDrawFinish(&tft_dev);
        ESP_LOGW(TAG, "Continuing without SD card...");
        vTaskDelay(pdMS_TO_TICKS(3000));
    } else {
        ESP_LOGI(TAG, "SD card initialized successfully");
        // 测试SD卡
        test_sd_card();
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
    
    // 测试显示屏
    test_display();

    // 渐变演示
    demo_gradient();

    // 循环演示
    ESP_LOGI(TAG, "Starting demo loop...");
    int counter = 0;
    while (1) {
        ESP_LOGI(TAG, "Loop iteration: %d", counter++);

        // 清屏
        lcdFillScreen(&tft_dev, BLACK);

        // 绘制随机矩形
        ESP_LOGI(TAG, "Drawing random rectangles...");
        for (int i = 0; i < 5; i++) {
            uint16_t x = esp_random() % (TFT_WIDTH - 40);
            uint16_t y = esp_random() % (TFT_HEIGHT - 40);
            uint16_t color = esp_random() & 0xFFFF;
            ESP_LOGD(TAG, "  Rectangle %d: pos(%d,%d) color(0x%04X)", i, x, y, color);
            lcdDrawFillRect(&tft_dev, x, y, x + 40, y + 40, color);
        }

        lcdDrawFinish(&tft_dev);
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

