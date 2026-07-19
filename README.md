# ESP32 ST7789 Wi-Fi Radar

一个基于 ESP-IDF 6.0.1 的 240×240 Wi-Fi 雷达。设备不需要连接路由器，启动后会周期扫描附近的 2.4 GHz Wi-Fi，并在 ST7789 上显示动画雷达图。

## 功能

- 异步主动扫描，扫描期间雷达动画不会停止
- 绿色旋转扫描线，约 4 秒旋转一周
- 最多显示信号最强的 24 个 AP
- 显示 AP 总数、最强网络、RSSI 和信道
- 内置 5×7 字体，不依赖 SD 卡或字体文件
- 使用 240×240 RGB565 帧缓冲，避免动画闪烁
- 串口输出每次扫描中最强的 5 个网络

## 雷达图含义

- 距离中心越近：RSSI 越强
- 绿色：`RSSI >= -55 dBm`
- 黄色：`-70 dBm <= RSSI < -55 dBm`
- 红色：`RSSI < -70 dBm`
- 实心点：加密网络
- 空心点：开放网络
- 白色外圈：本次扫描中信号最强的网络

普通 ESP32 只有单天线，不能判断 AP 的真实方向。因此圆周角度由 BSSID 稳定映射，仅用于把 AP 分散显示；本项目不是无线电测向仪。

## 硬件连接

### ST7789 240×240

| ST7789 | ESP32 |
|---|---:|
| MOSI | GPIO 23 |
| SCLK | GPIO 18 |
| CS | 不使用 |
| DC | GPIO 5 |
| RST | GPIO 4 |
| BL | GPIO 22 |
| VCC | 3.3 V |
| GND | GND |

如需修改引脚或 SPI 频率，编辑 `main/hardware_config.h`。当前 TFT SPI 时钟为 60 MHz；如果排线较长或画面出现噪点，可降到 40 MHz。

这个模组使用原生 `TFT_MADCTL_VALUE=0x00`，并在帧缓冲发送前进行软件 180° 旋转。这样可以避开部分 240×240 ST7789 模组内部 240×320 GRAM 的隐藏 80 行导致的画面切割。如果换用方向相反的屏幕，将 `TFT_SOFTWARE_ROTATE_180` 改为 `0`。

SD 卡硬件仍可保持连接，但当前雷达固件不会初始化或访问 SD 卡。

## 编译与烧录

```powershell
.\build.ps1
.\flash.ps1 COM6
.\monitor.ps1 COM6
```

把 `COM6` 替换为 ESP32 实际串口。成功启动后，串口会出现类似输出：

```text
I WIFI_RADAR: Scan 1 started
I WIFI_RADAR: Scan 1: found 12 APs, displaying 12
I WIFI_RADAR:   MY-WIFI              RSSI=-42 channel=6
```

## 可调参数

默认值位于 `sdkconfig.defaults`，也可以通过 menuconfig 的 `Wi-Fi Radar Configuration` 修改：

| 配置 | 默认值 | 说明 |
|---|---:|---|
| `CONFIG_WIFI_RADAR_SCAN_INTERVAL_SECONDS` | 10 | 两次扫描之间的秒数 |
| `CONFIG_WIFI_RADAR_MAX_APS` | 24 | 雷达保留的最强 AP 数量 |
| `CONFIG_WIFI_RADAR_FRAMES_PER_SECOND` | 10 | 动画帧率 |

## 代码结构

```text
main/
  main.c             ST7789 初始化与程序入口
  wifi_radar.c/h     Wi-Fi 扫描、雷达数据模型和界面
  mini_font.c/h      内置 5×7 ASCII 字体
  hardware_config.h  TFT 与 SD 引脚配置
```

非 ASCII SSID 会在屏幕上显示为 `?`，但原始扫描结果仍由 ESP-IDF 正常获取。
