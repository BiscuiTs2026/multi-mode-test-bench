# AGENTS.md — 多模式综合实验台

本文件是本项目的规则入口。开工前按 `AGENTS.md → HARDWARE.md → PLAN.md → README.md → docs/` 的顺序读一遍。

## 1. 项目身份与事实来源

| 项 | 值 |
| --- | --- |
| 项目 | 多模式综合实验台（multi-mode-test-bench） |
| 本地工程根 | `D:\All the work\TRAEwork\AI-STM32F1-2` |
| 远端 | `https://github.com/BiscuiTs2026/multi-mode-test-bench` |
| 底座 | `stm32f103-bringup` `v1.0.0`（`91a4f49`）全树复制，四层结构保留 |
| 主控 | STM32F103C8T6，LQFP48，64 KB Flash / 20 KB RAM |
| CubeMX | 6.19.0，工程文件 `cubemx/multi_mode_test_bench.ioc` |

事实优先级：

1. 引脚、时钟、外设配置以 `cubemx/multi_mode_test_bench.ioc` 与 `HARDWARE.md` 为准；
2. 固件实际行为以手写平台层 `platform/stm32f103/` 和端口层 `src/port/stm32f1/` 为准；
3. CubeMX 生成物 `cubemx/generated/` **只作参考**，不得覆盖手写平台层，也不进固件验证表；
4. 继承自 `v1.0.0` 的上板证据一律视为“未在本树复验”，只有本树实跑并留下日志的结论才算“已实测”。

## 2. 四层架构（检查器口径）

依赖方向：APP → components → OSAL → BSP。

| 目录 | 角色 | 允许依赖 |
| --- | --- | --- |
| `src/app/main.c`、`src/app/app_runtime.c` | glue | 初始化顺序、input/worker 任务与钩子绑定；`main.c` 行数闸门 86，只降不升 |
| `src/app/app_wiring.c` | app | 命令表与命令适配器 |
| `src/components/` | components | 器件/业务组件，不直接碰 HAL |
| `src/core/` | components | 与硬件无关的模型，可在主机编译 |
| `src/osal/` | osal | 时基、临界区、FreeRTOS 任务启动与 UART 等待/唤醒 |
| `src/port/stm32f1/`、`platform/stm32f103/` | bsp | HAL、引脚表、启动/链接、板级初始化 |
| `include/pm/` | common | 纯类型、常量、原型；任何层可包含 |
| `third_party/` | 厂商/内核底座 | 不反调上层；检查器 `ignore`；FreeRTOS API 仅由 OSAL 调用 |

边界：

- 上层只 include `include/pm/`；
- 芯片厂商类型、寄存器、引脚宏只能出现在 bsp；FreeRTOS 类型与 API 只能出现在 OSAL；
- 回调/钩子只在任务上下文执行，ISR 只做入队、置标志或 OSAL 唤醒；
- 发现真实越层，先下沉或改契约，不加 `arch-allow` 掩盖。

## 3. 版本锁与继承关系

| 组件 | 版本 / 提交 | 说明 |
| --- | --- | --- |
| 分层检查器 | 3.4.1 / `d62c226` | `tools/CHECKER.lock` 三项自校验 |
| RTOS 内核 | FreeRTOS-Kernel V10.6.2 / `18ed8886fe3eed9dbe433a82cdc62ce5dc0315eb` | 官方源码原样 vendor；1 kHz，input/worker/idle 静态分配，无 heap；实测证据 `evidence/20261205-freertos/` |
| 外设模型 | 开发快照 `29fd9fca8854`（2026-12-05） | 选择性同步本树使用的 `pm_config`、事件、定时器、UART 与 OSAL 等待；5 个同步文件按上游 blob 核对一致，`pm_osal.h` 保留分层适配；v0.10.0 的 ADC 与 v0.9.0 的 RTC/BKP/日历继续继承 |
| 板块底座 | `v1.0.0` / `91a4f49` | 只作来源说明；本树未重新上板 |

升级检查器或模型：先回上游仓取原文/发布版，再改锁文件与 changelog，最后重跑基线；禁止在新项目里拷私有分支或局部改检查器。

## 4. 构建、测试、检查（本机 Windows / PowerShell）

工具链：`arm-none-eabi-gcc` 14.3.1、CMake ≥ 3.20、Ninja；默认从 STM32Cube bundle 取，未进 PATH 时用绝对路径。

