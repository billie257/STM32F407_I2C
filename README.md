# STM32F4_AHT30_LCD_FreeRTOS

基于 STM32 标准外设库（Standard Peripheral Library）的 **I2C / SPI 综合练习项目**：通过硬件 I2C 读取 AHT30 温湿度传感器，使用 SPI + DMA 驱动 ST7789 LCD，并在 **FreeRTOS + LVGL** 环境下实时显示温度与湿度。

## 实现效果

<img src="assets/aht30_lcd_freertos.jpg" alt="aht30_lcd_freertos" style="zoom:25%;" />



## 核心功能

- **AHT30 温湿度读取**：硬件 I2C2（100 kHz）读取 AHT30 的温度与湿度，并在 LCD 上实时显示；
- **状态校验与错误码**：初始化、触发测量、忙等待、数据读取等环节均有状态校验与错误码返回，配合串口 debug 输出；
- **多实例支持**：驱动通过传入 `AHT30_t *` 句柄工作，同一系统可挂载多个 AHT30，只需传入不同的结构体实例；
- **硬件层条件编译**：I2C 硬件操作以 `STM32F40_41xxx` 宏进行条件编译隔离，方便更换 MCU；
- **ST7789 显示驱动**：SPI1 + DMA2 驱动 240×320 RGB565 LCD，同时提供底层绘图接口（字符串/图片/填充）与 LVGL 显示驱动回调；
- **LVGL 图形界面**：使用 LVGL v9.1.0 绘制"天气时钟"界面，包括标题、室内环境、温度/湿度大字显示与星期；
- **自研 Maple 中文字库**：多字号（16/20/24/32/54/64/76 px）点阵字库，支持 GB2312 中文与 ASCII，并提供脚本一键生成 LVGL 字体封装；
- **FreeRTOS 多任务**：传感器采集与 GUI 渲染分为两个独立任务，配置了断言、栈溢出、内存分配失败钩子；
- **串口调试**：USART1 115200，`printf` 重定向，屏蔽 semihosting；
- **预留驱动**：BL24C512 EEPROM、按键（EXTI）、LED 驱动已提供，可复用扩展。

## 运行环境与依赖

* **开发环境**：Keil MDK uVision5（工程位于 `mdk/`，设备型号 `STM32F407VETx`）
* **依赖库**：STM32 标准外设库（Standard Peripheral Library）、LVGL v9.1.0、FreeRTOS（heap_4 动态内存）
* **硬件**：DevEBox STM32F407 基础板、AHT30 温湿度传感器、ST7789 RGB LCD TFT 2.4 英寸（240×320）、USB 转串口 CH340
* **调试器**：J-Link SW

## 硬件接线

| 模块 | 接口 | MCU 引脚 |
| --- | --- | --- |
| AHT30 | I2C2 SCL | PB10 |
| AHT30 | I2C2 SDA | PB11 |
| ST7789 | SPI1 SCK | PA5 |
| ST7789 | SPI1 MOSI | PA7 |
| ST7789 | RESET | PC0 |
| ST7789 | DC | PC1 |
| ST7789 | CS | PC2 |
| USART1 | TX / RX | PA9 / PA10 |
| BL24C512（预留） | I2C1 SCL / SDA | PB6 / PB7 |

> AHT30 的 I2C 7 位地址为 `0x38`（代码中以 `0x70/0x71` 作为 8 位读写地址使用），通信速率 100 kHz。

## 软件架构

系统启动后依次初始化延时（TIM3）、USART1、ST7789，然后创建两个 FreeRTOS 任务并启动调度器：

```
main()
 ├─ Delay_Init()            // TIM3 微秒/毫秒延时
 ├─ uart_init()             // USART1 115200，printf 重定向
 ├─ st7789_init()           // SPI1 + DMA2 + GPIO 初始化
 ├─ xTaskCreate(Task_AHT30) // 优先级 6，栈 128 字：I2C 采集温湿度
 ├─ xTaskCreate(Task_GUI)   // 优先级 5，栈 1024 字：LVGL 初始化与界面刷新
 └─ vTaskStartScheduler()
```

- **Task_AHT30**：初始化 AHT30 后每秒触发一次测量，读取并解析温度/湿度，写入 `aht30.temperature / aht30.humidity`，同时通过串口打印；连续失败 10 次后停止该任务。
- **Task_GUI**：初始化 LVGL（tick 使用 FreeRTOS 系统节拍）与显示移植层（`lv_port_disp_init`），创建"天气时钟"界面，每 100 ms 刷新温度、湿度文本并调用 `lv_timer_handler()`。

