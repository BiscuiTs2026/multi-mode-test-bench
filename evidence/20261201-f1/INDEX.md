# 2026-12-01 阶段 F1 门禁日志

任务卡：`coordination/tasks/20261201-f1.md`；决策：`coordination/decisions/0006-阶段F1资源冲突收口.md`。

本目录记录 F1 的构建/测试日志与 2026-12-01 上板证据。

| 文件 | 内容 | 结果 |
| --- | --- | --- |
| `configure-off.log` | OFF 构建目录配置（`build-f1-off`） | 成功 |
| `build-off.log` | OFF 交叉编译 | FLASH 43028 B（65.66%），RAM 6816 B（33.28%） |
| `configure-on.log` | ON 构建目录配置（`build-f1-on`，`PM_ENABLE_SONAR=ON`） | 成功 |
| `build-on.log` | ON 交叉编译 | FLASH 43892 B（66.97%），RAM 6832 B（33.36%） |
| `configure-host.log` / `build-host.log` / `host-tests.log` | 主机单测（`build-f1-host`） | 266 checks，0 failure |
| `layering.log` | 分层检查 `--glue-max-lines 86` | 0 ERROR / 4 WARN |

复现命令（PowerShell，仓库根）：

```powershell
cmake -S . -B build-f1-off -G Ninja `
      -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/arm-gcc-toolchain.cmake" `
      -DTOOLCHAIN_ROOT="C:/Users/CHforeve/.local/toolchain/gcc/bin"
cmake --build build-f1-off

cmake -S . -B build-f1-on -G Ninja `
      -DCMAKE_TOOLCHAIN_FILE="$PWD/cmake/arm-gcc-toolchain.cmake" `
      -DTOOLCHAIN_ROOT="C:/Users/CHforeve/.local/toolchain/gcc/bin" `
      -DPM_ENABLE_SONAR=ON
cmake --build build-f1-on

cmake -S tests/host -B build-f1-host
cmake --build build-f1-host --config Debug
.\build-f1-host\Debug\pm_host_tests.exe

python tools/check_layering.py . --glue-max-lines 86
```

模型仓（`peripheral-model/work`，v0.10.0）本次门禁：

- `build-host-f1`：794 checks，0 failure；
- `build-arm`：FLASH 29168 B（44.51%），RAM 3376 B（16.48%）；
- `check_layering.py`：0 ERROR / 20 WARN。

## 上板（2026-12-01）

工具：`C:\Users\CHForeve\AppData\Local\stm32cube\bundles\programmer\2.24.0+st.1\bin\STM32_Programmer_CLI.exe`
（`--version` 回 `STM32CubeProgrammer version: 2.24.0`；同机另有 2.23.0，同样回 2.23.0）。
烧录 ON 构建 `build-f1-on/pm_f103_demo.hex`，命令带 `-v`：

```powershell
STM32_Programmer_CLI.exe -c port=SWD -w build-f1-on\pm_f103_demo.hex -v -rst
```

`flash-verify-3.log`（最终镜像）：`Download verified successfully`、`MCU Reset`。

串口：COM11（CH343，115200 8N1），脚本 `serial-capture.ps1` / `serial-send.ps1`，原文 `serial.log`。

### 功能核对

