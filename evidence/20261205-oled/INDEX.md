# OLED 八行仪表盘证据索引（2026-12-05）

任务卡：`coordination/tasks/20261205-oled-gui.md`
应用基线：`8519f80`；模型开发快照：`29fd9fca885429781692e9b5c94a839d1be98b03`。本任务未提交、未推送。

## 模型同步

只同步本树实际使用的契约/core/common，并补裸机 OSAL 等待后端；未覆盖手写 `platform/`、`src/port/`。

| 本地文件 | 上游 blob | 本地 `git hash-object` 结果 |
| --- | --- | --- |
| `include/pm/pm_config.h` | `231714e3df4d24b43df8a511fe36565b4783b4c0` | 一致 |
| `include/pm/pm_event.h` | `e6aed818981d0de0206d51bca4acb0888b2c38e4` | 一致 |
| `include/pm/pm_timer.h` | `6ad0f19fba43e657f604694b89be623163d1420f` | 一致 |
| `src/common/pm_timer.c` | `7bb003d068f62224923ee75e7dd9d8a600331946` | 一致 |
| `src/core/pm_uart.c` | `bc332a337415fc71bab30fead0c073948cf2a214` | 一致 |
| `include/pm/pm_osal.h` | 上游 `5bc84e74e1ba3945c1007b05c16b98b1910121b2` | 本地 `20303f9b134afc1182484c58317e7805cf72fed7`；有意保留声明式适配，避免 common 内联调用 OSAL；实现位于 CM3/host 后端 |

`include/pm/pm_port.h` 未改；上游新增 SPI/I2C 契约不属于本树当前使用范围。

## 构建与静态门禁

| 项 | 本次结果 | 文件 |
| --- | --- | --- |
| OFF 构建 | text/data/bss = 51168/476/6756；Flash 51644 B，RAM 7232 B；BIN 51644 B | `build-off.log`、`size.log`、`build-20261205-oled-off/` |
| ON 构建 | text/data/bss = 52112/476/6780；Flash 52588 B，RAM 7256 B；BIN 52588 B | `build-on.log`、`size.log`、`build-20261205-oled-on/` |
| 主机单测 | 556 checks / 0 failure | `host-build.log`、`host-tests.log` |
| 分层检查 | checker 3.4.1 锁通过；0 ERROR / 4 既有 ISR WARN；glue 86 行 | `layering.log` |
| 动态分配符号 | `nm` 未匹配 `malloc` / `free` / `_sbrk` | `dynamic-symbols.log` |

`build-off.log`、`build-on.log` 是最终增量复跑，均为 `ninja: no work to do`；尺寸直接取本次 `size` 与 BIN 产物。

## 烧录与串口

| 文件 | 内容 |
| --- | --- |
| `flash.log` | ON HEX 52588 B；CLI 2.24.0 回读 `Download verified successfully`，随后软件复位；目标电压 3.28 V |
| `serial-boot.log` | 启动 banner、AHT 占位到约 2 s 出数、IDLE 八行文本；整帧 98–99 ms，`af=0 berr=0 to=0` |
| `serial-modes.log` | IDLE/M1/M2/M3/M4 八行 dump；M1 四阈值、M2 五执行器、M4 时/分选择由 `EVENT 1 257` 复放；结束回 `MODE enter=IDLE` |
| `commands.txt` | 可复放命令序列 |
| `safe-idle.log` | 正确读取 `GPIOB ODR` 地址 `0x40010C0C`，连续三次均为 `0x00000010`，PB5/PB9 均为低 |

OLED 文本始终保留真实数字；选中字符的局部反白与 400 ms 相位由真实驱动页字节主机测试覆盖。本阶段没有压低 M1 阈值，没有主动触发继电器或蜂鸣器，也没有修改 RTC 数值。

## 未闭环

- **真实面板待目视**：八行布局美感、反白闪烁观感、标签稳定、无残影/黑屏尚未由人眼或视频确认；dump 和页字节测试不能替代视觉验收。
- 物理按键/旋钮本轮未人工操作，选择路径使用统一 `EVENT` 入口复放。
