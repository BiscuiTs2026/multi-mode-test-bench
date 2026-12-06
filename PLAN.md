# PLAN.md — 多模式综合实验台

更新时间：2026-12-06。状态只写“已实测 / 未验证 / 未开始”；本轮只验正常功能和稳定性，不验精度。

## 1. 项目目标

在 `stm32f103-bringup v1.0.0` 的四层底座上，做一个可演示、可复现的“多模式综合实验台”；同时把 `firmware-four-layer-architecture` 与 `stm32-peripheral-model` 的规则在真实工程里再实践一遍。

当前已实现 FreeRTOS 静态双任务、五模式、八行 OLED、启动恢复、串口/蓝牙和执行器联动；应用仓已提交并推送。

## 2. 当前状态

| 项 | 状态 | 证据 |
| --- | --- | --- |
| 底座复制 | 完成 | `stm32f103-bringup v1.0.0`（`91a4f49`）457 个跟踪文件，四层结构保留 |
| CubeMX `.ioc` | 完成 | `cubemx/multi_mode_test_bench.ioc`；两轮重载/重生成，应用文件哈希一致 |
| CubeMX 生成参考 | 完成 | `cubemx/generated/multi_mode_test_bench/`（Src/Inc、CMake、启动/链接；Drivers 已剔除） |
| 交叉编译（默认 OFF） | 已实测 | Flash 56876 B / 86.79%，RAM 10856 B / 53.01%（`evidence/20261206-rgb-map/build-off.log`） |
| 完整特性版（ON） | 已实测 | Flash 57812 B / 88.21%，RAM 10880 B / 53.13%（`evidence/20261206-rgb-map/build-on.log`） |
| 主机单测 | 已实测 | 717 + 69 = 786 checks，0 failure（`evidence/20261206-rgb-map/host-tests.log`、`rtos-host-tests.log`） |
| 分层检查 | 已实测 | 3.4.1，0 ERROR / 4 既有 ISR WARN，glue 上限 86（`evidence/20261205-freertos/layering.log`） |
| FreeRTOS 实装 | 已实测（编译/上板） | 官方 V10.6.2，静态双任务和 UART 唤醒；物理输入、OLED、分帧与栈余量已复验，压力 soak 见 `evidence/20261206-rtos-verification/INDEX.md` |
| 模型仓升级 | 已实测（模型仓本地） | `v0.9.0` / `9b9856b`（+ RSF 修正）；主机 772 checks、0 ERROR / 20 WARN、FLASH 29156 B（`evidence/20261201-d/model-*.log`） |
| RTC/BKP 闭环 | 已实测（主机） | `pm_rtc`/`pm_bkp`/`pm_time` 回灌；`TIME`/`TIMESET`/`PARAM` 命令；LSE 日历与启动计数未上板 |
| 模式层骨架 | 已实测（主机/编译/上板） | `mode_dev` OnEnter/OnEvent/Tick/OnExit、统一 `mode_dev_post()`、`TEL` 帧；2026-12-01 上板通过 |
| OLED 八行仪表盘 | 已实测（主机/上板/人工） | 五模式、局部反白、无残影、冷启动恢复与约 2 s 动画均经用户确认；`evidence/20261206-oled-boot/INDEX.md` |
| 传感器采样服务 | 已实测（上板） | AHT20 沿用后台读取；ADC PA4/PA5 每 200 ms 采样缓存；字段进 `TEL` |
| USART3 分帧 | 已实测（主机） | `pm_linebuf` 64 B：半帧/粘包/溢出断包 28 项断言；两路串口共用 |
| 按键与命令统一入口 | 已实测（编译/主机/人工） | 按键边沿、编码器档数/按键与串口统一入队；KEY1/KEY2、编码器旋转/按压均已人工复验 |
| 业务模式 | M1/M2/M3/M4 已落地 | `IDLE`/`M1`/`M2`/`M3`/`M4`；M1 告警联动见阶段 G，M2 执行器与 M3 感知见阶段 H，M4 万年历见阶段 I |
| CubeMX 生成物与平台层 diff | 完成 | `cubemx/PLATFORM-DIFF.md`；只吸收 LSE，其余保留手写 |
| LSE 手写使能 | 完成 | `platform/stm32f103/pm_platform.c` 在 72 MHz 后单独开 LSE，失败不回退 |
| 固件 banner 身份 | 完成 | `src/app/main.c` 改为 `multi-mode-test-bench` |
| 继承证据标注 | 完成 | README 顶部总口径 + 交叉编译/单测/尺寸逐项标注 |
| 当前应用提交 | 完成 | `5fe4395`，包含 FreeRTOS、OLED 启动恢复、RGB 修正与人工证据 |
| 业务模式 | 完成 | IDLE/M1/M2/M3/M4 均已上板并人工验收正常功能 |
| 远端推送 | 完成 | 应用 `main=5fe4395`；模型 `main=29fd9fca8854`，本次使用其已有优化，无新增模型提交 |

