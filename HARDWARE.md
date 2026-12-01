# HARDWARE.md — 多模式综合实验台硬件事实

本文件与 `cubemx/multi_mode_test_bench.ioc` 对齐。引脚/外设配置冲突时，以 `.ioc` 和本表为准；固件实际初始化以 `platform/stm32f103/` 与 `src/port/stm32f1/` 为准。

## 1. 板卡与电源

| 项 | 事实 | 来源 |
| --- | --- | --- |
| 板卡 | KEYSKING STM32F103C8T6 学习板 | 板端平台注释、继承底座 |
| MCU | STM32F103C8T6，LQFP48 | `.ioc` |
| 存储 | 64 KB Flash / 20 KB SRAM | 数据手册口径 |
| 调试 | SWD：PA13=SWDIO，PA14=SWCLK | `.ioc` |
| 启动 | BOOT1=PB2（输入） | `.ioc` |
| 调试串口 | USART2，PA2/PA3，板载 CH343P | 板端平台注释 |
| 蓝牙串口 | USART3，PB10/PB11，蓝牙排针 | 板端平台注释 |
| 供电/电平 | 3.3 V 逻辑；外部模块电平未逐项实测 | 继承底座，未在本树复验 |

## 2. 时钟

| 时钟 | 配置 | 结果 |
| --- | --- | --- |
| HSE | 8 MHz 外部晶振，PD0/PD1 | PLL ×9 |
| SYSCLK | PLL | 72 MHz |
| AHB | /1 | 72 MHz |
| APB1 | /2 | 36 MHz |
| APB2 | /1 | 72 MHz |
| ADC | APB2 /6 | 12 MHz |
| LSE | 32.768 kHz，PC14/PC15 | `.ioc` 已声明；手写平台层已使能（2026-12-01），CubeMX 6.19 不生成 |

## 3. 引脚表（.ioc 对照 + 运行时覆盖）

手写平台层在启动时按固件实际用途重新配置下列引脚；`.ioc` 仍是时钟/引脚的声明来源，但 PA6/PA7/PB0（TIM3 复用）与 PA10（TIM1 输入捕获）尚未在 `.ioc` 中同步，重新生成前以本表与 `src/port/stm32f1/` 为准。

| 引脚 | 信号 | 模式 | 逻辑名 / 用途 |
| --- | --- | --- | --- |
| PA0-WKUP | TIM2_CH1 | PWM Generation1 CH1 | MOTOR_PWM1（DRV8833） |
| PA1 | TIM2_CH2 | PWM Generation2 CH2 | MOTOR_PWM2（DRV8833） |
| PA2 | USART2_TX | Asynchronous | DBG_UART_TX |
| PA3 | USART2_RX | Asynchronous | DBG_UART_RX，上拉 |
| PA4 | ADCx_IN4 | 模拟 | NTC_ADC |
| PA5 | ADCx_IN5 | 模拟 | POT_ADC |
| PA6 | TIM3_CH1 | 复用推挽输出 | RGB_BLUE（PWM） |
| PA7 | TIM3_CH2 | 复用推挽输出 | RGB_GREEN（PWM） |
| PA8 | GPXTI8 | EXTI 双边沿 | ENC_A，上拉 |
| PA9 | GPXTI9 | EXTI 双边沿 | ENC_B，上拉 |
| PA10 | TIM1_CH3 | 输入捕获 | SONAR_ECHO |
| PA11 | GPIO_Output | 推挽输出 | SONAR_TRIG |
| PA12 | GPIO_Output | 推挽输出 | HEARTBEAT（仅 IDLE 1 Hz 翻转，其他模式拉低） |
| PA13 | SYS_JTMS-SWDIO | Serial Wire | SWDIO |
| PA14 | SYS_JTCK-SWCLK | Serial Wire | SWCLK |
| PA15 | GPIO_Input | 浮空输入 | USER_IO_PA15 |
| PB0 | TIM3_CH3 | 复用推挽输出 | RGB_RED（PWM） |
| PB1 | GPIO_Input | 浮空输入 | USER_IO_PB1 |
| PB2 | GPIO_Input | 浮空输入 | BOOT1 |
| PB3 | GPIO_Input | 浮空输入 | USER_IO_PB3 |
| PB4 | GPIO_Output | 开漏输出 | WS2812_DATA |
| PB5 | GPIO_Output | 推挽输出 | RELAY_CTRL，高电平吸合 |
| PB6 | I2C1_SCL | 复用开漏，上拉 | I2C1_SCL |
| PB7 | I2C1_SDA | 复用开漏，上拉 | I2C1_SDA |
| PB8 | TIM4_CH3 | PWM Generation3 CH3 | SERVO_PWM |
| PB9 | GPIO_Output | 推挽输出 | BUZZER |
| PB10 | USART3_TX | Asynchronous | BT_UART_TX |
| PB11 | USART3_RX | Asynchronous | BT_UART_RX，上拉 |
| PB12 | GPIO_Input | 上拉输入 | KEY1（外部 10 kΩ 上拉） |
| PB13 | GPIO_Input | 上拉输入 | KEY2（无外部上拉，必须内部上拉） |
| PB14 | GPIO_Input | 上拉输入 | TRACK（单路循迹） |
| PB15 | GPIO_Input | 上拉输入 | ENC_BTN（编码器按键，1=松开） |
| PC13-TAMPER-RTC | GPIO_Input | 浮空输入 | USER_IO_PC13 |
| PC14-OSC32_IN | RCC_OSC32_IN | LSE | 32.768 kHz 晶振 |
| PC15-OSC32_OUT | RCC_OSC32_OUT | LSE | 32.768 kHz 晶振 |
| PD0-OSC_IN | RCC_OSC_IN | HSE | 8 MHz 晶振 |
| PD1-OSC_OUT | RCC_OSC_OUT | HSE | 8 MHz 晶振 |

