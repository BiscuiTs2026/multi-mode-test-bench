# CubeMX 生成物与手写平台层逐项 diff

日期：2026-12-01。生成参考：`cubemx/generated/multi_mode_test_bench/`（CubeMX 6.19.0）。手写事实：`platform/stm32f103/`、`src/port/stm32f1/`。

结论：生成物只作对照，**不覆盖手写平台层**。本轮只吸收 LSE 使能；其余差异按下表保留手写实现。

| 项 | CubeMX 生成 | 手写平台层 | 处理 |
| --- | --- | --- | --- |
| HSE/PLL | HSE 8 MHz，PLL ×9，HCLK 72、APB1 36、APB2 72，ADC /6 | 相同：`pm_clock_init()` 的 HSE/PLL/APB 分频一致 | 保留手写 |
| LSE | 未生成（RTC 无法实例化） | 本轮新增：72 MHz 切换后单独 `HAL_RCC_OscConfig(LSE_ON)`；LSE 失败不回退核心时钟 | 已补 |
| ADC1 | 扫描 2 通道（IN4/IN5），规则组 Rank1/2，55.5 cycles | 单次非扫描，按通道逐次 `HAL_ADC_ConfigChannel`，55.5 cycles；ADC 时钟同为 /6 | 保留手写（模型是轮询单发） |
| I2C1 | HAL 100 kHz，7-bit，Duty 2 | 寄存器直配：CCR=180、TRISE=37（36 MHz 下 100 kHz），带总线自愈 | 保留手写 |
| TIM2 | PSC=71，ARR=49（20 kHz），PWM1 双通道 | 模型 claim/retime 动态 PSC/ARR；PA0/PA1 交替承载 duty | 保留手写（`.ioc` 只作参考时基） |
| TIM3 | PSC=71，ARR=999（1 kHz 更新） | 蜂鸣器 10 µs tick，运行时按音高改 ARR；PB9 由 ISR 翻转 | 保留手写 |
| TIM4 | PSC=71，ARR=19999（50 Hz），脉宽 1500 | 模型 claim/retime 动态 PSC/ARR；PB8 输出 | 保留手写 |
| USART2 | 115200 8N1，TX/RX，NVIC 优先级 6 | 115200 8N1，HAL UART，中断收 | 一致 |
| USART3 | 9600 8N1，TX/RX，NVIC 优先级 6 | 9600 8N1，与 USART2 共用解析器 | 一致 |
| EXTI | EXTI8/9/10 双边沿，EXTI9_5 优先级 4、EXTI15_10 优先级 5 | 手写端口自行配置 EXTI 与 NVIC，优先级相同 | 一致，保留手写 |
| GPIO 已用引脚 | 初始化全部 37 个物理引脚；PC13、PB1/PB2/PB3、PA12/PA15 也配成输入 | 只初始化实际使用的 LED/按键/继电器/I2C/ADC/PWM/UART/EXTI 引脚；未用引脚保持复位态 | 保留手写，不因生成物扩大初始化面 |
| PB4 WS2812 | 生成物实际写成 `GPIO_MODE_OUTPUT_PP`（`.ioc` 标的是 OD） | 固件目前没有 WS2812 代码，PB4 未初始化 | 记录差异；WS2812 实现时按 OD 重新确认 |
| PB9 蜂鸣器 | 推挽输出 | `pm_pwm_stm32f1.c` 配 2 MHz 推挽，TIM3 ISR 翻转 | 一致 |
| 时钟失败策略 | `Error_Handler()` 死循环 | HSE/PLL 失败保持 HSI 8 MHz 继续启动；LSE 失败忽略 | 保留手写（可诊断优先） |

## 未合并项

- 生成物的全量 GPIO 初始化、ADC 扫描模式、HAL I2C 句柄不会替换手写实现；
- 生成物不进入固件验证表；
- `.ioc` 中 PB4 的 OD 声明与生成物 PP 不一致，已记录，待 WS2812 实现时处理；
- RTC 仍无法由 CubeMX 6.19 实例化，本轮只补 LSE 振荡器，不启用 RTC 日历。