## 3. 阶段

### 阶段 A：基线与工程文件（已完成）

- 复制 `v1.0.0` 全树；
- 用 CubeMX 6.19 生成 STM32F103C8 的 `.ioc`，覆盖 HSE 72 MHz、LSE、全部外设与引脚；
- 验证 `.ioc` 可重载、可重生成；
- 跑通交叉编译、175 项主机单测、分层检查器。

### 阶段 B：规矩与基线提交（本轮）

- 新建 `AGENTS.md`、`HARDWARE.md`、`PLAN.md`；
- 清理 README 中的 `board-bringup` 身份与悬空引用，继承证据标注“未在本树复验”；
- `git init` + 基线提交；
- 决策 `0001`：基线来源、检查器 3.4.1、模型 v0.8.0、继承证据范围；
- 决策 `0002`：`.ioc` 生成物只作独立试验、不进固件验证表；LSE 由手写平台层补；
- 第一张任务卡与资源表登记（CubeMX 安装、构建目录）。

### 阶段 C：CubeMX 生成物合并（本轮完成 diff + LSE）

1. [x] 逐文件 diff `cubemx/generated/.../Src`、`Inc` 与 `platform/`、`src/port/`、`src/app/`，记录在 `cubemx/PLATFORM-DIFF.md`；
2. [x] 只吸收 LSE；ADC/I2C/TIM/UART/GPIO 保留手写实现，生成物不覆盖平台层；
3. [x] 补 LSE 使能：`pm_clock_init()` 在 72 MHz 后单独 `HAL_RCC_OscConfig(LSE_ON)`，失败不回退核心时钟；
4. [x] 验证：OFF/ON 交叉编译、主机单测、分层检查均通过；上板 LSE 波形未在本轮验证。

验收：`platform/` 手写代码不被生成物覆盖；LSE 配置存在；0 ERROR；单测 175 项不退化。

### 阶段 D：多模式业务（部分开始，2026-12-01）

- [x] 模型仓从 `8342580` 快进到 `9b9856b`（v0.9.0），新增 `pm_rtc`、`pm_bkp`、`pm_time` 与 67 项主机断言；
- [x] 应用仓逐字回灌 `include/pm/pm_rtc.h`、`pm_bkp.h`、`pm_time.h` 与 `src/core/pm_rtc.c`、`pm_bkp.c`、`src/common/pm_time.c`；
- [x] 板端 RTC/BKP port：LSE 32768 分频到 1 Hz，`BKP_DR1..DR10`；`cal_dev` 提供 `TIME`/`TIMESET`/`PARAM`；
- [x] 模式层骨架 `mode_dev`：OnEnter/OnEvent/Tick/OnExit，统一事件队列 `mode_dev_post()`，`TEL` 最小遥测帧；
- [x] OFF/ON 构建、238 项主机单测、分层检查 0 ERROR / 4 WARN；
- [ ] 上板验证 LSE 起振、复位后走时、VBAT 保持、`TIME`/`TEL` 串口原文；
- [x] 用 `M1` 替换 IDLE/RUN 空壳（阶段 G），新增业务组件继续走 `pm_*` 契约。

