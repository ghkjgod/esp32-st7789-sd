#include "sd_manager.h"
#include <string.h>
#include <sys/unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdspi_host.h"
#include "esp_log.h"
#include "esp_timer.h"

static const char *TAG = "SD_MANAGER";

esp_err_t sd_manager_init(sd_manager_t *manager, const sd_manager_config_t *config)
{
    esp_err_t ret;

    // 设置挂载点
    strcpy(manager->mount_point, "/sdcard");
    manager->initialized = false;

    ESP_LOGI(TAG, "Initializing SD card...");
    ESP_LOGI(TAG, "  SPI Host: %d", config->spi_host);
    ESP_LOGI(TAG, "  MOSI: %d, MISO: %d, SCLK: %d, CS: %d",
             config->mosi_pin, config->miso_pin, config->sclk_pin, config->cs_pin);
    ESP_LOGI(TAG, "  Max files: %d", config->max_files);

    // SD卡挂载配置
    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = config->max_files,
        .allocation_unit_size = 16 * 1024
    };

    sdmmc_card_t *card;

    // 配置GPIO上拉（必须在SPI初始化之前）
    gpio_set_pull_mode(config->mosi_pin, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(config->miso_pin, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(config->sclk_pin, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(config->cs_pin, GPIO_PULLUP_ONLY);

    // 等待GPIO稳定
    vTaskDelay(pdMS_TO_TICKS(100));

    // SPI总线配置
    spi_bus_config_t bus_cfg = {
        .mosi_io_num = config->mosi_pin,
        .miso_io_num = config->miso_pin,
        .sclk_io_num = config->sclk_pin,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4000,
        .flags = SPICOMMON_BUSFLAG_MASTER,
    };

    // 使用SPI_DMA_CH_AUTO让系统自动分配DMA通道，避免与TFT冲突
    ret = spi_bus_initialize(config->spi_host, &bus_cfg, SPI_DMA_CH_AUTO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize bus: %s", esp_err_to_name(ret));
        return ret;
    }

    // SPI总线配置 - 使用8MHz工作频率（平衡速度和稳定性）
    sdmmc_host_t host = SDSPI_HOST_DEFAULT();
    host.slot = config->spi_host;
    host.max_freq_khz = 9000;  // 8MHz工作频率
    host.command_timeout_ms = 2000;  // 增加超时时间

    ESP_LOGI(TAG, "Using SD card frequency: %d kHz", host.max_freq_khz);

    // SD卡槽配置
    sdspi_device_config_t slot_config = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_config.gpio_cs = config->cs_pin;
    slot_config.host_id = config->spi_host;
    
    // 挂载文件系统
    ret = esp_vfs_fat_sdspi_mount(manager->mount_point, &host, &slot_config, &mount_config, &card);
    
    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Failed to mount filesystem.");
        } else {
            ESP_LOGE(TAG, "Failed to initialize the card (%s).", esp_err_to_name(ret));
        }
        return ret;
    }
    
    manager->initialized = true;
    
    // 打印SD卡信息
    sdmmc_card_print_info(stdout, card);
    
    // 获取容量信息
    FATFS *fs;
    DWORD fre_clust;
    if (f_getfree("0:", &fre_clust, &fs) == FR_OK) {
        uint64_t total_sectors = (fs->n_fatent - 2) * fs->csize;
        uint64_t free_sectors = fre_clust * fs->csize;
        
        manager->total_bytes = total_sectors * fs->ssize;
        manager->used_bytes = manager->total_bytes - (free_sectors * fs->ssize);
        
        ESP_LOGI(TAG, "SD card size: %llu MB", manager->total_bytes / (1024 * 1024));
        ESP_LOGI(TAG, "SD card used: %llu MB", manager->used_bytes / (1024 * 1024));
    }
    
    ESP_LOGI(TAG, "SD card initialized successfully");
    return ESP_OK;
}

esp_err_t sd_manager_deinit(sd_manager_t *manager)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    esp_err_t ret = esp_vfs_fat_sdcard_unmount(manager->mount_point, NULL);
    if (ret == ESP_OK) {
        manager->initialized = false;
        ESP_LOGI(TAG, "SD card unmounted");
    }
    return ret;
}

esp_err_t sd_manager_list_dir(sd_manager_t *manager, const char *path)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", manager->mount_point, path);
    
    DIR *dir = opendir(full_path);
    if (!dir) {
        ESP_LOGE(TAG, "Failed to open directory: %s", full_path);
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Listing directory: %s", path);
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        char entry_path[512];
        snprintf(entry_path, sizeof(entry_path), "%s/%s", full_path, entry->d_name);
        
        struct stat st;
        if (stat(entry_path, &st) == 0) {
            if (S_ISDIR(st.st_mode)) {
                ESP_LOGI(TAG, "  DIR : %s", entry->d_name);
            } else {
                ESP_LOGI(TAG, "  FILE: %s (size: %ld bytes)", entry->d_name, st.st_size);
            }
        }
    }
    
    closedir(dir);
    return ESP_OK;
}

