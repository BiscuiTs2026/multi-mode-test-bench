# FreeRTOS 运行复验证据（2026-12-06）

任务卡：`coordination/tasks/20261206-rtos-verification.md`。测试对象为应用提交 `5fe4395` 对应固件；本轮未改业务源码，只补充测试脚本、证据与文档。验收只看正常功能和短时稳定性，不验 RTC 漂移、测距、电位器、舵机或电机等精度。

## 结果总表

| 项目 | 结果 | 证据 |
| --- | --- | --- |
| 模型来源核对 | 通过 | 远程 `main=29fd9fca885429781692e9b5c94a839d1be98b03`；五个同步文件与上游 blob 一致。本次使用上游已有优化，没有新建或推送模型仓提交；`pm_osal.h` 为应用侧有意适配。见 `model-sync.log` |
| 任务与栈地址 | 通过 | ON ELF 中 worker 栈 `0x200019B0` / 2048 B，input 栈 `0x200021B0` / 512 B；hotplug 同次读取的 TCB 名称和栈基址相符。见 `rtos-symbols.log`、`stacks-hotplug.log` |
| 栈余量 | 通过 | 300 s 压力后 worker 最小已观测余量 1576 B、最大已观测使用 472 B；input 余量 384 B、最大已观测使用 128 B，未见栈溢出。见 `stacks-after-soak.log`、`stack-watermark.log`、`stack-after-summary.log` |
| 串口分帧 | 通过 | 50 ms 与 20 ms 碎片均能组成命令；一次写入两条 PING 均回应；200 字节超长行明确 `CMD drop=overflow` 后 PING 恢复；无换行的 `MODE 2` 在 100 ms 空闲后执行。结束回 IDLE。见 `serial-framing.ps1`、`serial-framing.log` |
| 300 s 压力运行 | 通过（短时） | 实际窗口 301528 ms；完整原始日志离线统计为 61 个 PONG、40 份 HELP、27 个 `MODE ok`，命令错误、overflow、I2C 故障均为 0；最后仍发现 `0x70,0x7A`。见 `soak.log`、`soak-summary.log` |
| OLED 压力期间刷新 | 通过（不设实时性上界） | 1481 个整帧样本，最小 104 ms、最大 510 ms；1442 帧为 104 ms，所有样本 `af=0 berr=0 to=0`。见 `soak.log`、`soak-summary.log` |
| OFF 上板回归 | 通过 | 56876 B HEX 烧录回读成功；PING/STAT/I2C、M1～M4、TIME 和 OLED dump 正常，`DIST err=disabled` 符合关闭超声的配置；结束 IDLE。见 `flash-off.log`、`commands-off.txt`、`off-serial.log` |
| ON 恢复与安全态 | 通过 | 57812 B HEX 烧录回读成功；PING、DIST、I2C、OLED 与 IDLE 正常。最终 hotplug 读 `GPIOB ODR=0x0000F810`，PB5/PB9 均为低，继电器与蜂鸣器关闭。见 `flash-on-restore.log`、`on-restore-serial.log`、`final-gpiob-odr.log` |

## 判读说明

- 栈扫描采用 SWD hotplug 单次连接，从静态栈底找第一个非 `0xA5A5A5A5` 字；`high_water = first_non_fill - stack_base`，`max_used = stack_size - high_water`。这里报告的是本次运行已观测值，不是最坏情况证明。
- `soak-summary.log` 以完整原始日志离线统计为准。`soak.ps1` 尾部的在线 PONG/HELP 计数会受串口读块边界影响；首版 `max_oled_ms` 的 PowerShell 子作用域问题也已修正，原始串口日志不受影响。
- 300 s soak 不等于长期稳定性证明；OLED 最大 510 ms 只描述本次样本，不据此宣称实时性上界。
- 3.3 V/5 V 供电输出和外扩 I2C 需要额外接线或模块，本轮记 NA；SPI/WS2812 等未实现功能不列验收。
