# 多模式综合实验台 - 收尾实现报告（阶段 J）

日期：2026-12-01
工程：`D:\All the work\TRAEwork\AI-STM32F1-2`
远端：`https://github.com/BiscuiTs2026/multi-mode-test-bench`
本阶段只写文档，不改 `src/`、`tests/`、`CMakeLists.txt`。

## 0. 口径与证据等级

| 等级 | 定义 |
| --- | --- |
| 实测 | 本树有可复现的串口、寄存器或 OLED dump 日志，路径可查 |
| 目视 | 只有人眼/耳确认，或只有继承自 `v1.0.0` 的旧证据，本树未复验 |
| 未验证 | 本树没有可复核证据，或需要外部器件/工具才能确认 |

“零外接验证”指只用板卡、USB 线、板载按键/编码器/OLED 和串口终端，不焊接、不接额外仪器。需要舵机、电机、继电器负载、HC-SR04、蓝牙模块才能确认的物理动作，零外接方法只能做到寄存器/状态回读。

---

## 1. 22 项功能覆盖表

| # | 功能项 | 归属 | 零外接验证方法 | 当前证据等级与依据 |
| --- | --- | --- | --- | --- |
| 1 | USART2 调试命令口 | 常驻服务 | USB 接 CH343，发 `HELP`/`PING`/`TEL` | **实测**：`evidence/20261201-f/serial.log`、`20261201-i/serial-m4.log` |
| 2 | USART3 蓝牙命令口 | 常驻服务 | 用 USART2 同一解析器回归；物理链路需 DX-BT24 | **实测（继承）**：`evidence/bt-verify2.log`，本树未复验物理链路 |
| 3 | 命令解析、HELP/STAT/PING/I2C | 常驻服务 | 逐条发命令看回包；未知命令回 `ERR unknown=` | **实测**：`20261201-g/serial-help.log`、`20261201-i/serial-m4.log` |
| 4 | OLED 四行显示与 live | 常驻服务 | 看屏 + `OLED dump` 读显存文本 | **实测（文本）**：`20261201-h/serial-oled-m2-m3.log`、`20261201-i/serial-m4.log`；像素未目视 |
| 5 | TEL 遥测帧 | 常驻服务 | `TEL`、`SET tel 500`、`GET tel` | **实测**：`20261201-f/serial.log`、`20261201-h/serial-m3.log` |
| 6 | AHT20 温湿度 | 常驻服务 | 板载 AHT20，发 `AHT`，看 OLED 行 2 | **实测**：`20261201-f/serial.log` |
| 7 | ADC 双通道（NTC + 电位器，扫描 + DMA） | 常驻服务 | `ADC`、OLED 行 3、`TEL` 的 `ntc/pot` | **实测（静态）**：`20261201-f1/INDEX.md`；电位器转动未验证 |
| 8 | RTC/BKP 日历与掉电域 | 常驻服务 | `TIME`；按复位键看 `boot` 递增；`SET param` | **实测（走时/跨复位）**：`20261201-i/reg-rtc*.log`；断电/VBAT 保持未验证 |
| 9 | 本地输入 KEY1/KEY2/编码器按键 | 常驻服务 | 物理按键；无串口时看 OLED 模式与选中项 | **实测（事件复放）**：`20261201-g/serial-control.log`、`20261201-h/serial-m2-local2.log`；物理按压未重测 |
| 10 | 编码器正交计数 | 常驻服务 | `ENC`，手转编码器看 `count/dir/btn` | **实测（继承）**：`evidence/manual-m8-encoder.log`；本树未复测动态 |
| 11 | 模式调度与安全态 | 常驻服务 | KEY1 循环 IDLE→M1→M2→M3→M4；退出 M2 看输出归零 | **实测**：`20261201-g/h/i` 串口与寄存器 |
| 12 | M1 四阈值设置与选择 | M1 | KEY2 选 T/RH/N/P，旋钮改值，OLED 行 3 跟随 | **实测（EVENT）**：`20261201-g/serial-select.log` |
| 13 | M1 告警联动（继电器/蜂鸣器/RGB/OLED/TEL） | M1 | `SET temp/rh/ntc/pot` 超限，看 OLED、`RELAY`、`PWM`、`RGB`、`TEL` 同步 | **实测（串口/寄存器）**：`20261201-g/serial-alarm.log`；LED 颜色/触点/声音未目视 |
| 14 | M2 舵机角度 | M2 | `M2 SERVO 45` + `PWM dbg`/TIM4 CCR；机械角度需舵机 | **实测（寄存器）**：`20261201-h/reg-tim4.log`；机械角度未验证 |
| 15 | M2 电机双路调速 | M2 | `M2 MOTOR FWD 30` + `MOTOR stat`/TIM2 CCR；实际转动需电机 | **实测（寄存器）**：`20261201-h/reg-tim2.log`；实际转动未验证 |
| 16 | M2 RGB 调色 | M2 | `M2 RGB 100 0 0` + `RGB stat`/TIM3 CCR；颜色需目视 | **实测（寄存器）**：`20261201-f1/INDEX.md`、`20261201-h/reg-tim3.log`；颜色/亮度未目视 |
| 17 | M2 继电器通断 | M2 | `M2 RELAY ON` + `RELAY stat`/GPIOB ODR；触点需负载 | **实测（锁存）**：`20261201-h/reg-gpiob-on.log`；触点/吸合声未验证 |
| 18 | M2 蜂鸣器短响安全 | M2 | `M2 BUZ 100`，立即 `M2` 看 `buz=1`，下一轮 `buz=0` | **实测（状态/ODR）**：`20261201-h/serial-m2.log`；声音未采集 |
| 19 | M3 超声测距 | M3 | `M3 stat dist=`/`TEL`；手或纸板在传感器前移动 | **实测（读数）**：`20261201-h/serial-m3.log`；未用尺子校准 |
| 20 | M3 循迹电平 | M3 | 手指/卡片遮 PB14，看 `TRK` 0/1 变化 | **实测（静态）**：`20261201-f1/INDEX.md`；遮挡动态本轮未复测 |
| 21 | M3 聚合显示与遥测（dist/trk/enc） | M3 | `M3`、`TEL`、`OLED dump` 三处对照 | **实测**：`20261201-h/serial-m3.log`、`serial-oled-m2-m3.log` |
| 22 | M4 万年历显示与校时 | M4 | `MODE 4`、`TIME`、`OLED dump`；KEY2 选时/分，旋钮改值 | **实测**：`20261201-i/serial-m4.log`、`reg-rtc.log`；物理旋钮未转 |

