# ESP32 ST7789 Wi-Fi Radar

这是一个基于 ESP-IDF 6.0.1 的 240×240 Wi-Fi 雷达。经典 ESP32-D0WDQ6 只扫描 2.4 GHz Wi-Fi，无需连接路由器。设备会在“WI-FI RADAR”和“CHANNEL LOAD”两个页面间自动轮播。

## 功能

- 异步主动扫描；扫描期间雷达动画和页面刷新不会停止
- 雷达页显示 AP 总数、最强网络、RSSI、信道和加密状态
- 信道页显示 1～13 信道的负载柱状图、同信道 AP 数量和推荐信道
- 推荐信道只在常用不重叠信道 1、6、11 中选择负载最低者
- 内置 5×7 字体；非 ASCII SSID 显示为 `?`
- 仅使用一个 240×240 RGB565 全屏帧缓冲，避免动画闪烁
- 串口输出每次扫描的 AP 摘要、13 个信道的 AP 数量、评分和推荐信道

## 雷达页说明

- 距离中心越近：RSSI 越强
- 绿色：`RSSI >= -55 dBm`
- 黄色：`-70 dBm <= RSSI < -55 dBm`
- 红色：`RSSI < -70 dBm`
- 实心点：加密网络；空心点：开放网络
- 白色外圈：本次扫描中信号最强的网络

普通 ESP32 只有单天线，不能判断 AP 的真实方向。圆周角度由 BSSID 稳定映射，仅用于把 AP 分散显示；本项目不是无线电测向仪。

## 信道拥挤度算法

每个目标信道会累计扫描结果中所有相距不超过 3 个信道的 AP：

| 与目标信道的距离 | 重叠权重 |
|---:|---:|
| 0 | 1.00 |
| 1 | 0.75 |
| 2 | 0.50 |
| 3 | 0.25 |
| 4 或更远 | 0 |

每个 AP 的 RSSI 先线性转换为 0～100 的信号权重：`-100 dBm` 及更弱为 0，`-40 dBm` 及更强为 100，中间线性插值。每个 AP 的贡献为“信号权重 × 信道重叠权重”。所有贡献相加得到原始负载，再按 250 个原始负载单位映射到 100 分并封顶：

```text
score = min(100, round(sum(rssi_weight × overlap_weight) × 100 / 250))
```

计算全程使用有界整数。按最大 64 个 AP 计算时，原始和最大为 6400，使用 32 位无符号整数不会溢出。默认颜色阈值为：0～34 绿色（空闲）、35～64 黄色（一般）、65～100 红色（拥挤）。柱顶数字是该信道上检测到的 AP 数量；柱高则包含相邻信道重叠与 RSSI 影响。

该分数只是根据一次 Wi-Fi 扫描所见的 AP、RSSI 和 2.4 GHz 信道重叠关系做出的拥挤度估算，不是真正的频谱占用率或 airtime utilization。它无法检测蓝牙、微波炉等非 Wi-Fi 干扰，也无法得知 AP/客户端的实际流量与信道占用时间。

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

引脚和 SPI 频率位于 `main/hardware_config.h`。当前 TFT SPI 时钟为 60 MHz；排线较长或画面出现噪点时可降到 40 MHz。

屏幕保持原生 `TFT_MADCTL_VALUE=0x00`，发送帧缓冲前进行软件 180° 旋转。这样可避免部分 240×240 ST7789 模组内部 240×320 GRAM 的隐藏 80 行导致画面切割。不要用 MADCTL 硬件旋转替代此修复。SD 卡硬件可以继续连接，但当前固件不会初始化或访问 SD 卡。

## 编译、烧录与监视

```powershell
.\build.ps1
.\flash.ps1 COM6
.\monitor.ps1 COM6
```

成功扫描后，串口会出现类似输出：

```text
I WIFI_RADAR: Scan 1: found 12 APs, displaying 12
I WIFI_RADAR: Channel  1: APs= 2 score= 38
I WIFI_RADAR: Channel  6: APs= 4 score= 72
I WIFI_RADAR: Recommended channel: 11 (score=19, preferred set 1/6/11)
```

## 可调参数

默认值位于 `sdkconfig.defaults`，也可以在 menuconfig 的 `Wi-Fi Radar Configuration` 中修改。

| 配置 | 默认值 | 说明 |
|---|---:|---|
| `CONFIG_WIFI_RADAR_SCAN_INTERVAL_SECONDS` | 10 | 一次扫描完成到下次扫描开始的间隔 |
| `CONFIG_WIFI_RADAR_MAX_APS` | 24 | 保留、显示并用于负载分析的最强 AP 数量 |
| `CONFIG_WIFI_RADAR_FRAMES_PER_SECOND` | 10 | 动画和页面刷新帧率 |
| `CONFIG_WIFI_RADAR_PAGE_INTERVAL_SECONDS` | 8 | 两个页面自动切换周期 |
| `CONFIG_WIFI_RADAR_MODERATE_THRESHOLD` | 35 | 绿色切换为黄色的评分阈值 |
| `CONFIG_WIFI_RADAR_BUSY_THRESHOLD` | 65 | 黄色切换为红色的评分阈值 |

如果扫描到的 AP 超过 `CONFIG_WIFI_RADAR_MAX_APS`，屏幕 AP 总数仍显示扫描总数，但负载分析只使用按 RSSI 保留的最强 AP，以控制无 PSRAM 设备的内存占用。

## 代码结构

```text
main/
  main.c             ST7789 初始化与程序入口
  wifi_radar.c/h     异步扫描、雷达与信道负载页面
  mini_font.c/h      内置 5×7 ASCII 字体
  hardware_config.h  TFT 与 SD 引脚配置
```
