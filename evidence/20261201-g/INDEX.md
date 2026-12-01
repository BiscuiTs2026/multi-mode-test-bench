# 阶段 G 证据（M1 环境监控）

日期：2026-12-01
镜像：`build-g-on/pm_f103_demo.hex`（`PM_ENABLE_SONAR=ON`）
烧录：`STM32_Programmer_CLI.exe -c port=SWD -w build-g-on\pm_f103_demo.hex -v -rst`
（2.24.0，绝对路径；`flash-verify.log` 回 `Download verified successfully`、`MCU Reset`）

## 门禁

| 项 | 命令 | 日志 | 结果 |
| --- | --- | --- | --- |
| OFF 构建 | `cmake -B build-g-off ...` | `build-off.log` + `size-off.log` | FLASH 45516 B（69.45%），RAM 6912 B（33.75%）；`text=45040 data=476 bss=6444` |
| ON 构建 | `cmake -B build-g-on ... -DPM_ENABLE_SONAR=ON` | `build-on.log` + `size-on.log` | FLASH 46372 B（70.76%），RAM 6936 B（33.87%）；`text=45896 data=476 bss=6468` |
| 主机单测 | `build-g-host\Debug\pm_host_tests.exe` | `host-tests.log` | **276 checks, 0 failure(s)**（新增 10 项 `pm_env_alarm`） |
| 分层检查 | `python tools/check_layering.py . --glue-max-lines 86` | `layering.log` | **0 ERROR / 4 WARN**；`main.c` 未超 86 行闸门 |

## 串口（COM11，115200 8N1）

| 日志 | 内容 |
| --- | --- |
| `serial-alarm.log` | `MODE 1` → M1；四路阈值分别触发 `alm=1/2/4/8`；`TEL` 同步 `out=1 rgb=1`；`RELAY stat pb5=1`、`PWM stat buz=200Hz/20%`、`RGB stat RGB 100 0 0`、`OLED L3=M1 ALM ...`；解除后 `pb5=0`、`buz=off`、`RGB 0 100 0` |
| `serial-control.log` | `EVENT 1 256`（KEY1）`M1→IDLE`；`EVENT 4 1`（编码器按键）`IDLE→M1` |
| `serial-select.log` | `EVENT 1 257`（KEY2）后 `GET sel=1`；`EVENT 3 1` 后 `GET rh=701`，确认旋钮档数进入同一入口 |
| `serial-short-alarm.log` | `MODE 1` → `SET temp 100` → 立即 `MODE 0`；`RELAY pb5=0`、`PWM buz=off`、`RGB 0 0 0`，蜂鸣器单响窗口 < 500 ms |
| `serial-restore.log` | 恢复到 `MODE 0`、`temp=300`、`sel=RH`、`alm=0 out=0` |
| `serial-help.log` | `HELP` 共 24 行；`SET`/`GET`/`MODE` 新描述原样输出 |
| `serial-stop.log` | `SET temp 300` + `PWM buz off`，回 `PWM buz off ok` |
| `commands-*.txt` / `serial-run.ps1` | 可复放的命令序列与串口脚本 |

关键原始行：

```
MODE enter=M1
SET ok temp=100
TEL ... mode=1 name=M1 ... alm=1 out=1 rgb=1 ... thr_t=100
RELAY stat pb5=1
PWM stat servo=90.0c pulse=1500us buz=200Hz/20%
RGB 100 0 0 hz=1000
OLED L3=M1 ALM T RLY=1
SET ok temp=300
TEL ... alm=0 out=0 rgb=0 ... thr_t=300
RELAY stat pb5=0
PWM stat ... buz=off
RGB 0 100 0 hz=1000
OLED L3=M1 OK T=300 RLY=0
```

## 寄存器/内存回读（Programmer CLI 2.24.0，`mode=hotplug`）

告警态：

- `TIM3 CCR1/CCR2/CCR3 = 0x00008CA0 / 0 / 0`（36000/36000 = 100% 红；ARR=35999），`reg-tim3-ccr-alarm.log`；
- `GPIOB ODR` 连续读为 `0x0000F830` 与 `0x0000FA30` 交替：bit5=1（继电器 PB5 吸合）、bit9 翻转（蜂鸣器软件相位），`reg-gpiob-alarm.log`；
- `TIM3 CNT/PSC/ARR/RCR` 见 `reg-tim3-alarm.log`。

静音/正常态：

- `GPIOB ODR = 0x0000F810` 连续 4 次，PB5=0、PB9=0，`reg-gpiob-idle.log`。

## 未验证 / 限制

- 物理 KEY1/KEY2/编码器旋钮/编码器按键未由人操作；控制路径用 `EVENT` 同一队列复放通过，`encoder_dev_service()` 的实际计数转换未由物理旋转触发。
- LED 实际颜色/亮度、蜂鸣器声音、继电器触点通断/吸合声未目视/耳听。
- 阈值不做掉电保存；复位回默认值、回 IDLE。
- 环境读数未做人为变温/加湿/转动电位器；告警触发是通过降低阈值实现的。

## 蜂鸣器纪律事件

- 2026-12-01 测试 M1 告警时蜂鸣器持续响，用户要求立即停止；已发送 `SET temp 300` 解除告警并 `PWM buz off`，随后 `GPIOB ODR` 连续 6 次 `0x0000F810`。
- 规则已写入 `AGENTS.md` §8：默认静音、单响 ≤500 ms、测完立即 `MODE 0`/恢复阈值；只发 `PWM buz off` 不足以在 M1 仍告警时保持静音。