---

## 2. 10 条验收逐条对照

| # | 验收条目 | 对应实现 | 证据路径 | 还差什么 |
| --- | --- | --- | --- | --- |
| 1 | 四层依赖与静态分层检查 | `src/app`、`src/components`、`src/osal`、`src/port`、`platform`；检查器 3.4.1 | 各阶段 `layering.log` | 0 ERROR / 4 WARN；4 条是既有 UART/EXTI ISR 钩子，“回调只在主循环执行”未改 |
| 2 | OFF/ON 双构建与体积 | `CMakeLists.txt`、`cmake/arm-gcc-toolchain.cmake` | `evidence/20261201-i/build-off.log`、`build-on.log` | OFF 50916/7184 B，ON 51868/7208 B；均低于 64 KB/20 KB |
| 3 | 主机单测全过 | `tests/host`、`src/core`、`src/common` | `evidence/20261201-i/host-tests.log` | 295 checks / 0 failure；新增闰年与星期断言 |
| 4 | 模式切换与统一输入入口 | `mode_dev.c`：`MODE_EVT_KEY/ENC/ENC_BTN/CMD` | `20261201-g/h/i` 串口 | KEY1/MODE 循环 0..4；物理按键/旋钮未人工复测 |
| 5 | M1 环境监控与四阈值告警 | `env_mon_dev.c` | `evidence/20261201-g/INDEX.md` | 四路 `alm=1/2/4/8`、继电器/蜂鸣器/RGB/TEL 同步；LED 与触点未目视 |
| 6 | M2 执行器与蜂鸣器短响 | `m2_dev.c`、`pwm_dev/motor_dev/rgb_dev` | `evidence/20261201-h/INDEX.md` | 寄存器与安全态通过；电机/舵机/LED/继电器/蜂鸣器物理表现未验证 |
| 7 | M3 感知进显示与遥测 | `m3_dev.c`、`sonar_dev/track_dev/encoder_dev` | `evidence/20261201-h/INDEX.md` | `dist/trk/enc` 通过；编码器未转、循迹未遮挡、距离未尺校 |
| 8 | M4 万年历与校时 | `m4_dev.c`、`cal_dev_set_epoch()` | `evidence/20261201-i/INDEX.md` | 日期/时间/星期/RTC 状态通过；物理旋钮与跨日翻转未验证 |
| 9 | OLED 常驻信息与命令协议 | `oled_ui_page.c`、`docs/PROTOCOL.md` | `20261201-h/serial-oled-m2-m3.log`、`20261201-i/serial-m4.log` | 行 1 模式与上电时间保留；像素未拍照目视 |
| 10 | 上板烧录、寄存器证据与安全态 | Programmer CLI 2.24.0 `-v`；M2 `safe_outputs()` | `20261201-f1`、`h`、`i/flash-verify.log` | F1/H/I 均 `Download verified successfully`；阶段 E 因当时没找到 CLI，用了 OpenOCD verify |

