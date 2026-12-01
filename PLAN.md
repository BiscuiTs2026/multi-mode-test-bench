# PLAN.md — 多模式综合实验台

更新时间：2026-11-30。状态只写“已实测 / 未验证 / 未开始”。

## 1. 项目目标

在 `stm32f103-bringup v1.0.0` 的四层底座上，做一个可演示、可复现的“多模式综合实验台”；同时把 `firmware-four-layer-architecture` 与 `stm32-peripheral-model` 的规则在真实工程里再实践一遍。

本轮只做规矩与基线，不写业务代码，不推远端。

## 2. 当前状态

| 项 | 状态 | 证据 |
| --- | --- | --- |
| 底座复制 | 完成 | `stm32f103-bringup v1.0.0`（`91a4f49`）457 个跟踪文件，四层结构保留 |
| CubeMX `.ioc` | 完成 | `cubemx/multi_mode_test_bench.ioc`；两轮重载/重生成，应用文件哈希一致 |
| CubeMX 生成参考 | 完成 | `cubemx/generated/multi_mode_test_bench/`（Src/Inc、CMake、启动/链接；Drivers 已剔除） |
| 交叉编译（默认 OFF） | 已实测 | Flash 35164 B / 53.66%，RAM 6024 B / 29.41%（`evidence/20261201/off-build.log`） |
| 主机单测 | 已实测 | 175 checks，0 failure（`evidence/20261201/host-tests.log`） |
| 分层检查 | 已实测 | 3.4.1，0 ERROR / 4 WARN（`evidence/20261201/layering.log`） |
| 完整特性版（ON） | 已实测 | Flash 36000 B / 54.93%，RAM 6048 B / 29.53%（`evidence/20261201/on-build.log`） |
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

### 阶段 D：多模式业务（未开始）

- 题目要求确定后，在 `src/components/` 与 `src/app/app_wiring.c` 增加模式；
- 每模式一条命令/一个状态机，不把业务塞回 `main.c`；
- 新外设优先走 `pm_*` 契约；契约不够先回模型仓改，再升版本。

### 阶段 E：验证与发布（未开始）

- 上板清单：时钟、串口、I2C、ADC、PWM、输入、继电器、超声、OLED；
- 证据按 `evidence/` 目录登记，人工验收写清方式；
- 全特性构建体积、单测、检查器三项留日志；
- 推送远端；连续两次失败即停。

## 4. 验收标准（本轮）

- [x] `.ioc` 存在且可被 CubeMX 6.19 重载/重生成；
- [x] 默认构建通过（35164 B，较上游 35132 B 的增量来自 LSE 与 banner，已记录）；
- [x] 主机单测 175 checks / 0 failure；
- [x] 分层检查 0 ERROR / 4 WARN；
- [x] `AGENTS.md`、`HARDWARE.md`、`PLAN.md` 落盘；
- [x] README 身份与继承证据标注完成；
- [x] git 基线提交完成；
- [x] 决策 0001 / 0002、首张任务卡、资源表完成。

## 5. 风险与停点

| 风险 | 影响 | 处理 |
| --- | --- | --- |
| CubeMX 6.19 F103C8 RIF 缺失 | RTC/LSE 不生成；PC13 导入报非致命错误 | `.ioc` 保留 LSE 声明；LSE 手写补；PC13 保留并记录 |
| 继承证据被误读为本树已验证 | 结论失真 | README/HARDWARE 逐项标“未在本树复验” |
| 上板资源被占用 | 烧录/串口冲突 | 先查 `coordination/resources/LOCKS.md` |
| 断电/中断 | 写入不完整 | 文件小步落盘；停点写回本文件 |

## 6. 下一步

1. 完成本轮剩余项并提交；
2. 下一轮从阶段 C 开始，先 diff，不直接覆盖；
3. 业务模式等题目细化后另开任务卡。
