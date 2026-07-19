#include "wifi_radar.h"

#include <inttypes.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include "hardware_config.h"
#include "mini_font.h"

#define SCAN_DONE_BIT BIT0
#define RADAR_CENTER_X 120
#define RADAR_CENTER_Y 109
#define RADAR_RADIUS 82
#define FOOTER_TOP 198
#define DEG_TO_RAD 0.01745329251994329577f

static const char *TAG = "WIFI_RADAR";

typedef struct {
    TFT_t *tft;
    EventGroupHandle_t events;
    wifi_ap_record_t access_points[CONFIG_WIFI_RADAR_MAX_APS];
    uint16_t displayed_count;
    uint16_t total_count;
    uint32_t scan_sequence;
    uint32_t scan_status;
    bool scanning;
    TickType_t last_scan_completed;
} radar_state_t;

static int clamp_int(int value, int low, int high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

static uint32_t bssid_hash(const uint8_t bssid[6])
{
    uint32_t hash = 2166136261u;
    for (int i = 0; i < 6; ++i) {
        hash ^= bssid[i];
        hash *= 16777619u;
    }
    return hash;
}

static void point_at_angle(float degrees, int radius, int *x, int *y)
{
    float radians = (degrees - 90.0f) * DEG_TO_RAD;
    *x = RADAR_CENTER_X + (int)lroundf(cosf(radians) * radius);
    *y = RADAR_CENTER_Y + (int)lroundf(sinf(radians) * radius);
}

static uint16_t ap_color(int rssi)
{
    if (rssi >= -55) return rgb565(30, 255, 100);
    if (rssi >= -70) return rgb565(255, 210, 30);
    return rgb565(255, 70, 70);
}

static void readable_ssid(const wifi_ap_record_t *ap, char *output, size_t size)
{
    if (size == 0) return;
    if (ap->ssid[0] == '\0') {
        snprintf(output, size, "HIDDEN");
        return;
    }

    size_t out = 0;
    for (size_t i = 0; i < sizeof(ap->ssid) && ap->ssid[i] != '\0' && out + 1 < size; ++i) {
        uint8_t ch = ap->ssid[i];
        if (ch >= 'a' && ch <= 'z') ch = (uint8_t)(ch - 'a' + 'A');
        output[out++] = (ch >= 32 && ch <= 126) ? (char)ch : '?';
    }
    output[out] = '\0';
}

static void wifi_event_handler(void *arg, esp_event_base_t event_base,
                               int32_t event_id, void *event_data)
{
    radar_state_t *state = (radar_state_t *)arg;
    if (event_base != WIFI_EVENT || event_id != WIFI_EVENT_SCAN_DONE) {
        return;
    }

    const wifi_event_sta_scan_done_t *done =
        (const wifi_event_sta_scan_done_t *)event_data;
    state->scan_status = done->status;
    xEventGroupSetBits(state->events, SCAN_DONE_BIT);
}

static void init_wifi(radar_state_t *state)
{
    esp_err_t error = nvs_flash_init();
    if (error == ESP_ERR_NVS_NO_FREE_PAGES || error == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        error = nvs_flash_init();
    }
    ESP_ERROR_CHECK(error);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    esp_netif_t *station = esp_netif_create_default_wifi_sta();
    ESP_ERROR_CHECK(station == NULL ? ESP_FAIL : ESP_OK);

    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&config));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_SCAN_DONE,
                                               wifi_event_handler, state));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());
}

static void start_scan(radar_state_t *state)
{
    wifi_scan_config_t config = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = true,
        .scan_type = WIFI_SCAN_TYPE_ACTIVE,
        .scan_time.active = {
            .min = 20,
            .max = 80,
        },
    };

    esp_err_t error = esp_wifi_scan_start(&config, false);
    if (error == ESP_OK) {
        state->scanning = true;
        ESP_LOGI(TAG, "Scan %" PRIu32 " started", state->scan_sequence + 1);
    } else {
        state->scanning = false;
        state->last_scan_completed = xTaskGetTickCount();
        ESP_LOGE(TAG, "Could not start scan: %s", esp_err_to_name(error));
    }
}

