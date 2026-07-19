/*
 * ESP32 + ST7789 Wi-Fi radar
 */

#include "esp_log.h"
#include "esp_idf_version.h"
#include "st7789.h"

#include "hardware_config.h"
#include "wifi_radar.h"

static const char *TAG = "MAIN";
static TFT_t s_tft;

void app_main(void)
{
    ESP_LOGI(TAG, "Starting ESP32 Wi-Fi radar");
    ESP_LOGI(TAG, "ESP-IDF: %s", esp_get_idf_version());

    spi_clock_speed(TFT_SPI_CLOCK_HZ);
    spi_master_init(&s_tft,
                    TFT_MOSI_PIN,
                    TFT_SCLK_PIN,
                    TFT_CS_PIN == GPIO_NUM_NC ? -1 : TFT_CS_PIN,
                    TFT_DC_PIN,
                    TFT_RST_PIN == GPIO_NUM_NC ? -1 : TFT_RST_PIN,
                    TFT_BL_PIN == GPIO_NUM_NC ? -1 : TFT_BL_PIN);
    lcdInit(&s_tft, TFT_WIDTH, TFT_HEIGHT, 0, 0);

    /* Match the physical mounting direction of this display module. */
    spi_master_write_command(&s_tft, 0x36);
    spi_master_write_data_byte(&s_tft, TFT_MADCTL_VALUE);

    /* A framebuffer makes the animated sweep flicker-free. */
    lcdEnableFrameBuffer(&s_tft);
    if (!lcdIsFrameBuffer(&s_tft)) {
        ESP_LOGW(TAG, "Framebuffer allocation failed; using direct drawing");
    }

    wifi_radar_run(&s_tft);
}