题目要求确定后，在 `src/components/` 与 `src/app/app_wiring.c` 增加模式；
每模式一条命令/一个状态机，不把业务塞回 `main.c`；新外设优先走 `pm_*` 契约，契约不够先回模型仓改，再升版本。

### 阶段 E：常驻闭环（本笔完成，2026-12-01）

- [x] OLED 四行仪表盘：模式/上电时间、温湿度、ADC、状态；200 ms 刷新，整行 21 字符 + 4 行空白重写；
- [x] AHT20 沿用后台读取，ADC PA4/PA5 每 200 ms 采样并缓存；字段进入遥测帧；
- [x] `pm_linebuf` 64 B 分帧：半帧、粘包、溢出断包；USART2/USART3 共用；
- [x] 本地按键边沿与 `MODE`/`SET`/`GET` 都进 `mode_dev_post()`；
- [x] OFF/ON 构建、266 项主机单测、0 ERROR / 4 WARN；
- [ ] 上板：烧录回读、启动 banner、`TIME`/`TEL`、LSE 起振、看屏验收（随后执行）；
- [ ] 推送应用仓与模型仓（含 `v0.9.0` 标签），`ls-remote` 核对哈希。

### 阶段 F：上板与发布（进行中）

- [x] STM32_Programmer_CLI 下载并 `-v` 回读校验；
- [x] 串口抓 banner、`TIME`、`TEL`、`LSE` 状态；
- [x] 能实测的项改口径并登记 `evidence/`。

### 阶段 F1：四处资源冲突收口（代码与门禁完成，2026-12-01）

- [x] ADC1 双通道扫描（PA4 NTC、PA5 pot）+ DMA1_Channel1 循环搬运，`adc_dev` 读缓存；
- [x] 模型仓新增 `pm_adc_scan`（v0.10.0，`24839b9`）：契约、core、主机 mock、5 类用例；
- [x] 超声改 TIM1_CH3 (PA10) 输入捕获，1 MHz，PA11 保持 TRIG；`TIM1_CC` 优先级 5；
- [x] TIM3_CH1/2/3（PA6/PA7/PB0）归 RGB 三路 1 kHz PWM，新增 `RGB` 命令；
- [x] 蜂鸣器迁到 SysTick 软件相位，固定 200 Hz / 20%，不再占 TIM3；
- [x] PB14 只作循迹、继电器回读走 PB5 输出锁存的说明写入 `HARDWARE.md` 与 `relay_dev.c`；
- [x] 应用 OFF/ON 43028/6816、43892/6832 B；host 266/0；分层 0 ERROR / 4 WARN；
- [x] 模型 host 794/0；ARM 29168/3376 B；分层 0 ERROR / 20 WARN；本地提交并打 `v0.10.0`；
- [x] 上板核对 ADC 扫描 + DMA、RGB、蜂鸣器、TIM1 超声、PB14（Programmer CLI 2.24.0，`-v` 回读；LED/声音/触点未目视）；
- [x] 推送两仓并用 `ls-remote` 核对哈希（应用 `main` = `ae661d5`，模型 `main`/`v0.10.0` = `24839b9`）。

### 阶段 G：M1 环境监控（2026-12-01）