static void collect_scan_results(radar_state_t *state)
{
    state->scanning = false;
    state->last_scan_completed = xTaskGetTickCount();
    ++state->scan_sequence;

    if (state->scan_status != 0) {
        ESP_LOGE(TAG, "Scan %" PRIu32 " failed with status %" PRIu32,
                 state->scan_sequence, state->scan_status);
        esp_wifi_clear_ap_list();
        return;
    }

    uint16_t total = 0;
    esp_err_t error = esp_wifi_scan_get_ap_num(&total);
    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Could not read AP count: %s", esp_err_to_name(error));
        esp_wifi_clear_ap_list();
        return;
    }

    uint16_t requested = total;
    if (requested > CONFIG_WIFI_RADAR_MAX_APS) {
        requested = CONFIG_WIFI_RADAR_MAX_APS;
    }
    memset(state->access_points, 0, sizeof(state->access_points));
    if (requested > 0) {
        error = esp_wifi_scan_get_ap_records(&requested, state->access_points);
    } else {
        error = esp_wifi_clear_ap_list();
    }

    if (error != ESP_OK) {
        ESP_LOGE(TAG, "Could not read AP records: %s", esp_err_to_name(error));
        state->displayed_count = 0;
        state->total_count = 0;
        esp_wifi_clear_ap_list();
        return;
    }

    state->displayed_count = requested;
    state->total_count = total;
    ESP_LOGI(TAG, "Scan %" PRIu32 ": found %u APs, displaying %u",
             state->scan_sequence, total, requested);

    for (uint16_t i = 0; i < requested && i < 5; ++i) {
        char ssid[34];
        readable_ssid(&state->access_points[i], ssid, sizeof(ssid));
        ESP_LOGI(TAG, "  %-20s RSSI=%d channel=%u",
                 ssid, state->access_points[i].rssi,
                 state->access_points[i].primary);
    }
}

static void draw_header(radar_state_t *state)
{
    TFT_t *tft = state->tft;
    const uint16_t green = rgb565(70, 255, 150);
    mini_font_draw_text(tft, 7, 3, "WI-FI RADAR", green, 2);
    lcdDrawLine(tft, 0, 20, TFT_WIDTH - 1, 20, rgb565(0, 70, 55));

    char count[8];
    snprintf(count, sizeof(count), "%02u", state->total_count > 99 ? 99 : state->total_count);
    mini_font_draw_text(tft, 205, 6, count, WHITE, 1);
    lcdDrawFillCircle(tft, 230, 9, 3,
                      state->scanning ? rgb565(255, 190, 20) : green);
}

static void draw_grid(TFT_t *tft)
{
    uint16_t grid = rgb565(0, 60, 48);
    uint16_t grid_dim = rgb565(0, 34, 29);
    lcdDrawCircle(tft, RADAR_CENTER_X, RADAR_CENTER_Y, RADAR_RADIUS, grid);
    lcdDrawCircle(tft, RADAR_CENTER_X, RADAR_CENTER_Y, 55, grid_dim);
    lcdDrawCircle(tft, RADAR_CENTER_X, RADAR_CENTER_Y, 28, grid_dim);
    lcdDrawLine(tft, RADAR_CENTER_X - RADAR_RADIUS, RADAR_CENTER_Y,
                RADAR_CENTER_X + RADAR_RADIUS, RADAR_CENTER_Y, grid_dim);
    lcdDrawLine(tft, RADAR_CENTER_X, RADAR_CENTER_Y - RADAR_RADIUS,
                RADAR_CENTER_X, RADAR_CENTER_Y + RADAR_RADIUS, grid_dim);
    lcdDrawFillCircle(tft, RADAR_CENTER_X, RADAR_CENTER_Y, 2, rgb565(80, 255, 160));

    mini_font_draw_text(tft, 116, 23, "N", rgb565(60, 140, 110), 1);
}

static void draw_sweep(TFT_t *tft, float sweep_angle)
{
    const uint16_t trails[] = {
        rgb565(10, 55, 34),
        rgb565(10, 95, 50),
        rgb565(20, 155, 75),
        rgb565(80, 255, 150),
    };
    for (int i = 0; i < 4; ++i) {
        int x, y;
        point_at_angle(sweep_angle - (float)(9 - i * 3), RADAR_RADIUS - 2, &x, &y);
        lcdDrawLine(tft, RADAR_CENTER_X, RADAR_CENTER_Y,
                    (uint16_t)x, (uint16_t)y, trails[i]);
    }
}

static void draw_access_points(radar_state_t *state)
{
    for (uint16_t i = 0; i < state->displayed_count; ++i) {
        const wifi_ap_record_t *ap = &state->access_points[i];
        float angle = (float)(bssid_hash(ap->bssid) % 360u);
        int distance = ((-ap->rssi - 30) * (RADAR_RADIUS - 10)) / 70;
        distance = clamp_int(distance, 7, RADAR_RADIUS - 7);

        int x, y;
        point_at_angle(angle, distance, &x, &y);
        int dot_radius = ap->rssi >= -55 ? 4 : (ap->rssi >= -70 ? 3 : 2);
        uint16_t color = ap_color(ap->rssi);

        if (i == 0) {
            lcdDrawCircle(state->tft, (uint16_t)x, (uint16_t)y,
                          (uint16_t)(dot_radius + 2), WHITE);
        }
        if (ap->authmode == WIFI_AUTH_OPEN) {
            lcdDrawCircle(state->tft, (uint16_t)x, (uint16_t)y,
                          (uint16_t)dot_radius, color);
        } else {
            lcdDrawFillCircle(state->tft, (uint16_t)x, (uint16_t)y,
                              (uint16_t)dot_radius, color);
        }

        if (i < 3) {
            char label[10];
            readable_ssid(ap, label, sizeof(label));
            int width = mini_font_text_width(label, 1);
            int label_x = x + dot_radius + 3;
            if (label_x + width >= TFT_WIDTH) label_x = x - dot_radius - 3 - width;
            int label_y = clamp_int(y - 3, 23, FOOTER_TOP - 9);
            mini_font_draw_text(state->tft, (int16_t)label_x, (int16_t)label_y,
                                label, color, 1);
        }
    }
}