---

## 3. 时间台账

数据来源：`git log --date=short`、`evidence/20261201-*/INDEX.md` 与目录时间戳。继承证据不计入本树实测。

| 日期 | 阶段 | 提交 | 交付/门禁 | 证据 |
| --- | --- | --- | --- | --- |
| 2026-11-18 ~ 11-21 | 继承 `v1.0.0` | `91a4f49`（来源） | 底座、外设、OLED、电机/继电器/编码器早期上板 | `evidence/` 根目录旧日志、`evidence/INDEX.md`；**未在本树复验** |
| 2026-11-30 | 基线 | `c2b47db`、`d64d90e`、`92dbb7e` | 全树复制、项目规则、基线登记 | `coordination/tasks/20261130-baseline.md` |
| 2026-12-01 | 基线补充 | `d8f20d1` | LSE/banner/ON 体积/生成物 diff | `coordination/tasks/20261130-baseline.md` |
| 2026-12-01 | D | `9a4ad4d` | RTC/BKP/日历闭环、模式层骨架；OFF 39452/6440 B、ON 40292/6464 B；238 checks | `evidence/20261201-d/` |
| 2026-12-01 | E | `786e964`、`6ff779b` | 四行仪表盘、ADC 采样、USART3 分帧；OFF 41000/6592 B、ON 41836/6616 B；266 checks；上板用 OpenOCD verify | `evidence/20261201-e/`、`20261201-f/` |
| 2026-12-01 | F1 | `87a4e7e`、`4415bac`、`a22f5f9` | ADC+DMA、TIM1 超声、TIM3 RGB、PB14/LSE 资源收口；OFF 43028/6816 B、ON 43892/6832 B；266 checks；CLI 2.24 `-v` | `evidence/20261201-f1/` |
| 2026-12-01 | G | `2f5fcc5` | M1 四阈值告警联动；OFF 45516/6912 B、ON 46372/6936 B；276 checks | `evidence/20261201-g/` |
| 2026-12-01 | H | `2b8e165` | M2 执行器、M3 感知；OFF 49900/7184 B、ON 50852/7208 B；286 checks | `evidence/20261201-h/` |
| 2026-12-01 | I | `ee03270` | M4 万年历；OFF 50916/7184 B、ON 51868/7208 B；295 checks | `evidence/20261201-i/` |
| 2026-12-01 | J | 本报告提交 | 22 项覆盖表、10 条验收、时间台账、实现报告、两条演示脚本 | `docs/FINAL-REPORT.md`、`coordination/tasks/20261201-j.md` |

模型仓同步：

| 日期 | 版本 | 提交 | 内容 |
| --- | --- | --- | --- |
| 2026-12-01 | v0.9.0 | `9b9856b` | RTC/BKP/日历契约 |
| 2026-12-01 | v0.10.0 | `24839b9` | ADC 扫描、TIM1 捕获等 F1 契约 |

---

## 4. 实现报告

### 4.1 架构

依赖方向固定为 `APP → components → OSAL → BSP`：

- `src/app/main.c`：初始化、主循环、钩子绑定，行数闸门 86；
- `src/app/app_wiring.c`：命令表与适配器；
- `src/components/`：模式、显示、执行器、传感器与业务组件；
- `src/core/`、`src/common/`：与硬件无关的模型，可在主机编译；
- `src/port/stm32f1/`、`platform/stm32f103/`：HAL、引脚表、启动/链接；
- `include/pm/`：公共契约，上层只包含这里。

