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
#include "sd_manager.h"
#include "hardware_config.h"

static const char *TAG = "DEMO";

// 全局设备句柄
static st7789_t tft_dev;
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
    st7789_fill_screen(&tft_dev, ST7789_RED);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    ESP_LOGI(TAG, "  Filling GREEN...");
    st7789_fill_screen(&tft_dev, ST7789_GREEN);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    ESP_LOGI(TAG, "  Filling BLUE...");
    st7789_fill_screen(&tft_dev, ST7789_BLUE);
    vTaskDelay(pdMS_TO_TICKS(1000));
    
    // 测试2: 绘制矩形
    ESP_LOGI(TAG, "Test 2: Draw rectangles");
    st7789_fill_screen(&tft_dev, ST7789_BLACK);
    ESP_LOGI(TAG, "  Drawing RED rectangle at (20,20)");
    st7789_fill_rect(&tft_dev, 20, 20, 80, 60, ST7789_RED);
    ESP_LOGI(TAG, "  Drawing GREEN rectangle at (60,60)");
    st7789_fill_rect(&tft_dev, 60, 60, 80, 60, ST7789_GREEN);
    ESP_LOGI(TAG, "  Drawing BLUE rectangle at (100,100)");
    st7789_fill_rect(&tft_dev, 100, 100, 80, 60, ST7789_BLUE);
    vTaskDelay(pdMS_TO_TICKS(2000));
    
    // 测试3: 显示文本
    ESP_LOGI(TAG, "Test 3: Draw text");
    st7789_fill_screen(&tft_dev, ST7789_BLACK);
    st7789_draw_text(&tft_dev, 10, 10, "ST7789 OK!", ST7789_WHITE, ST7789_BLACK);
    st7789_draw_text(&tft_dev, 10, 30, "ESP32 Demo", ST7789_CYAN, ST7789_BLACK);
    ESP_LOGI(TAG, "  Text displayed successfully");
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
    st7789_fill_screen(&tft_dev, ST7789_BLACK);
    st7789_draw_text(&tft_dev, 10, 10, "SD Card OK!", ST7789_GREEN, ST7789_BLACK);
    
    char info_text[64];
    snprintf(info_text, sizeof(info_text), "Size: %llu MB", sd_mgr.total_bytes / (1024 * 1024));
    st7789_draw_text(&tft_dev, 10, 30, info_text, ST7789_WHITE, ST7789_BLACK);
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
        st7789_fill_rect(&tft_dev, 0, y, TFT_WIDTH / 3, 1, color);
        
        color = ((y * 63) / TFT_HEIGHT) << 5; // 绿色渐变
        st7789_fill_rect(&tft_dev, TFT_WIDTH / 3, y, TFT_WIDTH / 3, 1, color);
        
        color = (y * 31) / TFT_HEIGHT; // 蓝色渐变
        st7789_fill_rect(&tft_dev, TFT_WIDTH * 2 / 3, y, TFT_WIDTH / 3, 1, color);
    }
    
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
    st7789_config_t tft_config = {
        .spi_host = TFT_SPI_HOST,
        .mosi_pin = TFT_MOSI_PIN,
        .sclk_pin = TFT_SCLK_PIN,
        .cs_pin = TFT_CS_PIN,
        .dc_pin = TFT_DC_PIN,
        .rst_pin = TFT_RST_PIN,
        .bl_pin = TFT_BL_PIN,
        .width = TFT_WIDTH,
        .height = TFT_HEIGHT,
        .col_offset = 0,    // 列偏移
        .row_offset = 80,   // 行偏移（IPS屏幕）
        .clock_speed_hz = TFT_SPI_CLOCK_HZ,
    };
    
    if (st7789_init(&tft_dev, &tft_config) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize ST7789");
        return;
    }
    
    ESP_LOGI(TAG, "ST7789 initialized successfully");
    
    // 显示初始化信息
    ESP_LOGI(TAG, "Displaying initialization message...");
    st7789_fill_screen(&tft_dev, ST7789_BLACK);
    st7789_draw_text(&tft_dev, 10, 10, "Initializing...", ST7789_WHITE, ST7789_BLACK);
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
        st7789_fill_screen(&tft_dev, ST7789_BLACK);
        st7789_draw_text(&tft_dev, 10, 10, "SD Card Error!", ST7789_RED, ST7789_BLACK);
        st7789_draw_text(&tft_dev, 10, 30, "Check connection", ST7789_YELLOW, ST7789_BLACK);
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
        ESP_LOGI(TAG, "Loop iteration: %d", counter);
        
        // 清屏
        st7789_fill_screen(&tft_dev, ST7789_BLACK);
        
        // 显示计数器
        char text[32];
        snprintf(text, sizeof(text), "Count: %d", counter++);
        st7789_draw_text(&tft_dev, 10, 10, text, ST7789_YELLOW, ST7789_BLACK);
        st7789_draw_text(&tft_dev, 10, 30, "Demo Running", ST7789_CYAN, ST7789_BLACK);
        
        // 绘制随机矩形
        ESP_LOGI(TAG, "Drawing random rectangles...");
        for (int i = 0; i < 5; i++) {
            uint16_t x = esp_random() % (TFT_WIDTH - 40);
            uint16_t y = esp_random() % (TFT_HEIGHT - 40);
            uint16_t color = esp_random() & 0xFFFF;
            ESP_LOGD(TAG, "  Rectangle %d: pos(%d,%d) color(0x%04X)", i, x, y, color);
            st7789_fill_rect(&tft_dev, x, y, 40, 40, color);
        }
        
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

