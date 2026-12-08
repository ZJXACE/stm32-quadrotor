# STM32 四轴无人机 · 从零开始

一个边学边做的 STM32 四轴无人机项目：**飞控固件 + 遥控端固件 + 硬件资料 + 学习笔记 + 开发日志**。

主控是 **STM32F103C8T6**，工程用 **STM32CubeMX + HAL 库**生成，跑 **FreeRTOS**，用 **Keil MDK-ARM** 编译，在 **VS Code** 里改代码。

## 文档导航

| 我想看… | 去哪 |
| --- | --- |
| 今天/那天做了啥 | [开发日志](docs/开发日志/) |
| 学到了什么、踩过哪些坑 | [学习记录](docs/学习记录/) |
| 代码是怎么跑起来的、调用链 | [代码梳理](docs/代码梳理/) |
| 截图、芯片资料、别人的经验 | [2_笔记](2_笔记/) |
| 原理图 | [硬件原理图](硬件原理图/) |

## 目前进度

- [x] CubeMX 工程骨架（SWD 调试口、8 MHz 外部晶振、72 MHz 主频）
- [x] USART2 串口发送（115200 8N1）+ `Com_debug` 调试打印模块
- [x] 移植 FreeRTOS V202212.01，**调度器已跑起来**，两个任务正常运行
- [x] 四路 PWM 输出（TIM1/2/3/4 各一路），初始占空比 20%
- [x] IP5305T 电源保持（每 10s 拉低一次按键脉冲，防止整机断电）
- [x] 工程分层：Application / Interface / Common
- [x] 第二个工程 `P02_remote_hal`（遥控端，USART1）
- [x] 四路电机**实测均可转**（2026-11-24 验证；代码里 `Int_Motor_Start` 的调用暂时保持注释，需要时再打开）
- [x] 四路 **LED 状态指示灯**（前两灯=遥控连接，后两灯=飞行状态：慢闪 / 快闪 / 常亮 / 熄灭）
- [ ] USART2 串口**接收**（**暂不需要**，等遥控指令 / 调参要走串口时再做）
- [x] **I2C1 驱动外设**（PB6=SCL / PB7=SDA，400 kHz，CubeMX 生成）
- [x] 读取 IMU（MPU6050）六轴**原始码值**（陀螺 16.4 LSB/(°/s)、加速度 16384 LSB/g），上板验证通过
- [x] MPU6050 **零偏校准**：等静止 → 采 100 次求平均 → 读数据时逐轴减去 offset
- [x] **一阶低通滤波**（`Common/Common_Filter.c`）：陀螺三轴 + `last_gyro` 保存上一轮
- [x] **姿态解算**（`Com_imu.c`：Mahony 互补滤波 + 四元数，pitch/roll/yaw）
- [ ] PID 控制
- [x] **SPI1 接入 + Si24R1 驱动**（`main` 已调用初始化；写读自检 + 重试 + 20ms 超时；默认进接收模式）
- [x] **遥控信号收发（Si24R1 双向联调）**（2026-11-26 打通；2026-12-02 实现 17 字节数据帧：帧头+摇杆 4 通道+关机/定高+校验和）
- [x] **遥控关机**（左上键 → `Shutdown=1` → 通知电源任务 → `Int_IP5305T_Shutdown()`）
- [x] **飞控飞行状态机**（`FLIGHT / Fix_Height / Error / IDLE`，状态变化体现在后两灯）
- [x] **遥控端 6 个按键驱动**：上/下/左/右 + 左上（关机）/右上（短按定高、长按校准），带消抖与长按判定

## 硬件

| 项目 | 说明 |
| --- | --- |
| 主控 | STM32F103C8T6（Cortex-M3，64 KB Flash / 20 KB RAM，LQFP48） |
| 时钟 | 外部 8 MHz 晶振（HSE）× PLL 9 = **72 MHz**，APB1 = 36 MHz（定时器时钟 72 MHz） |
| 调试接口 | SWD：PA13 = SWDIO，PA14 = SWCLK（ST-Link）。**必须选 Serial Wire**，否则 PB4 无法当 PWM 用 |
| 调试串口 | USART2：PA2 = TX，PA3 = RX，115200 8N1；遥控端用 USART1：PA9/PA10 |
| 电机 PWM | RIGHT_0 = PA1(TIM2_CH2)、RIGHT_1 = PA10(TIM1_CH3)、LEFT_0 = PB4(TIM3_CH1)、LEFT_1 = PB9(TIM4_CH4) |
| 电源管理 | IP5305T，`POWER_KEY` = PB2（飞控）/ PB15（遥控），推挽输出、初始高电平 |
| 关键器件 | MPU6050（六轴）、Si24R1（2.4G）、VL53L4CD（激光测高）、AMS1117-3.3 |