- [x] `MODE 1` 进入 M1，`GET`/`TEL`/OLED 行 0 显示 `M1`；
- [x] AHT20 温湿度、NTC、电位器读数进 OLED 行 1/2 与 `TEL`；
- [x] 四路阈值默认 300/700/3500/4000，`SET temp|rh|ntc|pot` 可改、`GET` 可读，0=禁用；
- [x] 超限同时驱动继电器 PB5、蜂鸣器 200 Hz/20%、RGB 红 100/0/0、OLED 行 3 `M1 ALM ...` 与 `TEL alm=/out=/rgb=`；
- [x] KEY1/编码器按键切 IDLE↔M1，KEY2 选阈值，旋钮调阈值；按键、编码器、串口同走 `mode_dev_post()`；
- [x] OFF 45516/6912 B、ON 46372/6936 B；host 276/0；分层 0 ERROR / 4 WARN；
- [x] Programmer CLI 2.24.0 `-v` 烧录；四路告警分别复现并回读 TIM3 CCR/GPIOB ODR；`EVENT` 复放按键/编码器路径；物理按键/旋钮未人工操作；
- [x] 蜂鸣器验证纪律写入 `AGENTS.md` §8：默认静音、单响 ≤500 ms、测后立即 `MODE 0`/恢复阈值。

### 阶段 H：M2 执行器实验室 + M3 感知（2026-12-01）

- [x] `MODE 2` 进入 M2；`M2 SERVO/MOTOR/RGB/RELAY/BUZ` 控制舵机、电机双路调速、RGB、继电器、蜂鸣器；
- [x] KEY2 选执行器，编码器旋钮调当前项，编码器按键执行当前项；全部经 `mode_dev_post()`；
- [x] OLED 行 3 显示 `M2 S<角度> M<占空比> R<0|1> C<颜色码>`；进入/退出 M2 回安全态；
- [x] 蜂鸣器默认静音，`M2 BUZ` 单次 ≤500 ms，到期自动关，连续音强制关闭；
- [x] `MODE 3` 进入 M3；每 500 ms 静默测距，`M3 stat dist/trk/enc` 与 `TEL` 末尾 `dist/trk/enc` 同步；
- [x] OLED 行 1 `DIST=..cm`、行 2 `TRK=.. ENC=..`、行 3 `M3 D/T/E`；
- [x] OFF 49900/7184 B、ON 50852/7208 B；host 286/0；分层 0 ERROR / 4 WARN；
- [x] Programmer CLI 2.24.0 `-v` 烧录；TIM4/TIM2/TIM3 CCR 与 `GPIOB ODR` 回读、退出安全态、M2/M3 串口与 OLED dump 留档；
- [x] 物理按键/旋钮、电机、舵机、RGB、继电器、蜂鸣器、编码器与循迹均由人复验正常功能；精度不验收。

### 阶段 I：M4 万年历（2026-12-01）

- [x] `MODE 4` 进入 M4，OLED 行 0 保留 `MODE=M4 UP=<s>S`；
- [x] 行 1 显示 `DATE=YYYY-MM-DD`，行 2 显示 `TIME=HH:MM:SS WDAY`，行 3 显示 `RTC=OK SEL=H|M B=<boot>`；
- [x] KEY2 选时/分，编码器旋钮按 ±1 改当前字段，写回 RTC；`TIME`/`TIMESET` 保持可用；
- [x] 闰年（400 年规则、普通闰年、平年）与星期偏移主机单测补齐，295 checks / 0 failure；
- [x] OFF 50916/7184 B、ON 51868/7208 B；分层 0 ERROR / 4 WARN；
- [x] Programmer CLI 2.24.0 `-v` 烧录；串口 `TIME`/`OLED dump`、`RCC_BDCR` 与 RTC CNT 回读留档；
- [x] `EVENT 3/1 257` 复放改时改分，`TIMESET` 定点校时；物理旋钮未转；
- [ ] `PRLL` 读回复位值 `0x8000`（RTC 已运行时未重写），长期走时精度未验证。

### 阶段 J：收尾文档（2026-12-01）

