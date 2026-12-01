# 2026-12-01 阶段 D 第一笔验证日志

环境：Windows / PowerShell 5，`arm-none-eabi-gcc 14.3.1`，CMake + Ninja，MSVC 19.51（主机单测）。

应用仓：`D:\All the work\TRAEwork\AI-STM32F1-2`；模型仓：`...\AI-STM32F1-1\2026-11-18\peripheral-model\work`。

| 项 | 命令 / 构建目录 | 结果 | 日志 |
| --- | --- | --- | --- |
| 应用 OFF 固件 | `build-off-d1`，`PM_ENABLE_SONAR=OFF` | Flash 39452 B（60.20%），RAM 6440 B（31.45%） | `off-build.log` |
| 应用 ON 固件 | `build-on-d1`，`-DPM_ENABLE_SONAR=ON` | Flash 40292 B（61.48%），RAM 6464 B（31.56%） | `on-build.log` |
| 应用主机单测 | `build-host-d1`，`--config Debug` | 238 checks，0 failure | `host-tests.log` |
| 应用分层扫描 | `check_layering.py . --glue-max-lines 86` | 0 ERROR / 4 WARN | `layering.log` |
| 模型主机单测 | 模型仓 `build-host-d1` | 772 checks，0 failure | `model-host-tests.log` |
| 模型 ARM 构建 | 模型仓 `build-arm-d1` | Flash 29156 B（44.49%），RAM 3376 B（16.48%） | `model-build.log` |
| 模型分层扫描 | `check_layering.py . --roles .arch-roles` | 0 ERROR / 20 WARN | `model-layering.log` |

说明：

- 应用 4 条 WARN 与阶段 C 相同（编码器 1 条 + UART 3 条），本轮未新增；
- 模型 20 条 WARN = 10 条 port 取组件头（新增 `pm_rtc.h`、`pm_bkp.h`）+ 10 条既有 ISR 钩子；
- 本轮改动：模型 v0.9.0 RTC/BKP/日历、应用回灌与自有端口、`cal_dev`、`mode_dev`、命令表 6 行；
- 未上板：LSE 起振、走时、复位/断电保持、串口回包原文均未验证。