### 4.2 模式行为

| 模式 | OLED 行 1 | OLED 行 2/3 | OLED 行 4 | 本地输入 |
| --- | --- | --- | --- | --- |
| IDLE | 模式 + 上电秒数 | AHT/ADC | IDLE 状态 | KEY1 切模式 |
| M1 | 模式 + 上电秒数 | AHT/ADC | 告警与阈值 | KEY2 选阈值，旋钮改值 |
| M2 | 模式 + 上电秒数 | AHT/ADC | `M2 S45 M30 R1 C1` | KEY2 选执行器，旋钮调，编码器按键执行 |
| M3 | 模式 + 上电秒数 | `DIST=98.7cm` / `TRK=0 ENC=0` | `M3 D=98.7 T=0 E=0` | 旋钮计数，编码器按键切模式 |
| M4 | 模式 + 上电秒数 | `DATE=2026-12-01` / `TIME=12:37:26 TUE` | `RTC=OK SEL=H B=15` | KEY2 选时/分，旋钮改时/分 |

所有本地输入都走 `mode_dev_post()` 的同一队列，与串口 `MODE`/`SET`/`EVENT` 共用入口。M2 进入/退出调用 `safe_outputs()`：舵机 90°、电机停、RGB 灭、继电器断、蜂鸣器关。

### 4.3 门禁与体积（阶段 I 最终）

| 项 | 结果 |
| --- | --- |
| OFF 构建 | Flash 50916 B（77.69%），RAM 7184 B（35.08%） |
| ON 构建（`PM_ENABLE_SONAR=ON`） | Flash 51868 B（79.14%），RAM 7208 B（35.20%） |
| 主机单测 | 295 checks，0 failure |
| 分层检查 | 0 ERROR / 4 WARN（既有 ISR 钩子） |
| 烧录 | Programmer CLI 2.24.0 绝对路径，`-v` 回 `Download verified successfully` |

### 4.4 已知限制

1. **RTC 走时偏慢约 2.6 秒/天**：`PRLL` 读回 `0x8000`（分频 32769），约 30 ppm。按 LSE 晶振容差（常见 ±20~30 ppm，部分批次 ±50 ppm）记录为已知限制；**未校准、未解决**，不能按“已解决”引用。
2. **物理动作未验证**：电机实际转动、舵机机械角度、LED 颜色/亮度、继电器触点与吸合声、蜂鸣器声音、物理按键/旋钮均未由人复测；本地输入用 `EVENT` 复放同一入口。
3. **传感器动态未复测**：编码器未物理旋转（`enc=0` 为静止值）、PB14 未遮挡移线（`trk=0` 为静止值）、超声未用尺子校准。
4. **掉电保持未验证**：BKP 只验证了跨复位；VBAT/断电保持未测。
5. **USART3 物理链路未在本树复验**：协议与 USART2 共用解析器，物理蓝牙链路证据继承自 2026-11-18。
6. **M4 跨日/跨月/跨年未现场观察**：闰年与星期只由主机单测覆盖。
7. **蜂鸣器纪律**：默认静音；`M2 BUZ` 单次 ≤500 ms；M1 告警连续音只允许在有人看管的短窗口内测试，测后立即 `MODE 0` 或恢复阈值。
8. **早期烧录工具差异**：阶段 E 使用 OpenOCD `verify`（当时未找到 Programmer CLI），F1/H/I 使用 CLI 2.24.0 `-v`。

---

## 5. 演示脚本

### 脚本 A：纯本地按键 + OLED（不接串口）

目标：只用手按和旋钮，走完 IDLE→M1→M2→M3→M4，并确认 M2 安全退出。

准备：只插 USB 供电/看屏；舵机、电机、继电器负载可接可不接（不接时看 OLED 与状态即可）。