## 目录结构

```
四轴无人机项目/
├── 1_代码/
│   ├── P01_flight_hal/              # 飞控（主工程）
│   │   ├── Core/                    # CubeMX 生成：main.c / tim.c / gpio.c / usart.c / FreeRTOSConfig.h
│   │   ├── Drivers/                 # ST 官方 HAL + CMSIS（不手改）
│   │   ├── MDK-ARM/
│   │   │   ├── Application/         # 应用层：建任务、定周期
│   │   │   ├── Interface/           # 硬件接口层：Int_Motor、Int_IP5305T
│   │   │   ├── Common/              # 公共层：Com_debug 调试打印、Com_config 状态枚举
│   │   │   └── P01_flight_hal.uvprojx
│   │   └── P01_flight_hal.ioc       # CubeMX 配置
│   ├── P02_remote_hal/              # 遥控端（结构同上）
│   └── FreeRtos/                    # FreeRTOS V202212.01 源码
│       ├── Source/ include/         # 内核
│       └── Protable/                # 移植层：port.c（Cortex-M3）、heap_4.c
├── 2_笔记/                           # 按日期 + 主题归档的学习笔记
├── 硬件原理图/
├── docs/
│   ├── 开发日志/                     # 每天做了什么、编译结果
│   ├── 学习记录/                     # 学习感悟 + 踩坑记录
│   └── 代码梳理/                     # 工程结构、调用链、已知问题
└── README.md
```

## 开发环境

| 工具 | 版本 |
| --- | --- |
| STM32CubeMX | 6.18.1 |
| STM32Cube 固件包 | FW_F1 V1.8.7 |
| FreeRTOS | V202212.01（手动移植） |
| Keil MDK-ARM | V5.32（ARMCC V5.06 update 5，已勾选 MicroLIB） |
| 编辑器 | VS Code + Keil Assistant 插件 |
| 下载器 | ST-Link（SWD） |

## 编译与烧录

1. Keil 打开 `1_代码/P01_flight_hal/MDK-ARM/P01_flight_hal.uvprojx`（遥控端是 `P02_remote_hal`）
2. `F7` 编译，产物在 `MDK-ARM/P01_flight_hal/P01_flight_hal.hex`
3. `F8` 下载，按复位键运行

命令行编译（不开 Keil 界面也行）：

```powershell
& 'C:\Keil_v5\UV4\UV4.exe' -b 'MDK-ARM\P01_flight_hal.uvprojx' -j0 -o build.log
```

## 关键参数速查

| 参数 | 值 | 说明 |
| --- | --- | --- |
| 主频 | 72 MHz | HSE 8M × PLL9 |
| `configTICK_RATE_HZ` | 1000 | 1 tick = 1ms |
| `configTOTAL_HEAP_SIZE` | 12 KB | FreeRTOS 堆（总 RAM 20KB） |
| PWM 计数时钟 | 18 MHz | 72M ÷ (PSC+1)，PSC = 4-1 |
| PWM 频率 | 18 kHz | 18MHz ÷ (ARR+1)，ARR = 1000-1 |
| 初始占空比 | 20% | Pulse = 200 |

## 提交约定

- 每天一次提交，commit message 用 `类型(范围): 中文说明`
  - `feat` 新功能 / `fix` 修 bug / `docs` 文档 / `chore` 杂项
- 只提交"人写的东西"：源码、`.ioc`、`.uvprojx`、文档、原理图、笔记
- 不提交编译产物（`.o` `.axf` `.hex`）和本机配置（见 [`.gitignore`](.gitignore)）
- 文件编码统一 UTF-8（见 [`.editorconfig`](.editorconfig)），避免中文注释乱码

## 更新日志

