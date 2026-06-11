# 雨量感应雨刷系统 | Rain-Sensing Wiper System

基于 STM32F103C8T6 的嵌入式物联网雨刷控制系统，支持雨量自动调速和 OneNET 云平台远程控制。

## 功能特性

- 🌧️ **雨量采集**：ADC 模拟雨量传感器，10 次平均滤波
- 📟 **OLED 显示**：0.96 寸 SSD1306 实时显示雨量值和工作模式
- 🏎️ **自动调速**：根据雨量大小自动切换步进电机转速（停/低/中/高 4 档）
- 🌐 **WiFi 联网**：ESP8266 通过 MQTT AT 指令连接 OneNET 云平台
- 📤 **数据上报**：每 5 秒上传雨量、电机状态、模式开关至云端
- 📥 **远程控制**：支持小程序/Web 远程切换自动/手动模式及调速
- 🔄 **模式切换**：自动模式（雨量传感器）⇄ 手动模式（远程指令）

## 硬件架构

| 外设 | 引脚 | 说明 |
|------|------|------|
| 雨量传感器 | PA0 (ADC1_CH0) | 模拟电压采集，4095-ADC 越大雨越大 |
| 步进电机 28BYJ-48 | PA1-A, PA2-B, PA3-C, PA4-D | TIM2 中断驱动，8 节拍模式 |
| OLED 0.96" SSD1306 | PB12-SDA, PB13-SCL | 软件模拟 I2C |
| ESP8266 WiFi | PB10-USART3_TX, PB11-USART3_RX | 115200 波特率，MQTT AT 指令 |
| 板载 LED | PC13 | 心跳指示（每 100ms 翻转） |
| 调试串口 | PA9-USART1_TX, PA10-USART1_RX | 可选启用（DBG_ENABLE=1） |

## 软件架构

```
USER/main.c            — 主循环、雨量采集、电机控制、模式切换
NET/onenet_mqtt/       — OneNET 数据上报、JSON 构建、下行解析、ACK 回复
NET/esp8266/           — ESP8266 WiFi/MQTT AT 指令封装
NET/EmbATlink/         — 通用 AT 命令框架（缓冲、超时、被动监控）
SYSTEM/                — USART、延时、ADC 板级驱动
HARDWARE/              — LED、OLED、雨量传感器、步进电机驱动
CORE/                  — CMSIS + 启动文件
```

## OneNET 数据点

| 数据点 | 类型 | 说明 |
|--------|------|------|
| `rain` | int32 | 雨量值 (0-4095) |
| `Motor_Status` | int32 | 电机状态: 0=停止 1=低速 2=中速 3=高速 |
| `SwitchSignal` | bool | 模式开关: true=自动 false=手动 |
| `CtrlSignal` | int32 | 远程转速指令: 0=停止 1=低速 2=中速 3=高速 |

## 电机调速逻辑

| 雨量范围 | 电机档位 | 步进延时 |
|----------|---------|---------|
| < 100 | 停止 | — |
| 100 ~ 999 | 低速 | 4000 μs/步 |
| 1000 ~ 1999 | 中速 | 2500 μs/步 |
| ≥ 2000 | 高速 | 1300 μs/步 |

## 开发环境

- **IDE**：Keil MDK uVision 5
- **编译器**：ARMCC v5.06
- **库**：STM32 Standard Peripheral Library (SPL) v3.5.0
- **MCU**：STM32F103C8T6 (Cortex-M3, 64KB Flash, 20KB RAM)
- **系统时钟**：HSE 8MHz → PLL → 72MHz

## 快速开始

### 1. 配置凭据

修改 `NET/onenet_mqtt/app_onenet_mqtt.c`：
```c
wifi_info_t wifi_info = {
    .ssid     = "YourWiFiName",
    .password = "YourWiFiPassword",
};

mqtt_info_t mqtt_info = {
    .host       = "mqtts.heclouds.com",
    .port       = 1883,
    .client_id  = "your-device-name",
    .username   = "your-product-id",
    .password   = "your-oneNET-token",  // 用 OneNET Token 工具生成
};
```

### 2. 编译

在 Keil uVision 5 中打开 `USER/STM32_CGMCU.uvprojx`，按 F7 编译。

### 3. 烧录

通过 ST-Link / J-Link 烧录 `USER/Objects/STM32_CGMCU.hex`。

### 4. 调试

- `#define NET_ENABLE 0` → 纯本地模式（无网络）
- `#define DBG_ENABLE 1` → 开启 USART1 调试串口输出
- 调试进度还可观察 OLED 屏幕上的 `S1/S2/S3` 状态码

## 目录结构

```
├── CORE/                    # CMSIS + 启动文件
├── STM32F10x_FWLib/         # ST 标准外设库 v3.5.0
├── SYSTEM/                  # 板级驱动
│   ├── delay/               # SysTick 延时
│   ├── usart/               # USART1/3 驱动
│   └── adc/                 # ADC1 封装
├── HARDWARE/                # 外设驱动
│   ├── LED/                 # 板载 LED
│   ├── OLED/                # OLED 显示屏
│   ├── RAIN/                # 雨量传感器
│   └── STEPMOTOR/           # 步进电机
├── NET/                     # 网络协议栈
│   ├── EmbATlink/           # 通用 AT 框架
│   ├── esp8266/             # ESP8266 MQTT AT 驱动
│   └── onenet_mqtt/         # OneNET 业务层
├── USER/                    # 应用层
│   ├── main.c               # 主程序
│   └── STM32_CGMCU.uvprojx  # Keil 工程文件
└── CLAUDE.md                # AI 辅助开发指南
```

## License

MIT