- [x] `docs/FINAL-REPORT.md`：22 项功能覆盖表（归属、零外接验证方法、证据等级）；编号、名称、引脚/参数与 10 条验收已按飞书原文逐字校准（题目 `M64gd6JTjoolUaxZK9ocrAv6ngg` revision 1，参考答案 `FB8hdjLkGonnGXxeD6Xc8mHcnGb` revision 1）；
- [x] 10 条验收逐条对照（实现、证据路径、缺口）；
- [x] 时间台账（git 提交 + evidence 目录，按日期/阶段）；
- [x] 实现报告与两条演示脚本：A 纯本地按键 + OLED，B 串口助手模拟手机蓝牙；
- [x] RTC 约慢 2.6 s/天按 LSE 容差写入已知限制，标注未校准/未解决；
- [x] 本阶段只改文档，`src/`、`tests/`、`CMakeLists.txt` 零改动。

### 阶段 K：按校准缺口修复（2026-12-01）

- [x] OLED 固定四行：行 1 模式 + 上电时间、行 2 温湿度、行 3 NTC/POT、行 4 模式状态；M3/M4 压缩到行 4；
- [x] RGB 每模式固定色：IDLE 蓝、M1 绿、M2 黄、M3 青、M4 白，TIM3 CCR 逐模式核对；
- [x] IDLE 独占现象：PA12 1 Hz 心跳 + `IDLE HB=` 计数；
- [x] 自定义 I/O 用 PA12（推挽输出，仅 IDLE 翻转，其他模式拉低）；
- [x] AHT 文档改为“先占位后出数”：0.7–1.6 s 占位、约 2.0 s 出数；
- [x] 供电输出/I2C 外扩零外接方法写清；#16 用 `I2C` 扫描闭环，#14 标未验证；
- [x] 门禁：OFF 50656/7216 B、ON 51612/7240 B、295 checks、0 ERROR / 4 WARN、glue 86 行；
- [x] Programmer CLI 2.24.0 `-v` 烧录与串口/寄存器证据：`evidence/20261201-k/`。

### 阶段 L：模型同步与 OLED 八行仪表盘（2026-12-05）

- [x] 选择性同步模型开发快照 `29fd9fca8854`；5 个实际使用文件与上游 blob 一致，`pm_osal.h` 以声明加 CM3/host 后端保持分层 0 ERROR；
- [x] CH1116 改为八行仪表盘：前三行固定模式/运行时间、温湿度、NTC/POT，后五行显示 IDLE/M1/M2/M3/M4 专属内容；
- [x] M1 四阈值、M2 五执行器、M4 时/分的选中值按约 400 ms 相位局部反白；文本与反白分离，`OLED dump` 保留真实数字；
- [x] 退役 NOW 单行抢写；M2 页面改读只读 snapshot，不复制设备控制状态；
- [x] 门禁：OFF 51644/7232 B、ON 52588/7256 B、556 checks、0 ERROR / 4 既有 WARN、glue 86 行；
- [x] ON 镜像烧录回读成功；五模式 dump、选择路径、I2C 无错误与结束 IDLE 安全电平均留档：`evidence/20261205-oled/`；
- [x] 真实面板布局、反白、标签稳定与无残影/黑屏已由用户目视确认。

### 阶段 M：FreeRTOS 实装（2026-12-05）

