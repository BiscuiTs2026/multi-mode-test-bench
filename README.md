# 多模式综合实验台（multi-mode-test-bench）

## 定位

本目录是 **多模式综合实验台**，底座来自 `stm32f103-bringup v1.0.0`（`91a4f49`）全树复制；远程仓为 [`BiscuiTs2026/multi-mode-test-bench`](https://github.com/BiscuiTs2026/multi-mode-test-bench)。

> **证据口径**：本树复验了交叉编译、主机单测、静态分层检查三项（见 `PLAN.md`），并于 2026-12-01 上板复验了启动 banner、USART2 命令、`TIME`/`TEL`、AHT20 读数、LSE/RTC/BKP 寄存器与 200 ms OLED 页面作业（`evidence/20261201-f/`），同日又烧 ON 镜像核对 ADC 扫描 + DMA、RGB、SysTick 蜂鸣器、TIM1 超声与 PB14（`evidence/20261201-f1/`），随后核对 M1 四阈值告警联动（`evidence/20261201-g/`），阶段 H 又上板核对 M2 执行器与 M3 感知（`evidence/20261201-h/`），阶段 I 核对 M4 万年历与 RTC 寄存器（`evidence/20261201-i/`），阶段 K 核对固定四行布局、模式固定色与 PA12 心跳（`evidence/20261201-k/`）；2026-12-05 又核对八行仪表盘、选择切换与 IDLE 安全电平（`evidence/20261205-oled/`），随后实装官方 FreeRTOS-Kernel V10.6.2 并上板验证静态双任务、五模式、UART 唤醒与连续命令（`evidence/20261205-freertos/`）。其余上板证据仍继承自 `v1.0.0`，标注为“未在本树复验”；不得当作本树已验证结论。
`pm_*` 源码是 `BiscuiTs2026/stm32-peripheral-model` 的快照：GPIO/UART 等早期文件对应基线 **`aa342e5`**（v0.1，GPIO + UART）；
电机链于 2026-11-20 接入模型 **`69a578d`**（v0.7.0）的 `pm_pwm` / `pm_motor` core，逐字并入 6 个文件：
`include/pm/pm_pwm.h`、`include/pm/pm_pwm_math.h`、`include/pm/pm_motor.h`、`src/core/pm_pwm.c`、`src/core/pm_motor.c`、`src/common/pm_pwm_math.c`（按 git blob 双向核对一致）。
编码器链同源接入提交 **`69a578d`**（v0.7.0）的 `pm_encoder` core，逐字并入 `include/pm/pm_encoder.h`、`src/core/pm_encoder.c`，并把 `include/pm/pm_err.h`、`src/core/pm_err.c` 同步到同一提交（补 `PM_ERR_DISABLED` / `PM_ERR_NACK` / `PM_ERR_BUS`），共 4 个文件按 git blob 双向核对一致；板端 port 为自有实现（EXTI9_5 优先级仍为 4），组件层改调模型 API，`ENC` 回包文本不变。
继电器与循迹同样接入 `69a578d` 的 `pm_relay` / `pm_track` core，逐字并入 `include/pm/pm_relay.h`、`src/core/pm_relay.c`、`include/pm/pm_track.h`、`src/core/pm_track.c`（4 个文件 blob 双向一致）；继电器走 `pm_gpio`，PB5 作为 `BOARD_GPIO_RELAY` 加入板级逻辑引脚表，循迹 port 改为读 PB14 原始电平，组件回包文本不变。
定时器仲裁于 2026-11-20 接入模型 **`0e56b1c`**（v0.8.0）的 `pm_timer` claim 表，逐字并入 `include/pm/pm_timer.h`（blob `53c9403…`）、`src/common/pm_timer.c`（blob `43b4043…`）；TIM2（电机）与 TIM4（舵机）走 `claim/release/retime`，板端只读探测保留用于把 `PM_ERR_BUSY` 细分为 `err=timer` / `err=remap`，可见回包不变（决策 0023、INDEX §144）。
RTC/BKP 于 2026-12-01 接入模型 **`9b9856b`**（v0.9.0）：逐字并入 `include/pm/pm_rtc.h`、`pm_bkp.h`、`pm_time.h` 与 `src/core/pm_rtc.c`、`pm_bkp.c`、`src/common/pm_time.c`；板端 port 为自有寄存器实现（LSE 32768 分频、`BKP_DR1..DR10`），组件 `cal_dev`/`mode_dev` 只调 `pm_*` 契约（决策 0025）。
ADC 扫描于阶段 F1 对齐模型 **`24839b9`**（v0.10.0）的 `pm_adc_scan` 契约；模型仓提供契约/core/mock，本仓板级实现直接提供同一端口契约，**未链接模型 core**（模型仓未提供 F1 扫描端口），见决策 0006。2026-12-05 选择性同步开发快照 **`29fd9fca8854`**：`pm_config.h`、`pm_event.h`、`pm_timer.h`、`pm_timer.c`、`pm_uart.c` 与上游 blob 一致；`pm_osal.h` 保留声明式分层适配，固件使用 FreeRTOS/CM3 后端，host 使用确定性后端；未覆盖手写 platform/port。本仓当前模型同步基线以该快照为准，逐文件依据见 `evidence/20261205-oled/INDEX.md`。
板端原有舵机/蜂鸣器 API 已整体迁到 `include/pm/pm_servo.h`（仅改 include guard 与 `pm_pwm_init`→`pm_servo_init`，函数语义不变）。
早期 GPIO/UART 复制发生在 `aa342e5` 成型前的工作树中间态——7 个 GPIO/UART 文件与该提交逐字节相同，
`include/pm/pm_port.h` 少 167 行 SPI 声明；凡涉及 `pm_*` 契约的漂移，**以模型仓为准**，按 `PATCHES.md` 回同步。
本仓只保留这块 KEYSKING 学习板的实测改动与上板证据（`evidence/INDEX.md` 为登记表），不对外交付。

---

一套按"接口契约优先"方式组织的 STM32F1 外设代码：上层只依赖 `include/pm/` 里的公共 API，芯片相关的一切都收敛在 port 层。目标是换板子只改一张引脚表，换芯片只换一个 port 目录，核心逻辑永远能在主机上跑单测。

当前处于 **上板验证阶段**：`pm_*` 契约层覆盖 GPIO、UART、PWM、输入侧、继电器、电机、RTC/BKP、日历与定时器仲裁（`pm_pwm.h`、`pm_track.h`、`pm_encoder.h`、`pm_relay.h`、`pm_motor.h`、`pm_timer.h`、`pm_rtc.h`、`pm_bkp.h`、`pm_time.h`）。ADC 扫描对齐模型 v0.10.0 的 `pm_adc_scan` 契约，但本仓未落该头文件、也未链接模型 core（板端直接实现，见决策 0006）。原先留在 APP 胶水里的部分已在 S3–S10 拆分中下沉：USART2/USART3 共享解析与空闲帧判定在 `src/components/pm_cmd/`（`pm_linebuf` 分帧：半帧、粘包、溢出断包），`HELP`/`PING`/`STAT`/`I2C` 回包在 `src/components/sys_cmds/`，AHT20 在 `src/components/aht20_dev/`，ADC 后台采样在 `src/components/adc_dev/`，OLED 八行仪表盘在 `src/components/oled_ui/`、`oled_ch1116/`，模式层与遥测在 `src/components/mode_dev/`，M1 阈值与告警联动在 `src/components/env_mon_dev/`，M2 执行器在 `src/components/m2_dev/`，M3 感知在 `src/components/m3_dev/`，M4 万年历在 `src/components/m4_dev/`，IDLE PA12 心跳在 `src/components/heartbeat_dev/`，RGB 在 `src/components/rgb_dev/`，日历/BKP 在 `src/components/rtc_dev/`；测距作业在 `src/components/sonar_dev/`（默认 OFF、`DIST` 回 `disabled`；`PM_ENABLE_SONAR=ON` 时可用，见验证状态表）；`src/app/main.c` 只剩初始化、钩子绑定与 `app_runtime_start()`；`app_runtime.c` 运行 input/worker 两个 FreeRTOS 静态任务。

---

## 验证状态

每个上板结论都有对应日志，登记表在 [evidence/INDEX.md](evidence/INDEX.md)，逐条推导与失败记录在 [PATCHES.md](PATCHES.md)（下文 § 号均指该文件）。飞书原文的 22 项板载资源逐条覆盖、10 条验收对照、时间台账与两条演示脚本见 [docs/FINAL-REPORT.md](docs/FINAL-REPORT.md)。

| 项目 | 状态 | 证据 / 数字 |
| --- | --- | --- |
| 交叉编译 | 通过（本树已实测） | `arm-none-eabi-gcc 14.3.1`，`-Wall -Wextra -Wshadow`，项目代码无警告 |
| 尺寸 | 通过（本树已实测） | **OFF**：Flash **56876 B（86.79%）**，RAM **10856 B（53.01%）**；**ON**：Flash **57812 B（88.21%）**，RAM **10880 B（53.13%）**（`build-20261206-rgb-off`/`-on`，`evidence/20261206-rgb-map/build-off.log`、`build-on.log`） |
| 产物 | 已生成 | `pm_f103_demo`（ELF）、`.bin`（OFF 56480 B；ON 57428 B）、`.hex`、`.map` |
| 主机单测 | 通过（本树已实测） | 原套件 556 + RTOS 并发边界套件 69 = **625 项断言，0 失败**（MSVC，C11；`evidence/20261205-freertos/host-tests.log`） |
| FreeRTOS | 通过（编译 + 上板，带限制） | 官方 Kernel V10.6.2，1 kHz 抢占式调度；input/worker/idle 静态分配，UART ISR 静态信号量唤醒；ON 烧录、五模式、任务切换采样和连续命令通过（`evidence/20261205-freertos/INDEX.md`）；物理输入已于 2026-12-06 人工复验；长期稳定性和 stack watermark 未验证 |
| 动态分配 | 不存在 | `nm` 中无 `malloc` / `free` / `_sbrk`（`evidence/20261205-freertos/dynamic-symbols.log`） |
| 时钟 | 72 MHz | `RCC_CFGR = 0x001D040A`（HSE+PLL×9、APB1÷2）；banner `core clock = 72000000 Hz`（§2） |
| USART2 调试口 | 通过 | 115200 8N1 双向收发，`hb` 每秒一行（§5） |
| USART3 蓝牙口 | 通过 | 9600 8N1，与 USART2 同一解析器；2026-11-18 端到端验过（`bt-verify2.log`：`HELP` 266 B 完整、`AHT` 51 B 与页面一致，§14.1）；此后 `HELP` 增至 **26 行**（2026-12-01 本树上板实测；字节数未重测），蓝牙侧未再做回归——期间改动不涉及 USART3 收发路径，不丢尾机制见 §11、§14 |
| I2C1 | 通过 | 扫描到 `0x70`（AHT20）与 `0x7A`（OLED），PB6/PB7，100 kHz（§9） |
| AHT20 温湿度 | 通过 | `AHT ok rh=59.5 t=20.9 raw=...`（阶段 F 串口）与阶段 K OLED 行 2 `T=21.0C RH=51.8%`；上电约 2 s 出数，之前显示 `--.-`（§12） |
| HC-SR04 测距 | 可选启用（默认 OFF） | 默认 `PM_ENABLE_SONAR=OFF`：`DIST` 固定回 `DIST err=disabled`。`-DPM_ENABLE_SONAR=ON` 时用 **TIM1_CH3 (PA10) 输入捕获**、1 MHz 时基（PSC=71，ARR=65535），PA11 保持 TRIG；2026-12-01 上板读回 `TIM1 CR1=0x1/DIER=0x8/CCMR2=0x1/CCER=0x100/PSC=71/ARR=0xFFFF`，`DIST cm=98.7 us=5727`，捕获路径通过；旧 DWT 实现的 `cm=5.9/6.2/7.1` 证据见 §133、决策 0020；未用尺子校距 |
| CH1116 OLED | 通过（含冷启动恢复） | 200 ms 八行仪表盘，常规整帧约 104–105 ms；2026-12-06 增加完整 init 有界重试、ON/SHOW 方向恢复与约 2 s 项目名/进度条动画。用户实测 5 次冷上电均正常；末次 AF 累计 1 且稳定。见 `evidence/20261206-oled-boot/INDEX.md` |
| 按键 | 通过（带限制） | 20 ms 消抖，6 组 pressed/released 无重复无漏（§7，早期裸机固件）。2026-12-05 FreeRTOS input 任务每 5 ms 服务按键，worker 消费事件并输出日志；消抖、计数与队列并发边界由新增 69 项主机检查覆盖，五模式选择用 `EVENT 1 256/257/512` 复放通过（`evidence/20261205-freertos/`）。**2026-12-06 已由人复验 KEY1 五模式循环、KEY2 选择与编码器输入** |
| ADC1 | **部分通过（新扫描路径已上板）** | PA5 电位器静态 2124–2126（30 次极差 2 LSB）；PA4 NTC 升温 raw 2293→1792、降温回升，判定 NTC 在分压低端（§28）。**2026-12-01 改为 ADC1 双通道扫描 + DMA1_Channel1 循环搬运并上板核对**：`ADC pot=2451 pot_mv=1975 ntc=2274 ntc_mv=1833`；`ADC1 CR1=0x100`(SCAN)、`CR2=0x001E0103`(CONT+DMA)、`SQR3=0xA4`(IN4/IN5)、`DMA1 CCR1=0x25AF`、`CNDTR1=2`，DMA 缓冲 `08E6 0993` 与串口一致；电位器转动响应仍未验证（缺十字螺丝刀） |
| USART2 命令（本树 2026-12-01） | 通过 | banner `multi-mode-test-bench`、`core clock = 72000000 Hz`；`TIME`、`TEL`、`SET tel 500`/`GET tel=500`、`SET mode 1`、`EVENT 1 7`、`ADC pot=4095 ntc=2277`、`AHT ok rh=59.5 t=20.9` 均有回包（`serial.log`） |
| LSE / RTC（本树 2026-12-01） | 通过 | OpenOCD 读 `RCC_BDCR=0x8103`：LSEON=1、LSERDY=1、RTCSEL=LSE、RTCEN=1；RTC CNT 1.1 s 内 +1（`0x30E87607`→`0x30E87608`）；`TIME` 回 2026-01-01 且秒数递增（`openocd-lse.log`） |
| BKP（本树 2026-12-01） | **部分通过** | `BKP_DR1=0xA5C3`（magic）、`DR2=0x2`（layout）、`DR3=0x2`（boot）跨复位保持（`evidence/20261201-f/`）；**断电/VBAT 保持未验证** |
| OLED 八行仪表盘 | 通过（2026-12-06 人工） | IDLE/M1/M2/M3/M4、局部反白、KEY2/编码器选择、无残影和冷启动恢复均由用户目视确认；详见 `coordination/tasks/20261206-manual-acceptance.md` 与 `evidence/20261206-oled-boot/INDEX.md` |
| M1 环境监控（本树 2026-12-01） | **部分通过** | `MODE 1` 后 `GET` 见四阈值与 `sel/alm/out`；`SET temp/rh/ntc/pot` 分别触发 `alm=1/2/4/8`，`TEL` 同步 `out=1 rgb=1`，`RELAY stat pb5=1`、`PWM stat buz=200Hz/20%`、`RGB stat 100 0 0`、OLED 行 4 `M1 ALM ...`；回落后 `pb5=0`、`buz=off`、`RGB 0 100 0`；退出 M1 后按目标模式固定色（到 IDLE 为蓝）。`MODE 1` 与 KEY1/KEY2/编码器事件用 `EVENT` 复放通过，**物理按键/旋钮未由人操作，LED 颜色与继电器触点未目视**。证据 `evidence/20261201-g/` |
| M2 执行器实验室（本树 2026-12-01） | **部分通过** | `MODE 2` 后：`M2 SERVO 45` → TIM4 `CCR3=0xCC8`（1000 µs，`PSC=21/ARR=0xFFAD`）；`M2 MOTOR FWD 30` → TIM2 `CCR1=0x438`(1080)、`CCR2=0`；`M2 RGB 100 0 0` → TIM3 `CCR1=0x8CA0`、`CCR2/3=0`；`M2 RELAY ON` → `GPIOB ODR` bit5=1；`M2 BUZ 100` 回 `buz=1` 后下一次 `M2` 已 `buz=0`，单次 ≤500 ms。OLED 行 4 `M2 S45 M30 R1 C1`；进入 M2 的命令分量为黄（`RGB 100 100 0`）。`EVENT` 复放 KEY2/旋钮/编码器按键完成选择、调速、换向、换色、继电器翻转与短响；**电机是否真转、舵机机械角度、LED 颜色/亮度、继电器触点、蜂鸣器声音未目视/耳听**。退出 M2 时 TIM2/3 CCR 归零、TIM4 回 90°、PB5/PB9=0，随后按目标模式固定色（到 IDLE 为蓝）。证据 `evidence/20261201-h/`、`20261201-k/` |
| M3 感知（本树 2026-12-01） | **部分通过** | `MODE 3` 后静默测距 `M3 stat dist=987`（98.7 cm），`TEL` 同步 `dist= trk=0 enc=0`；固定布局下行 2/3 仍为温湿度与 ADC，行 4 `M3 D=34.2 T=0 E=0`（阶段 K 实测 `evidence/20261201-k/serial-layout.log`）。**编码器未物理转动、循迹未遮挡/移线，`enc=0/trk=0` 为静止值；距离未用尺子校准**。证据 `evidence/20261201-h/`、`20261201-k/` |
| M4 万年历（本树 2026-12-01） | **部分通过** | 阶段 I 当时 OLED 行 0 `MODE=M4 UP=15S`、行 1 `DATE=2026-12-01`、行 2 `TIME=12:37:26 TUE`、行 3 `RTC=OK SEL=H B=15`；阶段 K 起改为固定四行，行 2/3 仍为温湿度与 ADC，行 4 `12-01 13:05:55 TUE H`（`evidence/20261201-k/serial-layout.log`）。`TIME` 回 `y=2026 mo=12 d=1 h=12 mi=34 s=56 wd=1`；`EVENT 3 1` 时 +1（12→13），KEY2 后 `EVENT 3 2` 分 +2；`TIMESET 849443696` 后回到 `12:34:56`，再 +1 分为 `12:35:57`。RTC 寄存器 `RCC_BDCR=0x00008103`、`CNTL 0x7BDD→0x7BE0`（3 s +3）；`PRLL` 读回复位值 `0x8000`（RTC 已运行时未重写，约慢 2.6 s/天，长期精度未校准）。**物理旋钮未转，`EVENT` 复放同一入口**。证据 `evidence/20261201-i/`、`20261201-k/` |
| 固定四行 / 模式色 / PA12 心跳（阶段 K） | **通过（串口 + 寄存器）** | `MODE 0..4` 的 `OLED dump`：行 1/2/3 始终是模式/up、温湿度、NTC/POT，行 4 分别是 `IDLE HB=..`、`M1 OK..`、`M2 S90..`、`M3 D=..`、`12-01 .. TUE H`。TIM3 CCR 实测：IDLE 命令蓝 `0/0/0x8CA0`、M1 命令绿 `0/0x8CA0/0`、M2 命令黄 `0x8CA0/0x8CA0/0`、M3 命令青 `0/0x8CA0/0x8CA0`、M4 命令白三路 `0x8CA0`。PA12 `GPIOA CRH=0x88822488`（PA12 推挽输出），IDLE 下 `ODR` bit12 在 `0xA308/0xB308` 间翻转，M2 下恒为 `0xA308`；`OLED L3=IDLE HB=..` 递增。AHT 上电先 `T= --.-C RH= --.-%`，约 2 s 后出数（`serial-aht-boot.log`）。证据 `evidence/20261201-k/` |
| USART3 分帧（本树 2026-12-01） | 通过（主机） | `pm_linebuf` 28 项断言覆盖半帧/粘包/噪声/空闲/溢出断包；USART2 实机命令走同一解析器。**USART3 物理链路本轮未接** |
| PWM 舵机 / 蜂鸣器 | **部分通过** | PB8 五档脉宽 500/1000/1500/2000/2500 µs 与回包一致；阶段 H 实测 TIM4 `PSC=21`、`ARR=0xFFAD`、45° `CCR3=0xCC8`，`PWM dbg` 的 `fpwm=50.0Hz`；旧 `psc=71` 证据仅作历史（§32）。**舵机"有动作"已由用户目视确认；角度精度、到位抖动/回弹、带负载表现未验证；蜂鸣器已改为 SysTick 固定 200 Hz / 20%，2026-12-01 回读 `GPIOB CRH` PB9=推挽输出、8 次 `GPIOB ODR` 在 `F810/FA10` 间交替，软件相位在翻转；声音未采集**（§30.3） |
| RGB（TIM3 PA6/PA7/PB0） | **部分通过（命令/寄存器）** | 2026-12-01 新增并上板：`RGB 30 40 50` → `TIM3 PSC=1/ARR=35999/CCER=0x111`，`CCR1/2/3=10800/14400/18000`（30%/40%/50%），`RGB off` 归零；**LED 实际颜色与亮度未目视**。上板时修正 `pwm_count` 3→6 与 `rgb_dev_init` 未传 `cfg.hw_id` 两个缺陷 |
| 循迹 PB14 | **部分通过** | 盖黑物 2 轮：`TRACK raw=1` → `raw=0` → `raw=1`，同状态内无跳变（1.78 s 采样，§31.3）。**只有一路，单路遮挡与全黑不可区分**。2026-11-20 改走模型 `pm_track` core（port 自有实现读 PB14 原始电平，组件保持 `raw=` 语义）后，`TRACK raw=1` 与 `TRACK err=usage` 与基线逐字一致（`evidence/relay-track-20261120.log`）；2026-12-01 复核 `TRACK raw=0` 与 `GPIOB IDR=0xBCD2` 的 bit14=0 一致，PB14 仍为上拉输入（`GPIOB CRH` 对应 nibble=0x8）；遮挡动态**本轮未复测** |
| 编码器 PA8/PA9 + 按键 PB15 | **部分通过** | `ENC` 双向计数 0→89→−32，cw 为正、ccw 为负，`ENC clear` 正常（§31.3）；2026-11-20 手转复测逆 24→−12、顺 −12→24 精确回零，`btn` 1→0→1 跟随按压约 3.5 s（`evidence/manual-m8-encoder.log`）。同日编码器链改走模型 `pm_encoder` core（板端 port 自有实现、EXTI9_5 优先级仍 4，组件改调模型 API，回包文本不变），上电 `ENC` 回包与基线逐字相同（`count=0 dir=idle a=1 b=1 btn=1`，`evidence/manual-m8-encoder-model.log`）；**本轮两次抓包窗口（60 s + 90 s）无人工转轮，改走模型后的动态计数轨迹与 `btn` 跟随未复测，记为未验证**。**符号与物理转向的对应未目视确认；`dir` 停手后保持最后一次方向、不回落 `idle`**。2026-12-01 起 `encoder_dev_service()` 每轮把计数变化折成 `MODE_EVT_ENC` 档数、把 PB15 按下折成 `MODE_EVT_ENC_BTN`，与按键/串口同队列；M1 调阈值、M2 调执行器并在 M2 内执行当前项，`EVENT 3/4` 复放通过，**物理旋转/按压未重测** |
| 继电器 PB5 | **部分通过** | `RELAY stat/on/off` 三轮 `pb5=` 读回与请求一致（§34.3、`evidence/relay-20261119-a.log`）。**吸合"咔哒"声、触点通断、高电平=吸合的极性未验证**（§34.4）。2026-11-20 改走模型 `pm_relay` core（PB5 加入板级逻辑引脚表，组件调模型 API）后，`RELAY stat=0`、`on=1`、`off=0` 与基线逐字一致（`evidence/relay-track-20261120.log`）；2026-12-01 复核 `pb5=0/1/1/0`，PB5 为推挽输出；本项只证明命令与锁存行为，物理通断**仍未验证** |
| 电机 DRV8833（PA0/PA1） | **部分通过** | 2026-11-19：`MOTOR fwd/rev/stop/duty` 的 `ccr1/ccr2` 组合、`duty` 0/100/101 边界与错误分支全部与寄存器读回一致（§35.3、`evidence/motor-20261119-a.log`）；初始化另做 10‰ 时基复核与 TIM2 占用探测，失败回 `err=timer` / `err=remap`。2026-11-20：电机链改走模型 `pm_pwm` / `pm_motor` core（port 新增 TIM2 PWM ops），同一 M4 序列复跑**逐条一致**（`evidence/motor-20261120-a.log`），烧录带回读校验（`evidence/motor-20261120-flash.log`）；舵机链路因头文件迁移复跑五档脉宽与 `PWM dbg`，与既有证据**逐条一致**（`evidence/pwm-20261120-a.log`）。2026-11-20 晚：TIM2/TIM4 接入模型 v0.8.0 `pm_timer` claim 表，`MOTOR claims` 可查两路 owner，同 `hw_id` 二次申请回 `conflict`、蜂鸣器占用时回 `busy`，既有回包逐字不变；`err=timer` / `err=remap` 两条失败文案已用隐藏的 `MOTOR force timer|remap` 现场触发，注入后 claim 表与寄存器恢复、故障前后 MOTOR 命令逐字一致（INDEX §145，命令仅调试用）。**电机是否真转、`fwd/rev` 对应的轴方向、转速随占空比的变化未验证**（§35.4）；`MOTOR dbg` 与 live 60 s 浸泡本轮未复跑，记为**未验证**、不回填为通过 |
| SPI | **未验证** | 无实际器件；只有 HAL 源与默认关闭的 `PM_DEMO_SPI` 开关，本树没有 demo 实现 |

未做上板验证的部分不写成"可用"。

---

## 目录

```
docs/00-contract.md     接口契约（规范，先读这个）
docs/01-layering.md     目录、依赖、时序、移植
docs/PROTOCOL.md        串口命令协议：分帧、响应约定、命令表、判读陷阱
docs/FINAL-REPORT.md    收尾实现报告：22 项覆盖表、10 条验收、时间台账、两条演示脚本
docs/MANUAL-ACCEPTANCE.md 人工验收流程：只用板子 + USB + 串口助手/手机，逐项动作/现象/判据/留证
include/pm/             公共头，无厂商类型
src/core/               与硬件无关的模型（可在主机编译）
src/common/             模型里的纯算法/工具（pm_time、pm_pwm_math、pm_m2_math 等）
src/osal/               Cortex-M3/FreeRTOS 时基、临界区、任务启动与 UART 等待唤醒
src/port/stm32f1/       HAL 后端、UART ISR、pm_port_get()
src/components/         各器件/业务组件（aht20_dev、adc_dev、sonar_dev、m2_dev、m3_dev、m4_dev、heartbeat_dev 等）、sys_cmds
src/app/                main.c 做初始化；app_runtime.c 跑 input/worker；app_wiring.c 放命令表与适配器
platform/stm32f103/     板级引脚表、启动文件、链接脚本、HAL 配置
cmake/                  arm-gcc 工具链文件
cubemx/                 .ioc 与生成物（生成物只作 diff 参考）
tests/host/             内存 mock 后端 + 主机单测
evidence/               上板抓包日志 + INDEX.md 登记表
coordination/           任务卡、决策、资源锁
tools/check_layering.py 分层静态检查器（拷自 firmware-four-layer-architecture）
tools/CHECKER.lock      检查器版本/来源仓/来源提交/blob 的身份记录
.arch-roles             检查器的角色清单，如实描述本仓现有分层
.github/workflows/      CI 门禁：layering
third_party/            CMSIS、ST HAL 子集与 FreeRTOS-Kernel V10.6.2（原样分发）
```

---

## 构建

工具链：`arm-none-eabi-gcc` 14.3.1、CMake ≥ 3.20、Ninja。三者在 STM32Cube bundle 里，未加入全局 PATH 时用绝对路径（版本号随安装变化）：

```
%LOCALAPPDATA%\stm32cube\bundles\cmake\4.4.0+st.1\bin\cmake.exe
%LOCALAPPDATA%\stm32cube\bundles\ninja\1.13.2+st.1\bin\ninja.exe
%LOCALAPPDATA%\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe
```

```powershell
# 二选一：设环境变量，或配置时传 -DTOOLCHAIN_ROOT
$env:ARM_GCC_ROOT = "$env:LOCALAPPDATA\stm32cube\bundles\gnu-tools-for-stm32\14.3.1+st.2\bin"

cmake -S . -B build-arm -G Ninja `
      -DCMAKE_TOOLCHAIN_FILE=cmake/arm-gcc-toolchain.cmake
cmake --build build-arm
```

等价写法（不设环境变量，直接传参）：

```powershell
cmake -S . -B build-arm -G Ninja `
      -DCMAKE_TOOLCHAIN_FILE=cmake/arm-gcc-toolchain.cmake `
      -DTOOLCHAIN_ROOT="$env:LOCALAPPDATA\stm32cube\bundles\gnu-tools-for-stm32\14.3.1+st.2\bin"
cmake --build build-arm
```

工具链根目录没有写死默认值：设 `ARM_GCC_ROOT`，或配置时加 `-DTOOLCHAIN_ROOT=<gcc bin 目录>`；两者都没有时 configure 直接报错并提示这两种写法。若 `ninja` 不在 PATH，再追加 `-DCMAKE_MAKE_PROGRAM=<ninja.exe 绝对路径>`。产物在 `build-<task-id>/`：`pm_f103_demo`（ELF）、`.bin`、`.hex`、`.map`，构建结束会打印 Flash/RAM 占用。**本树 2026-12-05 实测**：FreeRTOS OFF 为 **56480 B / 10848 B（86.18% / 52.97%）**，ON 为 **57428 B / 10872 B（87.63% / 53.09%）**（`evidence/20261205-freertos/build-off.log`、`build-on.log`）；两版都含官方 FreeRTOS-Kernel V10.6.2、静态 input/worker 任务、模型开发快照 `29fd9fca8854` 的选择性同步、LSE 手写使能、五模式八行仪表盘与 PA12 心跳。

烧录（ST-Link，带校验、烧完复位）：

```powershell
& "$env:LOCALAPPDATA\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe" `
  -c port=SWD -w build-k-on/pm_f103_demo.hex -v -rst
```

上面的 `build-k-on` 是阶段 K 的实测目录；其他任务按 `build-<task-id>` 替换，不要共用 `build-arm`。

本树没有 CMake presets，`build-arm` 只是示例目录名；任务并行时按 `AGENTS.md` 一任务一构建目录（`build-<task-id>`）。

## 主机单测

不需要任何硬件，也不需要 ARM 工具链：

```powershell
cmake -S tests/host -B build-host
cmake --build build-host --config Debug
./build-host/Debug/pm_host_tests.exe
./build-host/Debug/pm_rtos_host_tests.exe
```

本次分别输出 `717 checks, 0 failure(s)` 与 `69 checks, 0 failure(s)`，合计 786 项；退出码 0 表示全过（`evidence/20261206-oled-boot/host-tests-final.log`、`rtos-host-tests-final.log`，2026-12-06；新增测试时同步更新此处）。host 不链接 FreeRTOS，使用可控时间的确定性 OSAL。

---

## 静态分层检查（CI 门禁）

`tools/check_layering.py` 是**从 `firmware-four-layer-architecture` skill 拷来的**四层检查器，不是本仓原创代码。当前同步到上游 **`d62c226`（checker 3.4.1，2026-11-21 升锁）**，用 `git archive` 从该提交取原文（落地时 CRLF 已逐字节还原为 LF，`git hash-object` 与上游 blob `dcc13499…` 一致），**代码逐字未改**，只按上游规定把文件头 `source-commit` 注释与 `SOURCE_COMMIT` 常量改成上游提交哈希。身份记录在 [tools/CHECKER.lock](tools/CHECKER.lock)：`checker-version` / `source-repo` / `source-commit` 三项由检查器自己比对，`source-blob` 是上游该提交里该文件的 git blob 哈希（人工核对用，检查器不读）。

升级步骤：`git worktree add --detach <临时目录> <新提交>` → 覆盖 `tools/check_layering.py` → 改 `SOURCE_COMMIT` → 同步 `tools/CHECKER.lock` 四行 → 跑下面两条命令，确认锁校验通过、ERROR 仍为 0，并逐条解释 WARN 的变化。

`src/osal` 现包含 Cortex-M3/FreeRTOS 时基、临界区、静态任务启动与 UART 等待唤醒；FreeRTOS 类型和 API 只留在该层。角色清单 [.arch-roles](.arch-roles) 按真实目录写：`platform/`、`src/port/` = bsp；`src/osal/` = osal；`src/core/`、`src/components/` = components；`include/pm/` = common（纯类型/常量/原型，任何层可包含）；`src/app/main.c`、`src/app/app_runtime.c` = glue。`third_party/`、`build-*/` 与 `cubemx/generated/` 用 `ignore` 指令排除在扫描外：厂商包在最底层、不会反调上层；生成物只作 diff 参考（决策 0002），有自己的 `main.c`，混扫会误报多个入口。

CI 是两步（见 [.github/workflows/layering.yml](.github/workflows/layering.yml)），任一步非零即失败；本地复跑同样两条：

```powershell
python tools/check_layering.py --version --lock tools/CHECKER.lock   # 检查器身份/版本漂移
python tools/check_layering.py . --glue-max-lines 86                 # 扫描
```

**ERROR 必须为 0（否则 CI 红）；WARN 只打印、不判失败。**

当前 4 条 WARN 是同一种、也是设计使然：`src/port/stm32f1/pm_port_stm32f1.c` 的 UART 中断里调用 `pm_uart_hw_rx_byte` / `pm_uart_hw_tx_complete` / `pm_uart_hw_error`，以及 `src/port/stm32f1/pm_encoder_stm32f1.c` 的 EXTI9_5 中断里调用 `pm_encoder_hw_edge`。中断服务留在端口层，只把字节/事件/AB 电平递给 `src/core/pm_uart.c`、`src/core/pm_encoder.c` 的钩子，正落在检查器第 4 项“bsp 调组件 ISR 钩子”的 WARN 分支上；确认仅中断上下文使用即可，既不升级成 ERROR 也不隐藏。

扫描耗时（本机 Windows，同一棵树）：检查器 3.0 无 ignore **24.1 s**；3.2.0 无 ignore **22.8 s**；3.2.0 加 `ignore` 后 **0.19 s**。三者 ERROR/WARN 逐条相同。

`--glue-max-lines` 是棘轮：经过 S3–S10 拆分及 FreeRTOS 任务迁移，`src/app/main.c` 已低于既有 **86 行**上限；CI 与本地继续用 `--glue-max-lines 86`，本次检查为 0 ERROR（`evidence/20261205-freertos/layering.log`）。拆分前的历史（1277 → 1283 → 1500 → 1663/1668，上限一度抬到 1700）与取舍理由在 [PATCHES.md](PATCHES.md) §20、§27.5、§29.5；后续新增逻辑优先下沉到组件或运行时 glue，不抬高 `main.c` 闸门。

检查器 3.2.0 新增的 `layers` 指令本仓没有启用：它改变的是“没有 components 层时 APP 可直调 BSP”这一条放行规则，而本仓有真实的 components 层，声明了也不会改变任何一条判定。

---

## 命令接口

USART2（115200）与 USART3（9600，蓝牙透传）跑**同一个解析器，两路完全等价**：命令大小写不敏感；行尾 `\r` / `\n` 可带可不带，不带时空闲 **100 ms** 自动提交；**任何命令都必有一条回包**（未知命令回 `ERR unknown=<原文>`），回包是单行 `KEY=value`，以 `\r\n` 结尾。每路 UART 有独立 RX 环形缓冲，`pm_linebuf` 负责拆帧：半帧跨多次读取保留、一次读取里的多条命令按 CR/LF 逐条执行、超过 64 B 的断包整条丢弃并回 `CMD drop=overflow`。

| 命令 | 作用 |
| --- | --- |
| `HELP` | 列出全部命令（OFF/ON 均 26 行，`DIST` 一行内容不同；按命令表生成，未重新量字节） |
| `PING` | 回 `PONG` |
| `STAT` | 时钟、运行秒数、按键计数、串口累计字节 |
| `I2C` | 扫描 I2C1，列 8 位写地址（本板 `0x70`、`0x7A`） |
| `KEYS` | 读按键计数并清零 |
| `AHT` / `AHTS` | 读 AHT20 温湿度；`AHTS` 是 repeated START 对照，拿到的是上一次结果 |
| `DIST` | 单次 HC-SR04 测距；默认 `PM_ENABLE_SONAR=OFF` 回 `DIST err=disabled`；ON 时用 TIM1_CH3 输入捕获输出 `cm/us`（决策 0020） |
| `ADC` | 读 PA5 电位器与 PA4 NTC 的原始值与 mV（ADC1 双通道扫描 + DMA 缓存） |
| `PWM` | `stat` 看舵机/蜂鸣器状态；`servo <0..180>` 设角度；`buz <100..5000> [duty]` 开蜂鸣器（实际固定 200 Hz / 20%）、`buz off` 关；`sweep` 0→180→0 慢扫两轮（每档 300 ms，结束回 90°），用于肉眼确认；`dbg` 只读打印 TIM4/RCC/GPIOB 寄存器、两次 CNT 采样与按 PSC/ARR 反算的 `fpwm`；`test` 把 PB8 临时切成 GPIO 推 1 Hz 方波 10 s（诊断用，阻塞 10 s，结束后恢复复用与 90°） |
| `RGB r g b` / `RGB off` / `RGB stat` | TIM3_CH1/2/3 → PA6/PA7/PB0，三路 1 kHz PWM，分量 0..100；`stat` 回 `RGB r g b hz=1000` |
| `TRACK` | 读 PB14 循迹模块的原始电平（`raw=1` 未遮挡 / `raw=0` 黑物或遮挡） |
| `ENC` | 读编码器 32 位计数、最后方向、A/B 电平与 PB15 按键（`1`=松开）；`ENC clear` 清零 |
| `RELAY` | `on` / `off` 驱动 PB5 继电器线圈，`stat` 读回模型保存的 PB5 输出锁存（`pb5=0\|1`）；PB14 不参与继电器回读 |
| `MOTOR` | `fwd [duty]` / `rev [duty]` / `stop` / `brake` / `duty <0..100>` / `stat`；PA0/PA1 = TIM2_CH1/CH2，20 kHz，回包带 `hz/arr/ccr1/ccr2` 寄存器读回；TIM2/TIM4 由模型 `pm_timer` claim 表仲裁（open claim / close release / 改频 retime）。另有隐藏诊断 `claims/conflict/busy/force timer\|remap`：只用于调试，不在 `HELP`，不影响正常启动与 `fwd/stat/stop` 回包，生产固件不得依赖 |
| `TIME` | 读 LSE 日历与运行时间：`y/mo/d/h/mi/s/wd/epoch/up_ms/boot`；RTC 不可用时回 `TIME err=rtc` |
| `TIMESET <epoch>` | 把 RTC 设为 2000-01-01 起的秒数；`0` 与非法值回 `TIMESET err` |
| `PARAM` / `PARAM SET <u32>` | 读/写备份域里的一个 32 位参数（`BKP_DR3/DR4`），并显示启动次数 `boot` |
| `MODE` / `MODE <n>` | 显示或切换模式（`0=IDLE`、`1=M1` 环境监控、`2=M2` 执行器实验室、`3=M3` 感知、`4=M4` 万年历），切换时打印 `MODE enter/exit` |
| `M2` | M2 执行器实验室：`M2 servo <0..180>`、`M2 motor fwd\|rev\|stop [0..100]`、`M2 rgb r g b\|off\|next`、`M2 relay on\|off\|toggle`、`M2 buz [1..500]`、`M2 sel sv\|mo\|rgb\|rly\|buz`；蜂鸣器只短响，进入/退出 M2 强制安全态 |
| `M3` | M3 感知状态：`M3 stat dist=<0.1cm 或 -1> trk=<0\|1\|-1> enc=<count>`；距离由 500 ms 静默测距更新，不打印 `DIST` 行 |
| `SET <tel\|thr\|temp\|rh\|ntc\|pot\|mode> <v>` | 设置遥测周期（100–10000 ms）、当前选中阈值、四路 M1 阈值（温度 0..1250、湿度 0..1000、NTC/POT 0..4095；0=禁用）或模式（0..4）；成功后立即重判告警 |
| `GET [tel\|thr\|temp\|rh\|ntc\|pot\|mode\|sel\|alm\|out\|up]` | 读回设置、四路阈值、选中通道、告警掩码/输出状态或运行毫秒；不带参数返回一行汇总 |
| `TEL` | 立即输出一帧 `TEL seq= up= mode= name= now= rh10= t10= ntc= pot= ev= alm= out= rgb= sel= thr_t= thr_rh= thr_ntc= thr_pot= dist= trk= enc=` |
| `EVENT <id> [arg]` | 统一事件入口：`1=KEY`（arg 低 8 位 id，0x100 表示按下）、`3=ENC` 档数、`4=ENC_BTN`；本地按键与编码器走同一队列。KEY1 循环切模式；M1 下 KEY2 选阈值、旋钮调阈值；M2 下 KEY2 选执行器、旋钮调参数、编码器按键执行当前项；M4 下 KEY2 选时/分、旋钮改时/分 |
| `OLED on\|off\|clear\|test\|show\|frame\|col\|live\|dump` | 显示开关、清屏、测试页、静态文字、边框图案、列偏移、**200 ms 八行仪表盘**（第 1–3 行固定为模式/上电、温湿度、NTC/POT；第 4–8 行显示模式专属内容；M1/M2/M4 选中值约 400 ms 局部反白闪烁） |

参数、成功/失败回包原文、是否改变设备状态、蓝牙端的判读陷阱（回包被拆成多个气泡等），见 **[docs/PROTOCOL.md](docs/PROTOCOL.md)**。

### 模式行为

进入方式：`MODE <n>` 或 KEY1 循环 `IDLE → M1 → M2 → M3 → M4 → IDLE`。OLED 前三行在所有模式固定为模式/上电、温湿度、NTC/POT，后五行随模式切换。

| 模式 | 第 4–8 行 | RGB 固定色（命令分量） | 本地输入 | 行为要点 |
| --- | --- | --- | --- | --- |
| IDLE | 分隔线、心跳、事件数、按键提示 | 蓝 | KEY1 切模式 | PA12 1 Hz 心跳，心跳计数每 500 ms +1；无执行器动作 |
| M1 | TEMP/RH/NTC/POT 的设定值与当前值、NORMAL/ALARM 和继电器状态 | 绿（告警临时红） | KEY2 选阈值，旋钮改值 | 选中阈值反白闪烁；超限联动继电器、蜂鸣器、RGB 红与 `TEL`；退出关输出 |
| M2 | SERVO/MOTOR/RGB/RELAY/BUZZER | 黄（允许命令覆盖） | KEY2 选执行器，旋钮调，编码器按键执行 | 选中项反白闪烁；蜂鸣器单次 ≤500 ms；进入/退出安全态 |
| M3 | DISTANCE/TRACK/ENCODER 与采样状态 | 青 | 编码器按键切模式 | 每 500 ms 静默测距；循迹 PB14 与编码器计数进显示/`TEL` |
| M4 | DATE/TIME/WEEK 与 HOUR/MINUTE 编辑项 | 白 | KEY2 选时/分，旋钮改时/分 | 选中的小时或分钟反白闪烁；直接读 LSE RTC；`TIME`/`TIMESET` 同样可校时；不改日期 |

---

## 用法

### GPIO

```c
#include "pm_gpio.h"
#include "board_f103c8.h"

pm_gpio_pin_t led = { .id = BOARD_GPIO_HEARTBEAT };   /* PA12，IDLE 心跳 */
pm_gpio_cfg_t cfg = {
    .dir = PM_GPIO_DIR_OUT,
    .pull = PM_GPIO_PULL_NONE,
    .speed = PM_GPIO_SPEED_LOW,
    .initial_level = PM_GPIO_LEVEL_LOW,
};

(void)pm_gpio_configure(led, &cfg);
(void)pm_gpio_toggle(led);
```

### UART（异步、非阻塞）

```c
static pm_uart_t s_uart;
static uint8_t   s_rx[256];
static uint8_t   s_tx[512];

static const pm_uart_cfg_t cfg = {
    .hw_id = BOARD_UART_DEBUG,      /* USART2, PA2/PA3 */
    .baudrate = 115200,
    .parity = PM_UART_PARITY_NONE,
    .stop_bits = PM_UART_STOP_1,
    .data_bits = 8,
    .rx_storage = s_rx, .rx_size = sizeof(s_rx),
    .tx_storage = s_tx, .tx_size = sizeof(s_tx),
};

(void)pm_uart_init(&s_uart, &cfg);

/* worker 任务里 */
size_t got;
if (pm_uart_read(&s_uart, buf, sizeof(buf), &got) == PM_OK) {
    (void)pm_uart_write(&s_uart, buf, got, NULL, PM_UART_TIMEOUT_NOW);
}
pm_evt_t evt;
while (pm_uart_poll(&s_uart, &evt, NULL, NULL)) {
    /* 处理 RX_DATA / TX_DONE / ERROR */
}
```

关键行为：

- `pm_uart_write` 只入队，不忙等发送完成；
- 接收字节全部由 ISR 搬进环形缓冲，worker 任务读取；
- 用户回调只在 `pm_uart_poll` 里执行，永远不在中断上下文；
- 缓冲区满时丢数据并计数，可通过 `pm_uart_get_stats` 观测。

完整规则见 [docs/00-contract.md](docs/00-contract.md)。

---

## 与四层架构的关系

这套代码对应四层架构里 **BSP 及其接口** 的部分：

```
APP → components → OSAL → BSP(本仓库的 pm_* 契约) → 芯片后端 → HAL
```

- `pm_osal.h` 是 OSAL 的对外面，FreeRTOS/Cortex-M3 固件后端与 host 确定性后端放在 `src/osal/` 和 `tests/host/`；
- `pm_port.h` 是 BSP 的接缝，芯片实现放在 `src/port/`；
- APP 与 components 只 include `include/pm/`。

---

## 已知限制

- `pm_*` 契约覆盖 GPIO、UART、PWM、输入侧、继电器、电机、RTC/BKP、日历与定时器仲裁（`pm_pwm.h`、`pm_track.h`、`pm_encoder.h`、`pm_relay.h`、`pm_motor.h`、`pm_timer.h`、`pm_rtc.h`、`pm_bkp.h`、`pm_time.h`）；ADC 扫描对齐模型 v0.10.0 的 `pm_adc_scan` 契约，但本仓未落该头文件、也未链接模型 core（决策 0006）；I2C1 轮询主机、HC-SR04 捕获、RTC/BKP 已下沉到 `src/port/stm32f1/`，OLED 调度在 `src/components/oled_ui/`，`src/app/main.c` 只剩初始化，`app_runtime.c` 负责 input/worker 任务；
- SPI 只有 HAL 源和默认关闭的 `PM_DEMO_SPI` 开关，本树没有 demo 实现；Flash 编程、看门狗未实现，DMA 只用于 ADC1 扫描搬运（`src/port/stm32f1/pm_adc1_stm32f1.c`）；ADC1 扫描 + DMA 已于 2026-12-01 上板核对串口值与 DMA 缓冲；RTC/BKP 已于 2026-12-01 上板；
- **RGB 颜色已闭环**：板级 PA6/PA7/PB0 实际为蓝/绿/红；`rgb_dev` 已将公共 R/G/B 分别映射到 PB0/PA7/PA6。2026-12-06 用户确认 M2 默认黄、单色红/绿/蓝、M1 报警红及 IDLE 蓝，证据见 `evidence/20261206-rgb-map/INDEX.md`。
- PWM：TIM4 固定 50 Hz 只服务舵机 PB8；时基由模型 `pm_pwm_timing_compute` 选定为 `PSC=21`、`ARR=65453`（刻度 0.3056 µs，周期 20.00017 ms），不是早期手写驱动的 71/19999（决策 0022）；舵机五档脉宽已上板验收（§140），角度精度/到位抖动/回弹仍未采集；TIM3_CH1/2/3 归 RGB（PA6/PA7/PB0，1 kHz）；蜂鸣器 PB9 改由 SysTick 每 1 ms 软件相位翻转，固定 200 Hz / 20%，不占 TIM3；`PWM sweep` 阻塞约 5.7 s，期间 live 页与 `hb` 暂停、结束后补发；
- 输入侧：PB14 只有一路数字量，"单路遮挡"与"全黑"同为 `raw=0`，固件不可区分；编码器 x4 计数为 32 位有符号，两个方向符号相反，但符号与物理顺时针/逆时针的对应**未目视确认**；`dir` 只在有效跳变时更新、停手后不归零（已定案，决策 0022）；PB15 按键已抓到按下与松开（`btn` 1→0→1，约 3.5 s，M8），极性为 `1`=松开、`0`=按下（PB15 上拉输入）；
- UART 是逐字节中断，没有 DMA + 空闲中断的接收路径；TX 环 512 B，超长回包靠"边发边等"（`tx_bytes_all`）；
- live 模式每 200 ms 推一帧八行仪表盘（FreeRTOS ON 镜像常规整屏 8 页实测约 104–105 ms @ 100 kHz I2C；连续命令压力下出现过一次 1351 ms，不能据此推断实时性上界）；M1/M2/M4 的选中字符按约 400 ms 相位局部反白，标签与其余文本保持稳定；live 期间静态命令（`clear`/`test`/`show`/`frame`）照常接管，3 s 后自动交回；
- **测距默认关闭、可编译启用**：默认 `PM_ENABLE_SONAR=OFF`，`DIST` 回 `DIST err=disabled`；`-DPM_ENABLE_SONAR=ON` 时用 **TIM1_CH3 (PA10) 输入捕获**、1 MHz 时基（PSC=71，ARR=65535），PA11 保持 TRIG，`TIM1_CC` 优先级 5 低于编码器 `EXTI9_5` 的 4。旧 DWT 实现的绝对距离**已由用户现场验收（2026-11-20 晚，“没有问题，可通过”）**；TIM1 捕获路径已于 2026-12-01 上板核对寄存器与 `DIST cm=98.7 us=5727`，但未用尺子逐点对照、精度量化仍未做；编码器与 sonar 并发也曾由用户口述通过（无记录文件，§142）；
- 电机：TIM2 `PSC=0 / ARR=3599` → 20 kHz，只有一路通道出 PWM、另一路恒 0（DRV8833 单向驱动）；`duty 0` 与 `stop` 电气等价（两路 CCR=0、全低滑行），`dir` 字段只是状态记忆；`MOTOR brake` 是新增的独立命令（两路 1000‰ → CCR=3600/3600，低边双开），`stop` 仍是滑行、回包不变（M4 基线）；brake 后 `fwd/rev/duty` 会立即退出且不残留 1000‰；**"电机是否真的制动、制动多快"未验证**（需人看转子），`fwd/rev` 对应轴的哪个方向也未验证；电机未接时只能验证寄存器与回包；TIM2/TIM4 的 owner 与时基由 `pm_timer` claim 表仲裁，`PM_ERR_BUSY` 是模型外占用（板端不可修、别重试），`PM_ERR_CONFLICT` 是表内冲突（可修）；隐藏的 `MOTOR claims/conflict/busy/force` 只用于取证，不在 `HELP`、生产不依赖；
- 分层检查：本仓用 `tools/check_layering.py`（3.4.1，`tools/CHECKER.lock` 固定 `d62c226`）扫描，**本树 2026-12-05 FreeRTOS 版复跑 0 ERROR / 4 WARN**（`--glue-max-lines 86`，`evidence/20261205-freertos/layering.log`；4 条均为既有端口层 ISR 钩子）；`.arch-roles` 已把 `cubemx/generated/` 加入 ignore，避免生成物被误判为固件入口；
- 无行尾命令有 100 ms 判定窗口，碎片间隔小于它会被当成同一条命令的延续；
- 默认（OFF）构建里 `DIST` 在启动前就返回 `err=disabled`，不会进入测量。ON 构建的旧现象保留在案：自动测距结束后 60 ms 内手动 `DIST` 可能回 `err=timeout`，是 HC-SR04 余振，不是故障；输入侧抓包里未发任何 PWM/BUZ 命令也出现过 3.9–45.8 cm 短读数与一次 `err=timeout`（与手/黑物靠近超声视场时间重合，归因未确认，§31.6）；TIM1 捕获路径是否保留这些现象**未复测**；
- 没有 CMake presets；CI 只有静态分层检查（一个 job、两条命令，`.github/workflows/layering.yml`）；对象结构体布局不承诺 ABI 稳定。

## 第三方代码

`third_party/` 内为 ARM 的 CMSIS（Apache-2.0）、ST 的 HAL 驱动子集（BSD-3-Clause）与官方 FreeRTOS-Kernel V10.6.2（MIT），原样分发，版权归各自所有者。本仓库自带链接脚本与启动配置，未复制 ST 的链接脚本模板（其条款禁止再分发）。

## 许可

本仓以 MIT 许可证发布，全文见 [LICENSE](LICENSE)；`third_party/` 内第三方代码仍按其各自许可证分发（见上节）。
