# 2026-12-01 阶段 E 验证日志

环境：Windows / PowerShell 5，`arm-none-eabi-gcc 14.3.1`，CMake + Ninja，MSVC 19.51（主机单测）。

应用仓：`D:\All the work\TRAEwork\AI-STM32F1-2`。

| 项 | 命令 / 构建目录 | 结果 | 日志 |
| --- | --- | --- | --- |
| 应用 OFF 固件 | `build-off-e1`，`PM_ENABLE_SONAR=OFF` | Flash 41000 B（62.56%），RAM 6592 B（32.19%） | `off-build.log` |
| 应用 ON 固件 | `build-on-e1`，`-DPM_ENABLE_SONAR=ON` | Flash 41836 B（63.84%），RAM 6616 B（32.30%） | `on-build.log` |
| 应用主机单测 | `build-host-e1`，`--config Debug` | 266 checks，0 failure | `host-tests.log` |
| 应用分层扫描 | `check_layering.py . --glue-max-lines 86` | 0 ERROR / 4 WARN | `layering.log` |

说明：

- 4 条 WARN 与阶段 D 相同（编码器 1 条 + UART 3 条），本轮未新增；
- 新增主机断言 28 条：`pm_linebuf` 半帧、粘包、噪声过滤、空闲提交、溢出断包；
- 本轮改动：OLED 四行仪表盘（200 ms、整行重写）、ADC 200 ms 后台采样、遥测帧新增 `rh10/t10/ntc/pot`、USART2/3 共用 `pm_linebuf`、按键与 `MODE`/`SET`/`GET` 统一入口；
- 上板与串口证据见 `evidence/20261201-f/`：OpenOCD verify 烧录、banner/TIME/TEL/ADC/AHT、LSE/RTC/BKP 寄存器。