static void draw_footer(radar_state_t *state)
{
    TFT_t *tft = state->tft;
    uint16_t dim = rgb565(75, 150, 120);
    lcdDrawLine(tft, 0, FOOTER_TOP, TFT_WIDTH - 1, FOOTER_TOP, rgb565(0, 70, 55));

    char line[40];
    int strongest = state->displayed_count > 0 ? state->access_points[0].rssi : -100;
    snprintf(line, sizeof(line), "AP %u  BEST %d DBM", state->total_count, strongest);
    mini_font_draw_text(tft, 5, 202, line, WHITE, 1);

    if (state->displayed_count > 0) {
        char ssid[22];
        readable_ssid(&state->access_points[0], ssid, sizeof(ssid));
        snprintf(line, sizeof(line), "%s  CH %u", ssid, state->access_points[0].primary);
    } else {
        snprintf(line, sizeof(line), "NO NETWORKS YET");
    }
    mini_font_draw_text(tft, 5, 214, line, ap_color(strongest), 1);

    if (state->scanning) {
        snprintf(line, sizeof(line), "SCANNING  #%" PRIu32, state->scan_sequence + 1);
    } else {
        TickType_t elapsed = xTaskGetTickCount() - state->last_scan_completed;
        uint32_t interval_ticks = pdMS_TO_TICKS(CONFIG_WIFI_RADAR_SCAN_INTERVAL_SECONDS * 1000);
        uint32_t remaining = elapsed >= interval_ticks ? 0 :
            (uint32_t)((interval_ticks - elapsed + configTICK_RATE_HZ - 1) / configTICK_RATE_HZ);
        snprintf(line, sizeof(line), "NEXT SCAN IN %" PRIu32 "S", remaining);
    }
    mini_font_draw_text(tft, 5, 226, line, dim, 1);
}

static void rotate_framebuffer_180(TFT_t *tft)
{
#if TFT_SOFTWARE_ROTATE_180
    if (!lcdIsFrameBuffer(tft) || tft->_frame_buffer == NULL) {
        return;
    }

    size_t pixel_count = (size_t)tft->_width * tft->_height;
    for (size_t left = 0, right = pixel_count - 1; left < right; ++left, --right) {
        uint16_t pixel = tft->_frame_buffer[left];
        tft->_frame_buffer[left] = tft->_frame_buffer[right];
        tft->_frame_buffer[right] = pixel;
    }
#endif
}

static void render_frame(radar_state_t *state, float sweep_angle)
{
    lcdFillScreen(state->tft, rgb565(0, 7, 8));
    draw_header(state);
    draw_grid(state->tft);
    draw_sweep(state->tft, sweep_angle);
    draw_access_points(state);
    draw_footer(state);
    rotate_framebuffer_180(state->tft);
    lcdDrawFinish(state->tft);
}

void wifi_radar_run(TFT_t *tft)
{
    /* Keep the AP table off app_main's small 3.5 KiB stack. */
    static radar_state_t state;
    memset(&state, 0, sizeof(state));
    state.tft = tft;
    state.events = xEventGroupCreate();
    state.last_scan_completed = xTaskGetTickCount();
    ESP_ERROR_CHECK(state.events == NULL ? ESP_ERR_NO_MEM : ESP_OK);

    init_wifi(&state);
    start_scan(&state);

    TickType_t last_frame = xTaskGetTickCount();
    TickType_t frame_period = pdMS_TO_TICKS(1000 / CONFIG_WIFI_RADAR_FRAMES_PER_SECOND);
    if (frame_period == 0) frame_period = 1;
    float sweep_angle = 0.0f;

    while (true) {
        EventBits_t bits = xEventGroupWaitBits(state.events, SCAN_DONE_BIT,
                                               pdTRUE, pdFALSE, 0);
        if ((bits & SCAN_DONE_BIT) != 0) {
            collect_scan_results(&state);
        }

        TickType_t now = xTaskGetTickCount();
        TickType_t interval = pdMS_TO_TICKS(CONFIG_WIFI_RADAR_SCAN_INTERVAL_SECONDS * 1000);
        if (!state.scanning && (now - state.last_scan_completed) >= interval) {
            start_scan(&state);
        }

        render_frame(&state, sweep_angle);
        sweep_angle += 90.0f / CONFIG_WIFI_RADAR_FRAMES_PER_SECOND;
        if (sweep_angle >= 360.0f) sweep_angle -= 360.0f;
        vTaskDelayUntil(&last_frame, frame_period);
    }
}