| 项 | 串口证据 | 寄存器/内存回读 | 结论 |
| --- | --- | --- | --- |
| ADC 双通道 + DMA | `ADC pot=2451 pot_mv=1975 ntc=2274 ntc_mv=1833 vref=3300`；`TEL` 持续 `ntc≈2265–2275 pot≈2450–2452` | `ADC1 CR1=0x100`(SCAN)、`CR2=0x001E0103`(ADON+CONT+DMA)、`SQR3=0xA4`(rank1=IN4, rank2=IN5)；`DMA1 CCR1=0x25AF`(EN+CIRC+16bit)、`CNDTR1=2`、`CPAR1=0x4001244C`、`CMAR1=0x2000162E`；缓冲区 `08E6 0993` = 2278/2451 | 通过（值与 DMA 缓冲一致；未改变信号源做动态核对） |
| RGB TIM3 三路 | `RGB 30 40 50` → `RGB ok`；`RGB stat` → `RGB 30 40 50 hz=1000`；`RGB off` → `RGB off ok` | `TIM3 CR1=0x81`、`PSC=1`、`ARR=35999`、`CCMR1=0x6868`、`CCMR2=0x68`、`CCER=0x111`；`CCR1/2/3=0x2A30/0x3840/0x4650` = 10800/14400/18000，正好 30%/40%/50% | 通过（命令与寄存器）；LED 颜色/亮度未目视 |
| 蜂鸣器 SysTick 200 Hz/20% | `PWM buz 1000 20` → `PWM buz ok freq=200Hz duty=20%`；`PWM stat` → `buz=200Hz/20%` | `GPIOB CRH` 中 PB9=0x2（2 MHz 推挽）；连续 8 次读 `GPIOB ODR` 得到 `F810` 与 `FA10` 交替（bit9 翻转） | 通过（软件相位在翻转）；声音未采集 |
| 超声 TIM1 捕获 | `DIST cm=98.7 us=5727`；live 行 `DIST live cm≈97–98 us≈5650–5700` | `TIM1 CR1=0x1`、`DIER=0x8`(CC3IE)、`CCMR2=0x1`、`CCER=0x100`(CC3E)、`PSC=0x47`(71)、`ARR=0xFFFF`、`CCR3` 有捕获值 | 通过（捕获与换算）；未用尺子校距 |
| PB14 循迹 | `TRACK raw=0` | `GPIOB CRH` PB14=0x8（上拉输入）；`GPIOB IDR=0xBCD2`，bit14=0，与 `raw=0` 一致 | 通过（电平一致）；未移动遮挡物复测动态 |
| 继电器 PB5 | `stat/on/stat/off` → `pb5=0/1/1/0` | `GPIOB CRH` PB5=0x2（推挽输出） | 通过（锁存读回）；触点通断/吸声未验 |

### 上板发现并修复

1. `src/port/stm32f1/pm_port_stm32f1.c` 的 `pwm_count` 原为 3，RGB 的 hw_id 3/4/5 被模型判为越界；改为 6（0/1 电机、2 舵机、3/4/5 RGB）。
2. `src/components/rgb_dev/rgb_dev.c` 只设置了 `s_pwm[i].hw_id`，没有把 `cfg.hw_id` 传给 `pm_pwm_init()`，三路都去开 hw_id=0；改为循环内设置 `cfg.hw_id`。

修复后重编、重烧（`flash-verify-3.log`）并复测，`RGB 30 40 50` 的 CCR 与占空比逐路吻合。

## 推送（2026-12-01）

系统代理读自 `HKCU\...\Internet Settings`：`ProxyEnable=1`、`ProxyServer=127.0.0.1:10808`；两个仓库均设
`http.proxy` / `https.proxy` 为 `http://127.0.0.1:10808`，用 https 推送。`git ls-remote` 核对：

| 仓库 | ref | 远端哈希 | 本地哈希 |
| --- | --- | --- | --- |
| multi-mode-test-bench | `refs/heads/main` | `4415bacf14be65196653704d5fb18ad491137da9`（上板修复提交；此前推送点 `ae661d5`） | 同左 |
| stm32-peripheral-model | `refs/heads/main` | `24839b97915029cd28f5788ce5a54e65da37f8bc` | 同左 |
| stm32-peripheral-model | `refs/tags/v0.10.0` | `24839b97915029cd28f5788ce5a54e65da37f8bc` | 同左 |

应用仓首次推送被拒（远端只有一个 `Initial commit`），用 `git merge --allow-unrelated-histories`
并入并保留本树 README 后推送成功；未使用 force push。
