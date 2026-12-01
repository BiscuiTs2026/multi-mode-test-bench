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

## 3. 引脚表（与 `.ioc` 逐项一致）

| 引脚 | 信号 | 模式 | 逻辑名 / 用途 |
| --- | --- | --- | --- |
| PA0-WKUP | TIM2_CH1 | PWM Generation1 CH1 | MOTOR_PWM1（DRV8833） |
| PA1 | TIM2_CH2 | PWM Generation2 CH2 | MOTOR_PWM2（DRV8833） |
| PA2 | USART2_TX | Asynchronous | DBG_UART_TX |
| PA3 | USART2_RX | Asynchronous | DBG_UART_RX，上拉 |
| PA4 | ADCx_IN4 | 模拟 | NTC_ADC |
| PA5 | ADCx_IN5 | 模拟 | POT_ADC |
| PA6 | GPIO_Output | 推挽输出 | RGB_BLUE |
| PA7 | GPIO_Output | 推挽输出 | RGB_GREEN |
| PA8 | GPXTI8 | EXTI 双边沿 | ENC_A，上拉 |
| PA9 | GPXTI9 | EXTI 双边沿 | ENC_B，上拉 |
| PA10 | GPXTI10 | EXTI 双边沿 | SONAR_ECHO |
| PA11 | GPIO_Output | 推挽输出 | SONAR_TRIG |
| PA12 | GPIO_Input | 浮空输入 | USER_IO_PA12 |
| PA13 | SYS_JTMS-SWDIO | Serial Wire | SWDIO |
| PA14 | SYS_JTCK-SWCLK | Serial Wire | SWCLK |
| PA15 | GPIO_Input | 浮空输入 | USER_IO_PA15 |
| PB0 | GPIO_Output | 推挽输出 | RGB_RED |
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
| TIM2 | CH1/CH2 → PA0/PA1，`.ioc` 参考 20 kHz（PSC=71，ARR=49） | 电机 PWM；实际运行时基由模型 `pm_timer` claim 表仲裁，以代码为准 |
| TIM3 | 内部时钟，`.ioc` 参考 1 kHz（PSC=71，ARR=999） | 蜂鸣器时基（更新中断翻转 PB9） |
| TIM4 | CH3 → PB8，`.ioc` 参考 50 Hz（PSC=71，ARR=19999，脉宽 1500） | 舵机 PWM；实际运行时基由模型 claim 表仲裁 |
| USART2 | 115200 8N1 | 主调试口，命令 + `hb` 心跳 |
| USART3 | 9600 8N1 | 蓝牙命令口，与 USART2 共用解析器 |
| I2C1 | 100 kHz，PB6/PB7 | AHT20（0x70）与 CH1116 OLED（0x7A）；地址为继承证据，未在本树复验 |
| ADC1 | 12 bit，扫描 2 通道，55.5 cycles | PA5 电位器、PA4 NTC |
| EXTI | EXTI9_5（PA8/PA9）、EXTI15_10（PA10） | 编码器 A/B、超声 Echo |
| RTC | LSE 32.768 kHz，32767 分频 → 1 Hz，32 位秒计数 | 日历/上电时间；模型 v0.9.0，未上板 |
| BKP | `BKP_DR1..DR10`，10×16 位 | 启动次数、32 位参数；模型 v0.9.0，未上板 |
| NVIC | EXTI9_5 优先级 4；EXTI15_10 优先级 5；USART2/3 优先级 6；TIM3 优先级 3 | 与 `.ioc` 一致 |

## 5. 已知硬件/工具限制

1. **PC13 的 RIF 问题**：CubeMX 6.19 的 F103C8 数据库缺少 `VP_RIF_VS_RIF1`，PC13 配成 GPIO 时导入会报一条非致命错误；PC13 GPIO 仍正常生成，固件可正常使用。
2. **RTC/LSE 生成缺口**：同一 RIF 缺失导致 RTC 无法实例化，CubeMX 生成的 `SystemClock_Config` 只含 HSE 72 MHz，不含 LSE。手写平台层已在 72 MHz 切换后单独 `HAL_RCC_OscConfig(LSE_ON)`，失败不影响核心时钟；`.ioc` 中的 PC14/PC15 与 `RCC_RTCCLKSOURCE_LSE` 不得删除。阶段 D 已把手写 RTC/BKP port 接到模型（LSE 32767 分频、`BKP_DR1..DR10`），但 **LSE 起振、走时、掉电保持仍未上板实测**。
3. **定时器时基双口径**：`.ioc` 是参考配置；固件运行时由模型 `pm_timer` claim 表重新 `retime`。排查 PWM 问题时先看代码里的 PSC/ARR，不要只看 `.ioc`。
4. **继电器极性**：PB5 高电平吸合（板端平台注释）；触点通断与吸合声未在本树复验。
5. **WS2812**：PB4 在 `.ioc` 中声明为开漏，但 CubeMX 生成物实际写成推挽（`GPIO_MODE_OUTPUT_PP`），且固件目前未实现 WS2812；实现时必须按开漏重新配置并确认外部上拉/电平。
6. **超声**：PA11 TRIG、PA10 ECHO；ECHO 电平与分压未在本树实测，接入 5 V 模块前必须确认。
7. **未接器件**：SPI 无实际从机；本树没有 SPI demo。

## 6. 硬件验证状态

- 2026-12-01 已重新上板：OpenOCD `verify` 烧录通过；串口抓到 banner、`TIME`、`TEL`、`SET`/`GET`/`MODE`/`EVENT`、`ADC`、`AHT`；OpenOCD 读回 `RCC_BDCR=0x8103`（LSEON/LSERDY/RTCEN、RTCSEL=LSE）、RTC CNT 1.1 s +1、BKP magic/layout/boot 保持。证据 `evidence/20261201-f/`。
- 继承自 `v1.0.0` 的六条外设链人工验收（电机、舵机、编码器、继电器、循迹、超声）以及 ADC/蜂鸣器/OLED 的旧证据，仍按原口径标注；本轮未复测这些旧链路。
- OLED 四行页面作业已实测（98 ms/帧、200 ms 周期），但面板像素/残影未拍照；USART3 物理链路未接；BKP 断电保持未验。
- 任何新的上板结论必须写清：日期、烧录命令与回读结果、串口原文/日志路径、验收方式（人眼/人耳/寄存器读回）。
