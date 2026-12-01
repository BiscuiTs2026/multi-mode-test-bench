# PLAN.md — 多模式综合实验台

更新时间：2026-12-01。状态只写“已实测 / 未验证 / 未开始”。

## 1. 项目目标

在 `stm32f103-bringup v1.0.0` 的四层底座上，做一个可演示、可复现的“多模式综合实验台”；同时把 `firmware-four-layer-architecture` 与 `stm32-peripheral-model` 的规则在真实工程里再实践一遍。

本轮只做规矩与基线，不写业务代码，不推远端。

## 2. 当前状态

| 项 | 状态 | 证据 |
| --- | --- | --- |
| 底座复制 | 完成 | `stm32f103-bringup v1.0.0`（`91a4f49`）457 个跟踪文件，四层结构保留 |
| CubeMX `.ioc` | 完成 | `cubemx/multi_mode_test_bench.ioc`；两轮重载/重生成，应用文件哈希一致 |
| CubeMX 生成参考 | 完成 | `cubemx/generated/multi_mode_test_bench/`（Src/Inc、CMake、启动/链接；Drivers 已剔除） |
| 交叉编译（默认 OFF） | 已实测 | Flash 39452 B / 60.20%，RAM 6440 B / 31.45%（`evidence/20261201-d/off-build.log`） |
| 完整特性版（ON） | 已实测 | Flash 40292 B / 61.48%，RAM 6464 B / 31.56%（`evidence/20261201-d/on-build.log`） |
| 主机单测 | 已实测 | 238 checks，0 failure（`evidence/20261201-d/host-tests.log`） |
| 分层检查 | 已实测 | 3.4.1，0 ERROR / 4 WARN（`evidence/20261201-d/layering.log`） |
| 模型仓升级 | 已实测（模型仓本地） | `v0.9.0` / `9b9856b`（+ RSF 修正）；主机 772 checks、0 ERROR / 20 WARN、FLASH 29156 B（`evidence/20261201-d/model-*.log`） |
| RTC/BKP 闭环 | 已实测（主机） | `pm_rtc`/`pm_bkp`/`pm_time` 回灌；`TIME`/`TIMESET`/`PARAM` 命令；LSE 日历与启动计数未上板 |
| 模式层骨架 | 已实测（主机/编译） | `mode_dev` OnEnter/OnEvent/Tick/OnExit、统一 `mode_dev_post()`、`TEL` 帧；未上板 |
| 业务模式 | 未开始 | 当前只有 IDLE/RUN 两个空壳模式 |
| CubeMX 生成物与平台层 diff | 完成 | `cubemx/PLATFORM-DIFF.md`；只吸收 LSE，其余保留手写 |
| LSE 手写使能 | 完成 | `platform/stm32f103/pm_platform.c` 在 72 MHz 后单独开 LSE，失败不回退 |
| 固件 banner 身份 | 完成 | `src/app/main.c` 改为 `multi-mode-test-bench` |
| 继承证据标注 | 完成 | README 顶部总口径 + 交叉编译/单测/尺寸逐项标注 |
| git 基线提交 | 完成 | `d64d90e`（本地 main；远端已配置，未推送） |
| 业务模式 | 未开始 | 题目细化后另立任务卡 |
| 远端推送 | 未开始 | 用户明确本轮不推 |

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
- [ ] 用真实题目替换 IDLE/RUN 空壳，新增业务组件时继续走 `pm_*` 契约。

题目要求确定后，在 `src/components/` 与 `src/app/app_wiring.c` 增加模式；
每模式一条命令/一个状态机，不把业务塞回 `main.c`；新外设优先走 `pm_*` 契约，契约不够先回模型仓改，再升版本。

### 阶段 E：验证与发布（未开始）

- 上板清单：时钟、串口、I2C、ADC、PWM、输入、继电器、超声、OLED；
- 证据按 `evidence/` 目录登记，人工验收写清方式；
- 全特性构建体积、单测、检查器三项留日志；
- 推送远端；连续两次失败即停。

## 4. 验收标准（阶段 D 第一笔）

- [x] 模型仓 v0.9.0：772 checks / 0 failure，0 ERROR / 20 WARN，FLASH 29128 B；
- [x] 应用仓逐字回灌 RTC/BKP/日历，port 为自有实现；
- [x] `TIME` / `TIMESET` / `PARAM` / `MODE` / `TEL` / `EVENT` 进入命令表；
- [x] 模式层骨架与统一事件入口落地；
- [x] OFF/ON 构建、238 项主机单测、0 ERROR / 4 WARN；
- [ ] LSE 与备份域上板验证（未验证）。

## 5. 风险与停点

| 风险 | 影响 | 处理 |
| --- | --- | --- |
| CubeMX 6.19 F103C8 RIF 缺失 | RTC/LSE 不生成；PC13 导入报非致命错误 | `.ioc` 保留 LSE 声明；LSE 手写补；PC13 保留并记录 |
| 继承证据被误读为本树已验证 | 结论失真 | README/HARDWARE 逐项标“未在本树复验” |
| 上板资源被占用 | 烧录/串口冲突 | 先查 `coordination/resources/LOCKS.md` |
| 断电/中断 | 写入不完整 | 文件小步落盘；停点写回本文件 |

## 6. 下一步

1. 上板验证 LSE 起振、`TIME` 走时、复位后计数保持、`PARAM` 掉电保持；
2. 题目细化后替换 IDLE/RUN 空壳，业务只加在 `src/components/`；
3. 新增外设先回模型仓改契约并升版本，再逐字回灌。本轮未推送远端。