bool sd_manager_file_exists(sd_manager_t *manager, const char *path)
{
    if (!manager->initialized) {
        return false;
    }
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", manager->mount_point, path);
    
    struct stat st;
    return (stat(full_path, &st) == 0);
}

int sd_manager_read_file(sd_manager_t *manager, const char *path, uint8_t *buffer, size_t size)
{
    if (!manager->initialized) {
        return -1;
    }
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", manager->mount_point, path);
    
    FILE *f = fopen(full_path, "rb");
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open file for reading: %s", full_path);
        return -1;
    }
    
    int bytes_read = fread(buffer, 1, size, f);
    fclose(f);
    
    ESP_LOGI(TAG, "Read %d bytes from %s", bytes_read, path);
    return bytes_read;
}

esp_err_t sd_manager_write_file(sd_manager_t *manager, const char *path, const uint8_t *data, size_t size)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", manager->mount_point, path);
    
    FILE *f = fopen(full_path, "wb");
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open file for writing: %s", full_path);
        return ESP_FAIL;
    }
    
    size_t written = fwrite(data, 1, size, f);
    fclose(f);
    
    if (written != size) {
        ESP_LOGE(TAG, "Write failed: expected %d bytes, wrote %d bytes", size, written);
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Wrote %d bytes to %s", written, path);
    return ESP_OK;
}

esp_err_t sd_manager_append_file(sd_manager_t *manager, const char *path, const uint8_t *data, size_t size)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", manager->mount_point, path);
    
    FILE *f = fopen(full_path, "ab");
    if (f == NULL) {
        ESP_LOGE(TAG, "Failed to open file for appending: %s", full_path);
        return ESP_FAIL;
    }
    
    size_t written = fwrite(data, 1, size, f);
    fclose(f);
    
    if (written != size) {
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Appended %d bytes to %s", written, path);
    return ESP_OK;
}

esp_err_t sd_manager_delete_file(sd_manager_t *manager, const char *path)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", manager->mount_point, path);
    
    if (unlink(full_path) != 0) {
        ESP_LOGE(TAG, "Failed to delete file: %s", full_path);
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Deleted file: %s", path);
    return ESP_OK;
}

esp_err_t sd_manager_create_dir(sd_manager_t *manager, const char *path)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    char full_path[256];
    snprintf(full_path, sizeof(full_path), "%s%s", manager->mount_point, path);
    
    if (mkdir(full_path, 0775) != 0) {
        ESP_LOGE(TAG, "Failed to create directory: %s", full_path);
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Created directory: %s", path);
    return ESP_OK;
}

esp_err_t sd_manager_get_info(sd_manager_t *manager)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    ESP_LOGI(TAG, "=== SD Card Info ===");
    ESP_LOGI(TAG, "Total: %llu MB", manager->total_bytes / (1024 * 1024));
    ESP_LOGI(TAG, "Used:  %llu MB", manager->used_bytes / (1024 * 1024));
    ESP_LOGI(TAG, "Free:  %llu MB", (manager->total_bytes - manager->used_bytes) / (1024 * 1024));
    
    return ESP_OK;
}

esp_err_t sd_manager_test_io(sd_manager_t *manager, const char *path)
{
    if (!manager->initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    ESP_LOGI(TAG, "Testing SD card I/O performance...");
    
    const size_t test_size = 4096;
    uint8_t *test_data = malloc(test_size);
    if (!test_data) {
        return ESP_ERR_NO_MEM;
    }
    
    // 填充测试数据
    for (int i = 0; i < test_size; i++) {
        test_data[i] = i & 0xFF;
    }
    
    // 写入测试
    int64_t start = esp_timer_get_time();
    esp_err_t ret = sd_manager_write_file(manager, path, test_data, test_size);
    int64_t write_time = esp_timer_get_time() - start;
    
    if (ret != ESP_OK) {
        free(test_data);
        return ret;
    }
    
    // 读取测试
    uint8_t *read_data = malloc(test_size);
    if (!read_data) {
        free(test_data);
        return ESP_ERR_NO_MEM;
    }
    
    start = esp_timer_get_time();
    int bytes_read = sd_manager_read_file(manager, path, read_data, test_size);
    int64_t read_time = esp_timer_get_time() - start;
    
    // 验证数据
    bool verify_ok = (bytes_read == test_size) && (memcmp(test_data, read_data, test_size) == 0);
    
    ESP_LOGI(TAG, "Write: %lld us (%.2f KB/s)", write_time, (test_size / 1024.0) / (write_time / 1000000.0));
    ESP_LOGI(TAG, "Read:  %lld us (%.2f KB/s)", read_time, (test_size / 1024.0) / (read_time / 1000000.0));
    ESP_LOGI(TAG, "Verify: %s", verify_ok ? "OK" : "FAILED");
    
    free(test_data);
    free(read_data);
    
    return verify_ok ? ESP_OK : ESP_FAIL;
}