虚拟引脚：`VP_SYS_VS_Systick`、`VP_TIM2_VS_ClockSourceINT`、`VP_TIM3_VS_ClockSourceINT`、`VP_TIM4_VS_ClockSourceINT`。

## 4. 外设映射

| 外设 | 配置 | 用途 |
| --- | --- | --- |
| TIM1 | CH3 → PA10 输入捕获，1 MHz（PSC=71，ARR=65535） | 超声 ECHO 脉宽；claim 角色 `COUNTER` |
| TIM2 | CH1/CH2 → PA0/PA1，`.ioc` 参考 20 kHz（PSC=71，ARR=49） | 电机 PWM；实际运行时基由模型 `pm_timer` claim 表仲裁，以代码为准 |
| TIM3 | CH1/CH2/CH3 → PA6/PA7/PB0，1 kHz（PSC=71，ARR=999） | RGB 三路 PWM；每通道独立 claim，共享时基 |
| TIM4 | CH3 → PB8，`.ioc` 参考 50 Hz（PSC=71，ARR=19999，脉宽 1500） | 舵机 PWM；实际运行时基由模型 claim 表仲裁 |
| USART2 | 115200 8N1 | 主调试口，命令 + `hb` 心跳 |
| USART3 | 9600 8N1 | 蓝牙命令口，与 USART2 共用解析器 |
| I2C1 | 100 kHz，PB6/PB7 | AHT20（0x70）与 CH1116 OLED（0x7A）；地址为继承证据，未在本树复验 |
| ADC1 | 12 bit，扫描 2 通道，55.5 cycles，DMA1_Channel1 循环搬运 | rank1 PA4 NTC、rank2 PA5 电位器 |
| EXTI | EXTI9_5（PA8/PA9） | 编码器 A/B |
| RTC | LSE 32.768 kHz，32767 分频 → 1 Hz，32 位秒计数 | 日历/上电时间；模型 v0.9.0，未上板 |
| BKP | `BKP_DR1..DR10`，10×16 位 | 启动次数、32 位参数；模型 v0.9.0，未上板 |
| NVIC | EXTI9_5 优先级 4；TIM1_CC 优先级 5；USART2/3 优先级 6 | TIM3 不再产生中断 |

## 5. 已知硬件/工具限制