- [x] 原样 vendor 官方 FreeRTOS-Kernel V10.6.2（源码提交 `18ed8886fe3eed9dbe433a82cdc62ce5dc0315eb`）；只编译 CM3 所需内核文件，静态分配，无 heap/软件定时器；
- [x] OSAL 接入 1 kHz tick、BASEPRI 临界区、两个静态 UART 等待槽与 ISR 信号量唤醒；启动前等待保留非阻塞 RTOS API 路径；
- [x] input（128 words，优先级 2，5 ms）服务按键/编码器；worker（512 words，优先级 1，1 ms 让出）保留串口、传感器、OLED、模式、心跳顺序；idle 128 words；
- [x] mode 事件队列和按键计数使用短临界区；按键日志由 worker 输出；新增 69 项并发边界主机检查；
- [x] 门禁：OFF 56480/10848 B、ON 57428/10872 B、556 + 69 = 625 checks、0 ERROR / 4 既有 ISR WARN、glue 上限 86；无 `malloc/free/_sbrk`；
- [x] ON 镜像烧录回读；启动/AHT/OLED、五模式与选择复放、UART 连续命令压力、任务切换采样与结束 IDLE 安全电平均留档：`evidence/20261205-freertos/INDEX.md`；
- [x] 2026-12-06 已复验 stack high-water mark、串口分帧、300 s soak 与 OFF/ON 上板回归；压力后 worker/input 最小已观测栈余量 1576/384 B，零命令错误、溢出和 I2C 故障，结束 ON + IDLE + PB5/PB9 低：`evidence/20261206-rtos-verification/INDEX.md`；
- [ ] 更长时间调度稳定性与实时性上界未验证；本次 300 s 内 OLED 整帧最大 510 ms，只记录样本，不外推长期结论。物理输入和 OLED 视觉已在 2026-12-06 人工验收。

### 阶段 N：OLED 启动动画与冷启动恢复（2026-12-06）

- [x] 完整 init/reinit 共用方向与电荷泵序列；启动最多三次有界重试，失败后不伪造 live 成功；ON/SHOW 恢复先重发完整配置；
- [x] FreeRTOS 启动前同步显示项目名、BOOTING 与 10 格进度条，每步 200 ms，实测约 2.01 s；无新任务、图片缓存或动态内存；
- [x] 717 + 69 = 786 checks、OFF 56860/10856 B、ON 57796/10880 B、0 ERROR / 4 既有 WARN、ON 烧录回读；
- [x] 用户实测 5 次冷上电均正常，KEY1 五模式循环正常；最终 IDLE 与 PB5/PB9 低电平留档：`evidence/20261206-oled-boot/INDEX.md`；
- [x] RGB R/B 映射已修正；用户复验 M2 黄/红/绿/蓝、M1 报警红和 IDLE 蓝均正确：`evidence/20261206-rgb-map/INDEX.md`。

## 4. 验收标准（阶段 E）

- [x] OFF/ON 构建：41000/6592、41836/6616 B；
- [x] 主机单测 266 checks / 0 failure；
- [x] 分层检查 0 ERROR / 4 WARN；
- [x] OLED 四行仪表盘 200 ms 整行重写；
- [x] ADC 后台采样 + AHT20 字段进 `TEL`；
- [x] `pm_linebuf` 半帧/粘包/断包测试；
- [x] 按键与 `MODE`/`SET`/`GET` 统一入口；
- [ ] 上板与推送（进行中）。

## 5. 风险与停点

| 风险 | 影响 | 处理 |
| --- | --- | --- |
| CubeMX 6.19 F103C8 RIF 缺失 | RTC/LSE 不生成；PC13 导入报非致命错误 | `.ioc` 保留 LSE 声明；LSE 手写补；PC13 保留并记录 |
| 继承证据被误读为本树已验证 | 结论失真 | README/HARDWARE 逐项标“未在本树复验” |
| 上板资源被占用 | 烧录/串口冲突 | 先查 `coordination/resources/LOCKS.md` |
| 断电/中断 | 写入不完整 | 文件小步落盘；停点写回本文件 |

## 6. 下一步

1. 当前只验正常功能与稳定性；RTC 漂移、测距、电位器、舵机/电机等精度不列验收；
2. 3.3 V/5 V 供电输出与外扩 I2C 只在具备接线/模块条件时验证；无设备记 NA；
3. AHTS 真 repeated START、SPI/WS2812 等未实现功能不列作人工验收，先另立开发任务；
6. 新增外设先回模型仓改契约并升版本，再逐字回灌；推送按“连续两次失败即停”执行。
