# OLED 黑屏诊断（2026-12-06）

## 结论

- 初态：COM11 可打开，但 PING/I2C/OLED dump 均无回应，复位也无 banner。
- 板上 Flash 向量与当前 FreeRTOS ON 镜像不一致，确认原运行程序不是已验证镜像；原固件来源与烧入时间未确认。
- 烧回 `build-20261205-freertos-on/pm_f103_demo.hex` 后，串口、I2C 和 OLED 写入恢复。
- 用户目视确认 `OLED test` 为黑白相间格子，证明真实面板、供电、排线和 I2C 可显示；黑屏不是 OLED 硬件损坏。
- 已恢复 IDLE 八行 live；无业务代码修改。

## 证据

| 文件 | 内容 |
| --- | --- |
| `serial-observe.log` | 初态所有命令无回应 |
| `serial-reset.log` | 复位后 4 s 仍无 banner |
| `swd-read.log` | SWD 正常，目标 3.28 V |
| `rtos-current.log` | 原程序下 FreeRTOS 符号地址不含合法运行值 |
| `flash-vectors.log` | 原 Flash 向量与当前 ON 镜像不一致 |
| `flash-current-on.log` | 烧回 57428 B ON 镜像，`Download verified successfully` |
| `serial-after-reflash.log` | PONG、I2C 0x70/0x7A、八行 dump、OLED test ms=103、af/berr/to=0 |
| `serial-recover.log` | `MODE 0`、显示开启、live 200 ms、八行 IDLE、整帧 104 ms |
| `safe-idle.log` | GPIOB ODR=`0x0000F810`，PB5/PB9 均低 |

OLED 八行页面的美观、400 ms 局部反白和长期无残影仍需继续人工验收。