| 日期 | 内容 |
| --- | --- |
| 2026-11-21 | 用 CubeMX 建工程，配置时钟 72 MHz，打通 USART2 发送 → [日志](docs/开发日志/2026-11-21.md) |
| 2026-11-22 | 移植 FreeRTOS、写 `Com_debug` 调试模块、归档学习笔记 → [日志](docs/开发日志/2026-11-22.md) |
| 2026-11-24 | 电源保持任务、四路 PWM、电机驱动封装、FreeRTOS 调度器跑起来；新建遥控端工程 → [日志](docs/开发日志/2026-11-24.md) · [学习记录](docs/学习记录/2026-11-24.md) |
| 2026-11-25 | 四路 LED 状态指示灯：结构体封装 + 状态枚举 + 100ms 节拍状态机 → [日志](docs/开发日志/2026-11-25.md) · [学习记录](docs/学习记录/2026-11-25.md) |
| 2026-11-25（晚） | 关 Browse Information 提速（26s→10s）；读 Si24R1 手册产出 3 份文档（19+13+7 页 PDF）；SPI1 + Si24R1 驱动接入，编译 0 Error → [代码梳理](docs/代码梳理/) |
| 2026-11-25（收尾） | Si24R1 初始化改为「写读自检 + 重试」，`main` 接入并默认进接收；修下载故障（ST-Link 10MHz→1.8MHz）；`TxPacket` 加 20ms 超时；归档 52 张驱动截图 → [日志](docs/开发日志/2026-11-25.md) |
| 2026-11-26 | Si24R1 双向链路打通（`ret=0` 即对端回了 ACK）；收发任务对齐教程版；修下载故障、串口乱码 → [日志](docs/开发日志/2026-11-26.md) |
| 2026-11-27 | 遥控端按键驱动（6 键 + 长按判定）；踩坑：少一个 `}` 让 3 个按键分支不可达 → [日志](docs/开发日志/2026-11-27.md) · [学习记录](docs/学习记录/2026-11-27.md) |
| 2026-12-02 | 遥控数据帧（17 字节：帧头+4 通道+关机/定高+校验和）打通；踩坑：`RX_DR` 事件标志误当队列状态，FIFO 满即死锁，上电顺序决定成败 → [日志](docs/开发日志/2026-12-02.md) · [学习记录](docs/学习记录/2026-12-02.md) |
| 2026-12-03 | 连接状态联动 LED（开遥控亮/关遥控灭）；遥控关机打通；状态机落地；踩坑：`memset` 越界 5 字节让"灯"时好时坏 → [日志](docs/开发日志/2026-12-03.md) |
| 2026-12-04 | 开 I2C1（PB6/PB7）+ 写 MPU6050 驱动与初始化序列；踩坑：`extern` 带初值导致 `L6200E`、读函数值传递永远读不到 → [日志](docs/开发日志/2026-12-04.md) · [学习记录](docs/学习记录/2026-12-04.md) |
| 2026-12-06 | 加速度/陀螺零偏校准，接入一阶低通滤波 → [日志](docs/开发日志/2026-12-06.md) |
| 2026-12-07 | 啃卡尔曼滤波与姿态解算原理（只读不写，先对齐单位与 dt） → [日志](docs/开发日志/2026-12-07.md) · [学习记录](docs/学习记录/2026-12-07.md) |
| 2026-12-08 | `Com_imu.c` 落地：Mahony 互补滤波 + 四元数姿态解算，接进 6ms 飞控任务 → [日志](docs/开发日志/2026-12-08.md) · [学习记录](docs/学习记录/2026-12-08.md) |
| 2026-12-05 | MPU6050 六轴原始数据跑通：`Get_Acc` / `Get_Data` / `App_flight` 接入 6ms 任务；踩坑：`uint8_t` 拼接漏符号扩展，-2.4 °/s 被显示成 3997 °/s → [日志](docs/开发日志/2026-12-05.md) · [学习记录](docs/学习记录/2026-12-05.md) |
| 2026-12-06 | 加速度 + 陀螺零偏校准（静止判断 + 100 次平均）；接入一阶低通 `Common_Filter`；踩坑：累加变量同时是 `Get_Acc` 减的 offset，校准只生效 1%；`int16` 求和溢出 → [日志](docs/开发日志/2026-12-06.md) · [学习记录](docs/学习记录/2026-12-06.md) |