```text
1. 上电
   期望 OLED 行 1：MODE=IDLE  UP=   Ns
   期望 OLED 行 2：RH=.. T=..C
   期望 OLED 行 3：NTC=.... POT=....
   期望 OLED 行 4：IDLE

2. 按 KEY1 一次 -> M1
   行 1 变 MODE=M1；行 4 显示 M1 状态
   按 KEY2 选阈值（T -> RH -> N -> P），转旋钮改值
   注意：不要把阈值调到触发告警；若触发，立即按 KEY1 四次回 IDLE，
         或反向转旋钮恢复阈值。不要在无人看管时让蜂鸣器长响。

3. 按 KEY1 一次 -> M2
   行 4：M2 S90 M0 R0 C0（初始安全态）
   KEY2 选 S，转旋钮：舵机角度 ±5°，OLED 角度跟随
   KEY2 选 M，转旋钮：占空比 ±10%，OLED 跟随；转到 0 即停
   KEY2 选 C，转旋钮：RGB 预设 灭/红/绿/蓝/黄/白
   KEY2 选 R，转旋钮或按编码器键：继电器翻转
   KEY2 选 B，按编码器键：蜂鸣器短响 100 ms，自动停
   按 KEY1 一次 -> M3（离开 M2 时所有输出回安全态）

4. 已在 M3
   行 2：DIST=..cm
   行 3：TRK=.. ENC=..
   行 4：M3 D=.. T=.. E=..
   用手/纸板靠近超声：DIST 变化
   手指遮 PB14：TRK 在 0/1 间变化
   手转编码器：ENC 计数变化

5. 按 KEY1 一次 -> M4
   行 2：DATE=2026-12-01
   行 3：TIME=HH:MM:SS WDAY
   行 4：RTC=OK SEL=H B=N
   按 KEY2 在 SEL=H / SEL=M 间切换
   转旋钮：时或分 ±1，秒继续走
   观察至少 10 s，确认秒在递增

6. 按 KEY1 一次 -> IDLE
   行 4 回 IDLE；M2 输出保持安全态
```

安全提醒：M2 电机/继电器演示后必须回 IDLE；蜂鸣器只允许短响；M1 告警连续音不要无人看管。

### 脚本 B：串口助手模拟手机蓝牙下发

目标：用串口助手按手机 BLE 的方式发 ASCII 命令，走完 M1→M2→M3→M4。

接线与参数：

- 手机侧：DX-BT24，USART3 `PB10=TX / PB11=RX`，**9600 8N1**；
- 桌面模拟：USB-TTL 接 PB10/PB11，串口助手 9600 8N1；没有蓝牙模块时，可把同一脚本发到 USART2（115200 8N1），解析器与回包完全一致；
- 只发 ASCII，行尾 `\r`/`\n`/`\r\n` 均可，也可以不加（空闲 100 ms 自动执行）；单行 ≤47 字符；
- 回包从同一路返回；走 USART3 时，USART2 会额外打印 `BT tx n=..B: ..` 镜像，判读时不要当成错误。

```text
HELP
MODE 1
GET
SET temp 28
TEL
MODE 2
M2 SERVO 45
M2 MOTOR FWD 30
M2 RGB 100 0 0
M2 RELAY ON
M2 BUZ 100
M2
MODE 3
M3
TEL
MODE 4
TIME
TIMESET 849443696
TIME
MODE 0
```

预期关键回包（与 `evidence/20261201-i` 同源）：

```text
MODE enter=M1
M1 ...
M2 stat sv=450 mo=fwd:30 rgb=100,0,0 rly=1 buz=1 sel=S
M2 stat sv=450 mo=fwd:30 rgb=100,0,0 rly=1 buz=0 sel=S
MODE enter=M3
M3 stat dist=987 trk=0 enc=0
TEL ... mode=3 name=M3 ... dist=987 trk=0 enc=0
MODE enter=M4
TIME y=2026 mo=12 d=1 h=12 mi=34 s=56 wd=1 epoch=849443696
MODE exit=M4
MODE enter=IDLE
```

蜂鸣器与安全：

- `M2 BUZ 100` 是 100 ms 短响，紧接一条 `M2` 应看到 `buz=0`；
- 不要发 `M2 BUZ 500` 以上（固件拒绝，但也没必要试）；
- 脚本最后必须是 `MODE 0`，让 M2 输出回安全态；
- 若 M1 告警被触发，先 `MODE 0` 或 `SET temp 300` 解除，再发 `PWM buz off`。

---

## 6. 复现入口

- 构建/单测/分层：`AGENTS.md` §4；
- 协议与回包：`docs/PROTOCOL.md`；
- 硬件引脚与限制：`HARDWARE.md`；
- 各阶段证据索引：`evidence/20261201-d/` … `20261201-i/INDEX.md`；
- 任务与决策：`coordination/tasks/`、`coordination/decisions/`。