1. **PC13 的 RIF 问题**：CubeMX 6.19 的 F103C8 数据库缺少 `VP_RIF_VS_RIF1`，PC13 配成 GPIO 时导入会报一条非致命错误；PC13 GPIO 仍正常生成，固件可正常使用。
2. **RTC/LSE 生成缺口**：同一 RIF 缺失导致 RTC 无法实例化，CubeMX 生成的 `SystemClock_Config` 只含 HSE 72 MHz，不含 LSE。手写平台层已在 72 MHz 切换后单独 `HAL_RCC_OscConfig(LSE_ON)`，失败不影响核心时钟；`.ioc` 中的 PC14/PC15 与 `RCC_RTCCLKSOURCE_LSE` 不得删除。阶段 D 已把手写 RTC/BKP port 接到模型（LSE 32767 分频、`BKP_DR1..DR10`），但 **LSE 起振、走时、掉电保持仍未上板实测**。
3. **定时器时基双口径**：`.ioc` 是参考配置；固件运行时由模型 `pm_timer` claim 表重新 `retime`。排查 PWM 问题时先看代码里的 PSC/ARR，不要只看 `.ioc`。
4. **继电器极性**：PB5 高电平吸合（板端平台注释）；触点通断与吸合声未在本树复验。`RELAY stat` 的 `pb5=` 读回是模型保存的 PB5 输出锁存，不采样任何输入引脚。
5. **WS2812**：PB4 在 `.ioc` 中声明为开漏，但 CubeMX 生成物实际写成推挽（`GPIO_MODE_OUTPUT_PP`），且固件目前未实现 WS2812；实现时必须按开漏重新配置并确认外部上拉/电平。
6. **超声**：PA11 TRIG（GPIO 输出）、PA10 ECHO（TIM1_CH3 输入捕获）；ECHO 电平与分压未在本树实测，接入 5 V 模块前必须确认。
7. **未接器件**：SPI 无实际从机；本树没有 SPI demo。
8. **PB14 与继电器回读的复用**：PB14 只作 `TRACK` 单路循迹输入；继电器状态从 PB5 输出锁存读回，不接 PB14。若外部板把继电器触点反馈接到 PB14，必须先拆线或改跳线，不能同时启用 `TRACK` 与继电器反馈，否则同一引脚被两个功能抢用。
9. **蜂鸣器**：PB9 由 SysTick 软件相位翻转，固定 200 Hz、占空比 20%（5 ms 周期、1 ms 高），不占 TIM3 通道或中断；`PWM buz` 的频率/占空比参数在允许范围内时实际输出仍是 200 Hz / 20%，超范围回错误。
10. **RTC 预分频**：手写 port 只在 RTC 尚未运行时写 `PRLL=32767`；本板 backup domain 此前已在运行，`PRLL` 保持复位值 `0x8000`（分频 32769），长期走时约慢 2.6 s/天。M4 显示与校时不依赖该精度；下次 VBAT 掉电冷启动会重新写入 `0x7FFF`。长期精度未验证。
11. **OLED 固定四行**：行 1 模式 + 上电秒数，行 2 温湿度，行 3 NTC/POT，行 4 模式状态；M3 的距离/循迹/编码器压缩为 `M3 D=.. T=.. E=..`，M4 的日期/时间/星期压缩为 `MM-DD HH:MM:SS WDAY H|M`，不再占用行 2/3。AHT20 上电先显示 `T= --.-C RH= --.-%`，约 2 s 后出数。
12. **模式固定色**：TIM3 RGB 在进入模式时固定为 IDLE 蓝、M1 绿、M2 黄、M3 青、M4 白；M1 告警可临时覆盖为红、恢复后回绿，M2 允许 `RGB`/`M2 RGB` 覆盖黄色。注意：板级表把 PA6/PA7/PB0 命名为蓝/绿/红，而固件 `RGB r g b` 当前写 R→PA6、G→PA7、B→PB0；命名顺序不一致，LED 实际发光颜色未目视，本文的颜色词按命令分量口径。
13. **PA12 心跳**：PA12 推挽输出，仅 IDLE 每 500 ms 翻转一次（1 Hz 方波），其他模式拉低。零外接验证：IDLE 下用 Programmer CLI 读 `GPIOA ODR`（`0x4001080C`）bit12 在 `0xA308/0xB308` 间变化，`GPIOA CRH`（`0x40010804`）PA12 nibble=`0x2`（推挽输出 2 MHz）；OLED 行 4 的 `IDLE HB=` 同步递增。
14. **供电输出与 I2C 外扩**：本树没有外扩 I2C 设备，零外接验证用 `I2C` 扫描板载 `0x70`/`0x7A`，证明 PB6/PB7 总线与上拉可用；外扩模块本身未验证。供电输出 3.3 V 可用杜邦线接 PA5，`ADC` 的 `pot_mv` 应约 3300；5 V 不得直接进 ADC。本树未接线测量供电输出，标为未验证。

## 6. 硬件验证状态

