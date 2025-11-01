#ifndef SD_MANAGER_H
#define SD_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "driver/spi_common.h"
#include "driver/gpio.h"

// SD卡配置结构体
typedef struct {
    spi_host_device_t spi_host;
    gpio_num_t mosi_pin;
    gpio_num_t miso_pin;
    gpio_num_t sclk_pin;
    gpio_num_t cs_pin;
    int max_files;              // 最大同时打开文件数
} sd_manager_config_t;

// SD卡管理器句柄
typedef struct {
    bool initialized;
    char mount_point[16];
    uint64_t total_bytes;
    uint64_t used_bytes;
} sd_manager_t;

/**
 * @brief 初始化SD卡
 * 
 * @param manager SD卡管理器句柄
 * @param config 配置参数
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_init(sd_manager_t *manager, const sd_manager_config_t *config);

/**
 * @brief 卸载SD卡
 * 
 * @param manager SD卡管理器句柄
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_deinit(sd_manager_t *manager);

/**
 * @brief 列出目录内容
 * 
 * @param manager SD卡管理器句柄
 * @param path 目录路径
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_list_dir(sd_manager_t *manager, const char *path);

/**
 * @brief 检查文件是否存在
 * 
 * @param manager SD卡管理器句柄
 * @param path 文件路径
 * @return true 文件存在
 * @return false 文件不存在
 */
bool sd_manager_file_exists(sd_manager_t *manager, const char *path);

/**
 * @brief 读取文件内容
 * 
 * @param manager SD卡管理器句柄
 * @param path 文件路径
 * @param buffer 缓冲区
 * @param size 缓冲区大小
 * @return int 实际读取的字节数，-1表示失败
 */
int sd_manager_read_file(sd_manager_t *manager, const char *path, uint8_t *buffer, size_t size);

/**
 * @brief 写入文件
 * 
 * @param manager SD卡管理器句柄
 * @param path 文件路径
 * @param data 数据
 * @param size 数据大小
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_write_file(sd_manager_t *manager, const char *path, const uint8_t *data, size_t size);

/**
 * @brief 追加写入文件
 * 
 * @param manager SD卡管理器句柄
 * @param path 文件路径
 * @param data 数据
 * @param size 数据大小
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_append_file(sd_manager_t *manager, const char *path, const uint8_t *data, size_t size);

/**
 * @brief 删除文件
 * 
 * @param manager SD卡管理器句柄
 * @param path 文件路径
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_delete_file(sd_manager_t *manager, const char *path);

/**
 * @brief 创建目录
 * 
 * @param manager SD卡管理器句柄
 * @param path 目录路径
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_create_dir(sd_manager_t *manager, const char *path);

/**
 * @brief 获取SD卡信息
 * 
 * @param manager SD卡管理器句柄
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_get_info(sd_manager_t *manager);

/**
 * @brief 测试SD卡读写性能
 * 
 * @param manager SD卡管理器句柄
 * @param path 测试文件路径
 * @return esp_err_t ESP_OK表示成功
 */
esp_err_t sd_manager_test_io(sd_manager_t *manager, const char *path);

#endif // SD_MANAGER_H

