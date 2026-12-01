# 阶段 K 证据索引（2026-12-01）

任务卡：`coordination/tasks/20261201-k.md`
决策：`coordination/decisions/0010-固定四行与PA12心跳.md`

## 门禁

| 项 | 结果 | 文件 |
| --- | --- | --- |
| OFF 构建 | Flash 50656 B / RAM 7216 B | `build-off.log`、`build-k-off/pm_f103_demo` |
| ON 构建 | Flash 51612 B / RAM 7240 B | `build-on.log`、`build-k-on/pm_f103_demo` |
| 主机单测 | 295 checks / 0 failure | `host-tests.log` |
| 分层检查 | 0 ERROR / 4 WARN，glue ≤86 行 | `layering.log` |
| 烧录 | CLI 2.24.0 `-v`：`Download verified successfully` + `MCU Reset` | `flash-verify.log` |

烧录命令：

```
C:\Users\CHForeve\AppData\Local\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe -c port=SWD -w build-k-on\pm_f103_demo.hex -v -rst
```

## 串口证据

| 文件 | 内容 |
| --- | --- |
| `serial-layout.log` | `MODE 0..4` 的 `OLED dump` + `RGB stat`；行 1/2/3 固定，行 4 随模式 |
| `serial-aht-boot.log` | 上电 0.7–1.6 s `T= --.-C RH= --.-%`，2.0 s 出数 |
| `serial-m2-idle.log` | `M2 stat sv=900 mo=stop:0 rgb=100,100,0 rly=0 buz=0 sel=S` |
| `serial-final.log` | 回 IDLE 后 `IDLE HB=   2 E=  2` |
| `commands-layout.txt` | 可复放命令序列 |
| `serial-run.ps1`、`capture-boot.ps1` | 串口脚本 |

关键原文：

```
OLED L0=MODE=IDLE UP=   53S
OLED L1=T=21.0C RH=52.4%
OLED L2=NTC=2302 POT=2450
OLED L3=IDLE HB= 106 E=  0
RGB 0 0 100 hz=1000

OLED L0=MODE=M3   UP=   60S
OLED L1=T=21.1C RH=52.3%
OLED L2=NTC=2306 POT=2450
OLED L3=M3 D=34.2 T=0 E=0
RGB 0 100 100 hz=1000

OLED L0=MODE=M4   UP=   62S
OLED L1=T=21.1C RH=52.3%
OLED L2=NTC=2303 POT=2451
OLED L3=12-01 13:05:55 TUE H
RGB 100 100 100 hz=1000
```

AHT 上电占位：

```
### t=0.7s
OLED L1=T= --.-C RH= --.-%
### t=1.6s
OLED L1=T= --.-C RH= --.-%
### t=2s
OLED L1=T=21.0C RH=51.8%
```

## 寄存器证据

| 文件 | 关键值 |
| --- | --- |
| `reg-rgb-modes.log` | IDLE `00000000 00000000 00008CA0`；M1 `00000000 00008CA0 00000000`；M2 `00008CA0 00008CA0 00000000`；M3 `00000000 00008CA0 00008CA0`；M4 三路 `00008CA0` |
| `reg-pa12.log` | `GPIOA CRH=0x88822488`（PA12 nibble=0x2）；IDLE `GPIOA ODR` 在 `0x0000A308/0x0000B308` 间翻转 |
| `reg-pa12-resume.log` | 从 M2 回 IDLE 后 bit12 再次翻转 |
| `reg-m2-idle.log` | M2 下 `GPIOA ODR=0x0000A308`（PA12 低）、`GPIOB ODR=0x0000F810`（PB5/PB9 低） |

## 结论

- 固定四行、模式固定色、IDLE PA12 心跳、AHT 占位口径均有本树日志/寄存器证据。
- 蜂鸣器保持静音：M2 状态 `buz=0`，PB9 低；本阶段未主动驱动蜂鸣器。
- 未验证：面板像素、LED 实际颜色/亮度、PA12 排针波形、供电输出电压、外扩 I2C 设备、物理按键/旋钮与执行器机械动作。
