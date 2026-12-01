# 阶段 H 证据（M2 执行器实验室 + M3 感知）

日期：2026-12-01
镜像：`build-h-on/pm_f103_demo.hex`（`PM_ENABLE_SONAR=ON`，49.660 KB / 50852 B）
烧录：`C:\Users\CHForeve\AppData\Local\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe -c port=SWD -w build-h-on\pm_f103_demo.hex -v -rst`
（2.24.0，绝对路径；`flash-verify.log` 回 `Download verified successfully`、`MCU Reset`）

## 门禁

| 项 | 命令 | 日志 | 结果 |
| --- | --- | --- | --- |
| OFF 构建 | `cmake -B build-h-off ...` + `cmake --build` | `configure-off.log` + `build-off.log` | FLASH **49900 B（76.14%）**，RAM **7184 B（35.08%）**；`text=49424 data=476 bss=6716` |
| ON 构建 | `-DPM_ENABLE_SONAR=ON`（`build-h-on`） | `configure-on.log` + `build-on.log` | FLASH **50852 B（77.59%）**，RAM **7208 B（35.20%）**；`text=50376 data=476 bss=6740` |
| 主机单测 | `build-host\Debug\pm_host_tests.exe` | `host-tests.log` | **286 checks, 0 failure(s)**（新增 10 项 `pm_m2_math`） |
| 分层检查 | `python tools/check_layering.py . --glue-max-lines 86` | `layering.log` | **0 ERROR / 4 WARN**；4 条均为既有 UART/EXTI ISR 钩子 WARN，`main.c` 未超 86 行闸门 |

## 串口（COM11，115200 8N1）

| 日志 | 内容 |
| --- | --- |
| `serial-m2.log` | `MODE 2` → `MODE enter=M2`；`M2` 回 `M2 stat sv=900 mo=stop:0 rgb=0,0,0 rly=0 buz=0 sel=S`；`M2 SERVO 45` → `sv=450`；`M2 MOTOR FWD 30` → `mo=fwd:30`；`M2 RGB 100 0 0` → `rgb=100,0,0`；`M2 RELAY ON` → `rly=1`；`M2 BUZ 100` 回 `buz=1`，随后 `M2` 回 `buz=0` |
| `serial-m2-local2.log` | `EVENT 1 257`（KEY2）选中 M，`EVENT 3 2` 调速，`EVENT 4 1`（编码器按键）换向；继续选择 C/R/B 并执行换色、继电器翻转、短响 |
| `serial-m3.log` | `MODE 3` → `MODE enter=M3`；`M3` 回 `M3 stat dist=987 trk=0 enc=0`；`TEL` 帧含 `dist=987 trk=0 enc=0` |
| `serial-oled-m2-m3.log` | M2 行 3 `OLED L3=M2 S45 M30 R1 C1`；M3 行 1 `DIST=36.3cm`、行 2 `TRK=0 ENC=0`、行 3 `M3 D=36.3 T=0 E=0` |
| `serial-safe-check.log` | 退出后 `MOTOR stat dir=stop duty=0% ... ccr1=0 ccr2=0`、`PWM stat servo=90.0c ... buz=off`、`RELAY stat pb5=0`、`RGB 0 0 0` |
| `serial-final-smoke.log` | M2→M3→IDLE 全流程；`M2 stat sv=450 mo=fwd:20 rgb=0,100,0 rly=1 buz=0`；`OLED L3=M2 S45 M20 R1 C2`；`M3 stat dist=368 trk=0 enc=0` |
| `commands-*.txt` / `serial-run.ps1` | 可复放的命令序列与串口脚本；脚本可能以 exit -1（读超时）结束，命令与回包已落盘 |

关键原始行：

```
MODE enter=M2
M2 stat sv=900 mo=stop:0 rgb=0,0,0 rly=0 buz=0 sel=S
M2 stat sv=450 mo=fwd:30 rgb=100,0,0 rly=1 buz=0 sel=S
M2 stat sv=900 mo=stop:0 rgb=0,100,0 rly=0 buz=1 sel=S
M2 stat sv=900 mo=stop:0 rgb=0,100,0 rly=0 buz=0 sel=S
MODE enter=M3
M3 stat dist=987 trk=0 enc=0
TEL ... mode=3 name=M3 ... dist=987 trk=0 enc=0
```

## 寄存器/内存回读（Programmer CLI 2.24.0）

M2 激活态：

- `TIM2 CCR1/CCR2 = 0x00000438 / 0`（30% → 1080，ARR=3599），`reg-tim2.log`；
- `TIM3 CCR1/CCR2/CCR3 = 0x00008CA0 / 0 / 0`（红 100%，ARR=35999），`reg-tim3.log`；
- `TIM4 CCR3 = 0x00000CC8`（45° → 1000 µs；`PWM dbg` 确认 PSC=0x15、ARR=0xFFAD），`reg-tim4.log`；
- `GPIOB ODR = 0x0000F830`：bit5=1（继电器 PB5 吸合）、bit9=0（蜂鸣器已停），`reg-gpiob-on.log`。

退出 M2 / IDLE 安全态：

- `TIM2 CCR1/CCR2 = 0 / 0`（`reg-tim2-safe.log`）；
- `TIM3 CCR1/CCR2/CCR3 = 0 / 0 / 0`（`reg-tim3-safe.log`）；
- `TIM4 CCR3 = 0x0000132D`（90° → 1500 µs，`reg-tim4-safe.log`）；
- `GPIOB ODR = 0x0000F810`：PB5=0、PB9=0（`reg-gpiob-safe.log`）。

## 蜂鸣器短响

- `M2 BUZ 100` 执行后立即读 `M2` 为 `buz=1`；下一次读取已 `buz=0`（`serial-m2.log`）。
- 固件在 `m2_dev_tick()` 到期自动关闭短响，并对非 M2 短响设置的连续音强制关闭；`M2 BUZ` 参数上限 500 ms，超过直接拒绝。
- 进入/退出 M2 调用 `safe_outputs()`，蜂鸣器、继电器、RGB、电机、舵机全部回安全态。

## 未验证 / 限制

- 电机是否真实转动、转向与转速；舵机机械角度与回中；LED 实际颜色/亮度；继电器触点通断与吸合声；蜂鸣器声音均未目视/耳听。
- 物理 KEY1/KEY2、编码器旋钮与按键未由人操作；M2/M3 控制路径用 `EVENT` 同一队列复放。
- 编码器未物理旋转（`enc=0` 为静止值）；PB14 未遮挡/移线（`trk=0` 为静止值）；距离未用尺子校准。
- OLED live 的 1 Hz 自动测距与 M3 的 500 ms 静默测距会竞争同一超声作业；实测能持续拿到 `dist=`，忙时静默任务 50 ms 后重试。
- M3 距离随目标变化（`987→973→991` cm10，约 98–99 cm），但目标物、角度与量程条件未记录。
