# 基于 STM32F103 + FreeRTOS 的多任务桌面天气时钟

基于 **STM32F103RB（HAL 库 + FreeRTOS CMSIS-RTOS v2）** 构建的多任务嵌入式桌面天气时钟，驱动 **1.3" 240×240 ST7789 TFT 彩屏** 与 **DHT11 温湿度传感器**，并通过 **USART1 + 循环 DMA** 对接 ESP32 联网协处理器同步网络时间与实时天气，支持 4 键长短按/连发交互、BKP 备份域掉电闹钟记忆、软件时钟兜底与 60 秒自动熄屏低功耗模式。

---

## 一、FreeRTOS 多任务架构

```mermaid
flowchart LR
    KEY["KeyTask (High, 512B)<br/>4键 40ms 消抖 / 长按 / 连发"] -->|Event_t| Q["q_display<br/>消息队列 (depth=16)"]
    ALARM["AlarmTask (Low, 512B)<br/>1s 软件/硬件时钟推进 + 闹钟比对"] -->|EV_ALARM_TRIGGER| Q
    COMM["CommTask (Normal, 1KB)<br/>USART1 循环DMA 512B<br/>GETTIME / GETWEATHER"] -->|mutex_data +<br/>sem_time / sem_weather| DISP["DisplayTask (Low, 3KB)<br/>唯一操作 ST7789 屏幕<br/>4页面状态机 + 60s自动熄屏"]
    SENSOR["SensorTask (Normal, 1KB)<br/>每 2s 采集 DHT11"] -->|mutex_data| DISP
    Q --> DISP
```

### 同步原语与任务设计
| 组件 / 任务 | 类型 / 优先级 | 核心职责 |
|---|---|---|
| `KeyTask` | High（512 B） | 每 20ms 扫描 4 键，支持 40ms 消抖、`MODE` ≥1s 长按及 `UP/DOWN` 按住连发，向 `q_display` 投递事件 |
| `CommTask` | Normal（1 KB） | 通过 USART1 + DMA1_Channel5 循环接收解析 `TIME:` / `WEATHER:` 文本协议，每 10min 校时、30min 同步天气 |
| `SensorTask` | Normal（1 KB） | 每 2s 通过 TIM2 微秒定时 + FreeRTOS 临界区读取 DHT11 室内温湿度 |
| `DisplayTask` | Low（3 KB） | **唯一允许操作 ST7789 屏幕的任务**，维护 `PAGE_TIME / PAGE_WEATHER / PAGE_SET_ALARM / PAGE_ALARM_RING` 状态机与局部刷新 |
| `AlarmTask` | Low（512 B） | 每秒推进/校准 RTC 与软件兜底时钟，同一分钟内仅触发一次闹钟事件 |
| `mutex_data` | Mutex | 保护共享结构体 `g_time`、`g_weather`、`g_temp_in`、`g_humi_in` 与闹钟配置 |
| `sem_time` / `sem_weather` | Binary Semaphore | 通知显示任务局部重画日期与天气卡片 |
| `q_display` | Message Queue (16) | 解耦按键/闹钟生产者与 UI 渲染消费者 |

---

## 二、核心亮点

1. **严格单任务独占屏幕 + 局部无闪烁刷新**：采用 240×240 卡片式 UI（时间卡 / 室内卡 / 室外卡），时间行仅重绘数字区域并实现冒号每秒闪烁，室内温湿度数据变化时才局部刷新。
2. **硬件 RTC + 软件时钟双保险（`rtc_if.c`）**：针对无外置 32.768kHz 晶振板卡启用 LSI 驱动 RTC，同时内置完整年月日闰年进位软件时钟兜底，并利用 `BKP->DR1~DR3` 保存闹钟设置与魔数校验。
3. **无操作自动熄屏节能**：60 秒无按键自动关闭背光（BLK）并停止界面刷新，显示任务挂起在 `q_display` 上，任意键唤醒（仅亮屏不误触切页），闹钟到点强制亮屏红白闪烁提醒。
4. **USART1 循环 DMA 零拷贝收包（`task_communication.c`）**：512B 环形缓冲带安全取模防绕回死循环，明文行协议易于对接 ESP32/ESP8266 联网协处理器。

---

## 三、硬件引脚映射（STM32F103RB）

| 外设模块 | 引脚分配 | 说明 |
|---|---|---|
| ST7789 1.3" TFT | `PA5(SCK)`、`PA7(MOSI)`、`PA2(DC)`、`PA3(RST)`、`PA4(BLK)` | 240×240，SPI1 驱动 |
| ESP32 串口通信 | `USART1`：`PA9(TX)`、`PA10(RX)` | 115200bps，DMA1_Channel5 循环接收 |
| DHT11 温湿度 | `PA1` | 单总线 + TIM2 微秒定时 |
| 4 路交互按键 | `PB0(MODE)`、`PB1(UP)`、`PB10(DOWN)`、`PB11(OK)` | 内部上拉，按下为低电平 |
| 状态 LED | `PC13` | 系统供电指示 |

---

## 四、目录结构

```text
.
├── Core/
│   ├── Inc/                    # FreeRTOSConfig.h、外设头与 HAL 配置
│   └── Src/
│       ├── freertos.c          # 5 任务、互斥锁、信号量、消息队列初始化
│       ├── global.h            # 引脚、页面/事件枚举、共享数据结构定义
│       ├── task_display.c/.h   # ST7789 卡片式 UI、4 页面状态机与自动熄屏
│       ├── task_communication.c/.h # USART1 循环 DMA 与时间/天气协议解析
│       ├── task_sensor.c/.h    # DHT11 周期采样任务
│       ├── task_key.c/.h       # 4 键消抖/长按/自动连发扫描任务
│       ├── task_alarm.c/.h     # 时钟推进与闹钟检测任务
│       ├── rtc_if.c/.h         # LSI RTC + BKP 闹钟存储 + 软件时钟兜底
│       ├── st7789.c/.h & ui.c/.h & font.c/.h # TFT 驱动、卡片绘制与字库
│       └── dht11.c/.h          # FreeRTOS 适配的 TIM2 微秒级 DHT11 驱动
├── Drivers/                    # STM32F1xx HAL 与 CMSIS 驱动
├── Middlewares/                # FreeRTOS 内核与 CMSIS-RTOS v2 封装
└── MDK-ARM/                    # Keil MDK-ARM 工程文件
```

---

## 五、编译说明
使用 **Keil MDK-ARM 5** 打开 `MDK-ARM/dh11.uvprojx` 编译烧录即可；串口协议对接任意联网模组（如 ESP32/ESP8266）按 `GETTIME\n` → `TIME:YYYY-MM-DD HH:MM:SS\n` 和 `GETWEATHER\n` → `WEATHER:描述,低温,高温,湿度\n` 应答即可自动同步时间与天气。
