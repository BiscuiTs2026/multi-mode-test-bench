# 2026-12-01 本树验证日志

环境：Windows / PowerShell 5，`arm-none-eabi-gcc 14.3.1`，CMake + Ninja，MSVC 19.51（主机单测）。

| 项 | 命令 / 构建目录 | 结果 | 日志 |
| --- | --- | --- | --- |
| OFFSET 固件 | `build-20261201-off`，`PM_ENABLE_SONAR=OFF` | Flash 35164 B（53.66%），RAM 6024 B（29.41%） | `off-build.log` |
| ON 固件 | `build-20261201-on`，`-DPM_ENABLE_SONAR=ON` | Flash 36000 B（54.93%），RAM 6048 B（29.53%） | `on-build.log` |
| 主机单测 | `build-20261201-host`，`--config Debug` | 175 checks，0 failure | `host-tests.log` |
| 检查器版本 | `python tools/check_layering.py --version --lock tools/CHECKER.lock` | 3.4.1，`d62c226`，锁一致 | `layering-version.log` |
| 分层扫描 | `python tools/check_layering.py . --glue-max-lines 86` | 0 ERROR / 4 WARN | `layering.log` |

说明：

- 4 条 WARN 均为既有 ISR 钩子命名提示（编码器 1 条 + UART 3 条），不是本轮新增；
- `cubemx/generated/` 已在 `.arch-roles` 加入 ignore，避免生成物被误判为第二个固件入口；
- 本轮改动：LSE 手写使能、banner 身份、`motor_dev.h` 注释警告、`.arch-roles` ignore；其余数字与继承证据口径见 `README.md`、`PLAN.md`。
