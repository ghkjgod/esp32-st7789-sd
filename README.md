# ESP32 ST7789 + SD Card Demo

基于ESP-IDF的ST7789显示屏和SD卡硬件测试程序。

## 硬件连接

### ST7789 TFT显示屏 (240x240)
```
ST7789    ESP32
------    -----
MOSI  ->  GPIO 23
SCLK  ->  GPIO 18
CS    ->  未使用 (软件控制)
DC    ->  GPIO 5
RST   ->  GPIO 4
BL    ->  GPIO 22
VCC   ->  3.3V
GND   ->  GND
```

### SD卡模块
```
SD卡      ESP32
------    -----
MOSI  ->  GPIO 13
MISO  ->  GPIO 12
SCLK  ->  GPIO 14
CS    ->  GPIO 15
VCC   ->  3.3V
GND   ->  GND
```

**注意：** TFT和SD卡使用独立的SPI总线，互不干扰。

## 架构设计

### 模块结构

```
main/
 main.c              # 主程序和测试Demo
 st7789.c/h          # ST7789显示屏驱动
 sd_manager.c/h      # SD卡管理模块
 hardware_config.h   # 硬件引脚配置
 config_check.h      # 编译时配置检查
```

### ST7789驱动模块

**功能特性：**
- 硬件SPI通信（40MHz高速）
- 支持RGB565颜色格式
- 基本图形绘制（填充、矩形、像素）
- 简单文本显示（8x8字体）
- 背光控制

**核心API：**
```c
// 初始化显示屏
esp_err_t st7789_init(st7789_dev_t *dev, const st7789_config_t *config);

// 填充颜色
void st7789_fill(st7789_dev_t *dev, uint16_t color);

// 绘制矩形
void st7789_draw_rect(st7789_dev_t *dev, uint16_t x, uint16_t y, 
                      uint16_t w, uint16_t h, uint16_t color);

// 显示文本
void st7789_draw_text(st7789_dev_t *dev, uint16_t x, uint16_t y, 
                      const char *text, uint16_t color, uint16_t bg_color);
```

**设计要点：**
- 使用SPI2_HOST（HSPI）
- DMA传输提高性能
- 支持CS引脚为GPIO_NUM_NC（不使用硬件CS）
- 详细的初始化日志便于调试

### SD卡管理模块

**功能特性：**
- FAT32文件系统支持
- 文件读写操作
- 目录列表
- 容量信息查询
- I/O性能测试

**核心API：**
```c
// 初始化SD卡
esp_err_t sd_manager_init(sd_manager_config_t *config);

// 文件操作
esp_err_t sd_manager_write_file(const char *path, const char *data, size_t size);
esp_err_t sd_manager_read_file(const char *path, char *buffer, size_t *size);

// 目录操作
esp_err_t sd_manager_list_dir(const char *path);

// 性能测试
esp_err_t sd_manager_test_io(const char *test_file, size_t test_size);
```

**设计要点：**
- 使用SPI3_HOST（VSPI）
- SDSPI模式（兼容性好）
- 最大5个同时打开的文件
- 自动挂载到/sdcard

### Demo程序

**测试内容：**
1. **颜色测试** - 红、绿、蓝全屏填充
2. **图形测试** - 绘制彩色矩形
3. **文本测试** - 显示文字信息
4. **SD卡测试** - 读写文件、列出目录
5. **RGB渐变** - 256色渐变显示
6. **循环动画** - 计数器+随机方块

**日志输出：**
程序运行时输出详细的调试日志，包括：
- 硬件配置信息
- 初始化步骤
- 每个测试的执行过程
- 错误信息和诊断

## 编译和烧录

### 编译

使用提供的PowerShell脚本：

```powershell
.\build.ps1
```

### 烧录

```bash
esptool.py -p COM3 write_flash @build/flash_args
```

将COM3替换为实际的串口号。

## 配置修改

如需修改硬件引脚，编辑 `main/hardware_config.h`：

```c
// ST7789配置
#define TFT_MOSI_PIN        23
#define TFT_SCLK_PIN        18
#define TFT_CS_PIN          GPIO_NUM_NC  // 不使用
#define TFT_DC_PIN          5
#define TFT_RST_PIN         4
#define TFT_BL_PIN          22

// SD卡配置
#define SD_MOSI_PIN         13
#define SD_MISO_PIN         12
#define SD_SCLK_PIN         14
#define SD_CS_PIN           15
```

修改后重新编译即可。

## 技术细节

### SPI总线分配

- **TFT显示屏**: SPI2_HOST (HSPI)
  - 时钟频率: 40MHz
  - 模式: Mode 0
  - DMA: 启用

- **SD卡**: SPI3_HOST (VSPI)
  - 时钟频率: 20MHz (SDMMC_FREQ_DEFAULT)
  - 模式: SDSPI
  - DMA: 启用

### 颜色格式

使用RGB565格式（16位色）：
- 红色: 5位 (0-31)
- 绿色: 6位 (0-63)
- 蓝色: 5位 (0-31)

宏定义：
```c
#define RGB565(r, g, b) (((r & 0x1F) << 11) | ((g & 0x3F) << 5) | (b & 0x1F))
```

### 内存管理

- ST7789使用DMA缓冲区进行SPI传输
- SD卡使用VFS层管理文件系统
- 所有动态内存分配都有错误检查

## 故障排除

### 显示屏无显示
1. 检查硬件连接是否正确
2. 确认背光引脚(BL)是否正常
3. 查看串口日志中的初始化信息
4. 测量SPI信号是否正常

### SD卡初始化失败
1. 确认SD卡已格式化为FAT32
2. 检查SPI引脚连接
3. 尝试降低SPI时钟频率
4. 查看日志中的具体错误信息

### 编译错误
1. 确认ESP-IDF版本为v6.0.1+
2. 检查所有依赖是否安装
3. 清理构建目录后重新编译：`.\build.ps1 clean`

## 依赖

- ESP-IDF v6.0.1
- ESP32 (非S2/S3/C3)
- ST7789 TFT显示屏 (240x240)
- SD卡模块 (SPI接口)

## 许可

本项目仅用于硬件测试和学习目的。