## 目录结构

```
.
├─ app/                # 应用层
│  ├─ main.c           # 主函数与 FreeRTOS 任务
│  ├─ gui.c            # GUI 预留/占位文件（实际界面在 main.c 的 Task_GUI）
│  ├─ lv_port_disp.c   # LVGL 显示移植（lv_st7789_create + 双缓冲）
│  ├─ font/            # Maple 中文字库（点阵 C 数组 + LVGL 封装与生成脚本）
│  └─ image/           # 天气图标/图片（C 数组）
├─ driver/             # 设备驱动层
│  ├─ aht30/           # AHT30 温湿度传感器（硬件 I2C，多实例）
│  ├─ st7789/          # ST7789 LCD（SPI + DMA，绘图 API 与 LVGL 回调）
│  ├─ console/         # USART1 串口驱动与 printf 重定向
│  ├─ timer/           # TIM3 延时
│  ├─ cpu_delay/       # SysTick 延时（供 EEPROM 等驱动使用）
│  ├─ bl24c512/        # BL24C512 EEPROM 驱动（I2C1，预留）
│  ├─ key/             # 按键驱动（EXTI 中断，预留）
│  └─ led/             # LED 驱动（预留）
├─ firmware/           # CMSIS 与 STM32F4 标准外设库
├─ third_lib/          # 第三方库
│  ├─ freertos/        # FreeRTOS 内核与 heap_4、Cortex-M4 移植
│  ├─ lvgl/            # LVGL v9.1.0（lv_conf.h 已配置）
│  └─ fonts/           # 字库工具
├─ mdk/                # Keil MDK 工程（stm32f407.uvprojx）
└─ assets/             # 效果图
```

## 编译与烧录

1. 使用 Keil MDK uVision5 打开 `mdk/stm32f407.uvprojx`；
2. 确认目标设备为 `STM32F407VETx`，宏定义包含 `STM32F40_41xxx,USE_STDPERIPH_DRIVER,HSE_VALUE=8000000,LV_CONF_INCLUDE_SIMPLE`；
3. 编译（Build）后通过 J-Link SW 下载到开发板；
4. 使用 CH340 连接 USART1（PA9/PA10），串口参数 **115200-8-N-1**，可在终端看到 AHT30 的采集日志。

## 串口输出示例

```
Task_AHT30
temperature: 25.31, humidity:62.12
temperature: 25.32, humidity:62.18
...
[ERROR] aht30 start measurement failed
[ERROR] aht30 failed 10 times! Program stop!
```

## 关键设计说明

### AHT30 驱动

- 初始化接口将 GPIO 端口、I2C 外设、引脚号、AF 与时钟速度作为参数传入，`AHT30_t` 结构体保存硬件配置与测量结果，天然支持多实例；
- 初始化流程：上电等待 → 读取状态寄存器 `0x71` 检查就绪位 → 必要时发送初始化命令 `0xBE 0x08 0x00` 校准；
- 测量流程：发送触发命令 `0xAC 0x33 0x00` → 轮询忙状态 → 读取 6 字节并解析为温度（分辨率 0.01 ℃）与湿度（分辨率 0.01 %RH）；
- 所有 I2C 事件等待均带超时，超时即返回失败，避免死等。

### LVGL 移植

- 显示驱动基于 LVGL 自带的 `lv_st7789_create()`，命令/数据发送回调映射到 `st7789_write_cmd()` / `st7789_write_color()`；
- 像素数据经 SPI1 + DMA2（内存到外设，16 位半字）发送，超过 65535 半字自动分块传输；
- 双缓冲 + 局部渲染（20 行 × 240 列），`LV_COLOR_DEPTH=16`（RGB565），LVGL 内存池 64 KB，`LV_USE_OS=LV_OS_FREERTOS`；
- tick 回调直接使用 `xTaskGetTickCount`（系统节拍 1 kHz），延时回调复用 `Delay_Ms`。

### 字库与图片

- `app/font/` 下提供多字号 Maple 点阵字库，中文字符以 GB2312 编码存储；
- `convert_chinese_font.py`：将字库原始数据（`chinese.txt`）转换为 C 结构体数组；
- `gen_lvgl_maple_font.py`：读取 `font*_maple*.c`，自动生成 `lvgl_maple_font.c/h`，将点阵字库封装为 LVGL `lv_font_t`；
- `app/image/` 中的天气图标（晴、阴、雨、雪、雷阵雨、月亮、温度计、WiFi 等）均为 C 数组图片，可被 ST7789 与 LVGL 复用。