- 2026-12-01 已重新上板：OpenOCD `verify` 烧录通过；串口抓到 banner、`TIME`、`TEL`、`SET`/`GET`/`MODE`/`EVENT`、`ADC`、`AHT`；OpenOCD 读回 `RCC_BDCR=0x8103`（LSEON/LSERDY/RTCEN、RTCSEL=LSE）、RTC CNT 1.1 s +1、BKP magic/layout/boot 保持。证据 `evidence/20261201-f/`。
- 2026-12-01 阶段 F1 上板：`C:\Users\CHForeve\AppData\Local\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe -c port=SWD -w build-f1-on\pm_f103_demo.hex -v -rst` 回读 `Download verified successfully`；串口与寄存器回读核对 ADC 双通道 + DMA、RGB 三路占空比、PB9 软件翻转、TIM1 捕获与 PB14 电平。证据 `evidence/20261201-f1/INDEX.md`；LED 颜色/亮度、蜂鸣器声音、继电器触点未目视/耳听。
- 2026-12-01 阶段 G 上板：Programmer CLI 2.24.0 烧 `build-g-on/pm_f103_demo.hex`，`-v` 回读成功；M1 四路阈值分别触发 `alm=1/2/4/8`，继电器 PB5、蜂鸣器 PB9、TIM3 红 100%/0/0 与 OLED 行 3 同步；`TIM3 CCR1=0x8CA0`（36000）、`CCR2=CCR3=0`，`GPIOB ODR` 告警时含 PB5=1 且 PB9 翻转，解除后 `0x0000F810`。证据 `evidence/20261201-g/`；按键/编码器物理动作未人工操作，使用 `EVENT` 复放同一入口。蜂鸣器验证纪律见 `AGENTS.md` §8。
- 2026-12-01 阶段 H 上板：Programmer CLI 2.24.0 烧 `build-h-on/pm_f103_demo.hex`，`-v` 回读成功；M2 下 TIM4 `CCR3=0xCC8`（45°/1000 µs）、TIM2 `CCR1=0x438`（30%）、TIM3 `CCR1=0x8CA0`（红 100%）、`GPIOB ODR=0x0000F830`（PB5=1、PB9=0）；`M2 BUZ 100` 后立即读 `buz=1`，下一次读 `buz=0`；M3 静默测距 `M3 stat dist=987 trk=0 enc=0`（98.7 cm），`TEL` 同步 `dist/trk/enc`，OLED 行 1/2/3 显示距离、`TRK/ENC` 与 `M3 D/T/E`。退出 M2 后 TIM2/TIM3 CCR=0、TIM4 `0x132D`（90°）、`GPIOB ODR=0x0000F810`。证据 `evidence/20261201-h/`；电机实际转动、舵机机械角度、LED 颜色/亮度、继电器触点/吸合声、蜂鸣器声音、编码器物理旋转与循迹遮挡未目视/耳听，`EVENT` 复放代替物理按键/旋钮。
- 2026-12-01 阶段 K 上板：Programmer CLI 2.24.0 烧 `build-k-on/pm_f103_demo.hex`，`-v` 回读 `Download verified successfully`；固定四行逐模式 `OLED dump` 一致（行 2/3 始终温湿度/ADC，M3/M4 只改行 4）；TIM3 三路 CCR 按模式为蓝 `0/0/0x8CA0`、绿 `0/0x8CA0/0`、黄 `0x8CA0/0x8CA0/0`、青 `0/0x8CA0/0x8CA0`、白三路 `0x8CA0`；`GPIOA CRH=0x88822488`、IDLE 下 `GPIOA ODR` bit12 在 `0xA308/0xB308` 间翻转，M2 下恒 `0xA308`；M2 `M2 stat ... buz=0`、`GPIOB ODR=0x0000F810`（PB5/PB9=0）。证据 `evidence/20261201-k/`；面板像素、LED 实际颜色/亮度、蜂鸣器声音未目视/耳听。
- 2026-12-01 阶段 I 上板：Programmer CLI 2.24.0 烧 `build-i-on/pm_f103_demo.hex`，`-v` 回读 `Download verified successfully`；M4 下 OLED 行 0 `MODE=M4 UP=15S`、行 1 `DATE=2026-12-01`、行 2 `TIME=12:37:26 TUE`、行 3 `RTC=OK SEL=H B=15`；`TIME` 回 `y=2026 mo=12 d=1 h=12 mi=34 s=56 wd=1`。`EVENT 3 1` 改时 +1、KEY2 后 `EVENT 3 2` 改分 +2，`TIMESET 849443696` 后回到 12:34:56 再 +1 分为 12:35:57。寄存器 `RCC_BDCR=0x00008103`（LSEON/LSERDY/RTCSEL=LSE/RTCEN）、`RTC CNTL 0x7BDD→0x7BE0`（3 s +3）、`PRLL=0x8000`（见 §5 第 10 条）。证据 `evidence/20261201-i/`；物理旋钮未转，`EVENT` 复放同一入口。
- 继承自 `v1.0.0` 的六条外设链人工验收（电机、舵机、编码器、继电器、循迹、超声）以及 ADC/蜂鸣器/OLED 的旧证据，仍按原口径标注；本轮未复测这些旧链路。
- OLED 四行页面作业已实测（98 ms/帧、200 ms 周期），但面板像素/残影未拍照；USART3 物理链路未接；BKP 断电保持未验。
- 任何新的上板结论必须写清：日期、烧录命令与回读结果、串口原文/日志路径、验收方式（人眼/人耳/寄存器读回）。