```powershell
# 交叉编译（默认 PM_ENABLE_SONAR=OFF）
cmake -S . -B build-arm -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-gcc-toolchain.cmake
cmake --build build-arm

# 完整特性版（ON，用于记录体积）
cmake -S . -B build-full -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-gcc-toolchain.cmake -DPM_ENABLE_SONAR=ON
cmake --build build-full

# 主机单测
cmake -S tests/host -B build-host
cmake --build build-host --config Debug
.\build-host\Debug\pm_host_tests.exe

# 分层检查
python tools/check_layering.py --version --lock tools/CHECKER.lock
python tools/check_layering.py . --glue-max-lines 86
```

规则：

- 一任务一构建目录：`build-<task-id>`，不共用 `build-arm`；
- 数字只从本次构建产物/本次实测输出取；引用旧数据必须写“转述 + 日期”；
- 静态检查 ERROR 必须为 0；WARN 允许但必须解释；行数闸门只降不升；
- 结论只写“已实测（证据路径）”或“未验证”。

## 5. CubeMX 与 .ioc 规则

- `.ioc` 是时钟、外设、引脚的配置来源，但**不是固件行为的唯一来源**；
- 生成物在 `cubemx/generated/`，只用于逐项 diff；合并时必须保留手写平台层；
- CubeMX 6.19 的 F103C8 数据库有 RIF 虚拟引脚缺失问题：
  - PC13 配 GPIO 会产生一条非致命 `VP_RIF_VS_RIF1` 导入错误，PC13 GPIO 仍生成；
  - RTC 无法实例化，因此生成的 `SystemClock_Config` 不包含 LSE；
  - **LSE 32.768 kHz 由手写平台层负责使能**，不得因为生成物没有就删掉 `.ioc` 的 LSE 声明；
- 生成物不进入固件验证表；验证表只登记本树实际编译/运行/上板结果。

## 6. 协作与记录

- 开工前在 `coordination/tasks/` 建卡，写目标、可动/不可动路径、依赖、验收；
- 只登记物理独占资源（ST-Link、串口、CubeMX/工具链安装）到 `coordination/resources/LOCKS.md`，收工删自己那行；
- 决策只追加，编号从 `0001` 起，不改旧记录；推翻时新开一条并引用旧编号；
- 提交信息：`task(<task-id>): <动作>`；基线提交可用 `baseline: ...`；
- 信息只认仓库文件和提交，对话里说过的结论不算数；
- 推送：先本地 `git push`，连续两次失败即停，不无限重试；远端以 blob/tree 内容核对为准。

## 7. 边界与停止条件

- `handover-package/` 是上一个项目的只读交付包，不修改、不据此覆盖本树事实；
- `third_party/` 原样分发，不改；
- `cubemx/generated/` 只由 CubeMX 重新生成，不手改；
- 不删除他人的任务卡、证据、决策；
- 遇到工具/数据库阻塞（如 RTC/LSE 生成）先记录现象、影响和绕法，不伪造“已验证”；
- 中断时把停点、已完成、未完成、下一步写进 `PLAN.md` 或任务卡，再结束。

## 8. 验证纪律（2026-12-01 追加）

- **蜂鸣器默认静音**：上电只进入 `IDLE`，不得长鸣；只有进入 `M1` 且阈值超限时才由报警联动驱动。
- **测试限时单响**：任何蜂鸣器测试只允许短促单响，最长 500 ms；测完立即关闭，不得让蜂鸣器在无人看管时持续响。
- **推荐关断顺序**：先 `MODE 0` 退出 M1（`env_mon_exit()` 同时关继电器、蜂鸣器、RGB），或先恢复触发阈值（如 `SET temp 300`）让告警解除；再发 `PWM buz off`。只发 `PWM buz off` 时，若 M1 仍处于告警，200 ms 后的联动会把蜂鸣器重新打开。
- **关断核对**：串口回 `PWM buz off ok` 或 `MODE enter=IDLE`；`GPIOB ODR` 的 PB9 连续多次读为低（本板 `0x0000F810`），不再在 `F810/FA10` 间翻转。
- 报警联动测试建议一次只做一个 500 ms 窗口：`MODE 1` → `SET temp 100` → 立即读 `TEL`/`RELAY stat`/`RGB stat` → `MODE 0`；不要离开现场。
