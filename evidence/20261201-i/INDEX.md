# 阶段 I 证据（M4 万年历）

日期：2026-12-01
镜像：`build-i-on/pm_f103_demo.hex`（`PM_ENABLE_SONAR=ON`，50.652 KB / 51868 B）
烧录：`C:\Users\CHForeve\AppData\Local\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe -c port=SWD -w build-i-on\pm_f103_demo.hex -v -rst`
（2.24.0，绝对路径；`flash-verify.log` 回 `Download verified successfully`、`MCU Reset`）

## 门禁

| 项 | 命令 | 日志 | 结果 |
| --- | --- | --- | --- |
| OFF 构建 | `cmake -B build-i-off ...` + `cmake --build` | `configure-off.log` + `build-off.log` | FLASH **50916 B（77.69%）**，RAM **7184 B（35.08%）**；`text=50440 data=476 bss=6716` |
| ON 构建 | `-DPM_ENABLE_SONAR=ON`（`build-i-on`） | `configure-on.log` + `build-on.log` | FLASH **51868 B（79.14%）**，RAM **7208 B（35.20%）**；`text=51392 data=476 bss=6740` |
| 主机单测 | `build-i-host\Debug\pm_host_tests.exe` | `host-tests.log` | **295 checks, 0 failure(s)**（新增 9 项闰年/星期断言） |
| 分层检查 | `python tools/check_layering.py . --glue-max-lines 86` | `layering.log` | **0 ERROR / 4 WARN**；4 条均为既有 UART/EXTI ISR 钩子 WARN，`main.c` 未超 86 行闸门 |

## 串口（COM11，115200 8N1）

| 日志 | 内容 |
| --- | --- |
| `serial-m4.log` | `MODE 4` → `MODE enter=M4`；`TIME y=2026 mo=12 d=1 h=12 mi=37 s=26 wd=1 epoch=849443846`；`OLED L0=MODE=M4 UP=15S`、`L1=DATE=2026-12-01`、`L2=TIME=12:37:26 TUE`、`L3=RTC=OK SEL=H B=15` |
| 同上 | `EVENT 3 1` 后 `TIME ... h=13 mi=37`；`EVENT 1 257`（KEY2）后 `EVENT 3 2`，`TIME ... h=13 mi=39`，`OLED L3=... SEL=M` |
| 同上 | `TIMESET 849443696` → `TIMESET ok`；`TIME y=2026 mo=12 d=1 h=12 mi=34 s=56 wd=1`；再 `EVENT 3 1` → `12:35:57`；`OLED L1=DATE=2026-12-01`、`L2=TIME=12:35:58 TUE`、`L3=RTC=OK SEL=M B=15` |
| 同上 | `MODE 0` → `MODE exit=M4`、`MODE enter=IDLE` |
| `commands-m4.txt` / `serial-run.ps1` | 可复放命令序列与串口脚本；脚本可能以 exit -1（读超时）结束，命令与回包已落盘 |

关键原始行：

```
MODE enter=M4
TIME y=2026 mo=12 d=1 h=12 mi=37 s=26 wd=1 epoch=849443846 up_ms=15200 boot=15
OLED L1=DATE=2026-12-01
OLED L2=TIME=12:37:26 TUE
OLED L3=RTC=OK SEL=H B=15
TIME y=2026 mo=12 d=1 h=12 mi=34 s=56 wd=1 epoch=849443696
TIME y=2026 mo=12 d=1 h=12 mi=35 s=57 wd=1 epoch=849443757
```

## 寄存器/内存回读（Programmer CLI 2.24.0，`mode=hotplug`）

- `RCC_BDCR = 0x00008103`：LSEON=1、LSERDY=1、RTCSEL=LSE、RTCEN=1（`reg-rtc-bdcr.log`）；
- `RTC PRLL = 0x00008000`（复位值，未重写；RTC 此前已运行，port 只在冷启动写 32767）；
- `RTC CNTL = 0x00007BDD`，3 s 后 `0x00007BE0`（+3，1 Hz 计数），`RTC CNTH = 0x000032A1`，与串口 epoch 一致（`reg-rtc.log`）。

## 未验证 / 限制

- 物理 KEY2 与编码器旋钮未由人操作；M4 改时改分用 `EVENT 1 257` / `EVENT 3` 复放同一入口。
- `PRLL=0x8000` 使分频为 32769，长期走时约慢 2.6 s/天；本阶段不改 RTC port，精度与 VBAT 保持未验证。
- M4 未做跨日、跨月、跨年与闰日现场翻转；闰年/星期只由主机单测覆盖。
- OLED 行宽 21 字符，日期/时间已按两位补零；面板像素未拍照目视。
- 蜂鸣器本阶段未驱动，默认静音与 ≤500 ms 规则未改变。
