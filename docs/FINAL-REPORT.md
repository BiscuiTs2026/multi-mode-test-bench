# 多模式综合实验台 - 收尾实现报告（阶段 J）

日期：2026-12-01
工程：`D:\All the work\TRAEwork\AI-STM32F1-2`
远端：`https://github.com/BiscuiTs2026/multi-mode-test-bench`
本阶段只写文档，不改 `src/`、`tests/`、`CMakeLists.txt`。

> 校准说明（2026-12-01）：第 1、2 节已按飞书原文重新编号与措辞，此前按功能面自排的 22 项顺序作废。题目原文：<https://xcnekngwn329.feishu.cn/docx/M64gd6JTjoolUaxZK9ocrAv6ngg>（revision 1）；参考答案：<https://xcnekngwn329.feishu.cn/docx/FB8hdjLkGonnGXxeD6Xc8mHcnGb>（revision 1）。

## 0. 口径与证据等级

| 等级 | 定义 |
| --- | --- |
| 实测 | 本树有可复现的串口、寄存器或 OLED dump 日志，路径可查 |
| 目视 | 只有人眼/耳确认，或只有继承自 `v1.0.0` 的旧证据，本树未复验 |
| 未验证 | 本树没有可复核证据，或需要外部器件/工具才能确认 |

“零外接验证”按原文“二、硬件条件”的口径：只允许 USB 线、ST-LINK、电脑串口助手、若干杜邦线、板上 5V / 3.3V 供电输出；不允许外接任何传感器、显示屏、电机、蓝牙模块等额外器件。接口类模块无实物时，须用板上资源自环或软件模拟来验证链路。需要舵机、电机、继电器负载、HC-SR04、蓝牙模块才能确认的物理动作，零外接方法只能做到寄存器/状态回读或杜邦线自环。

---

## 1. 22 项板载资源覆盖表（按题目原文编号、名称、措辞）

来源：飞书文档《综合项目题目：STM32F103 学习板「多模式综合实验台」》，文档 token `M64gd6JTjoolUaxZK9ocrAv6ngg`，`revision_id=1`，2026-12-01 读取；编号、功能名、引脚/参数逐字取自原文“二、硬件条件”的 22 项表。归属与证据列是本树实现口径，不是原文内容。

| 编号 | 功能（原文） | 关键引脚 / 参数（原文） | 归属（模式 / 常驻服务） | 零外接验证方法 | 当前证据等级与依据 |
| --- | --- | --- | --- | --- | --- |
| 1 | 电源指示灯 | 上电常亮 | 常驻（硬件） | 上电看灯亮，无固件参与 | **目视（未记录）**；本树未拍照/登记 |
| 2 | USB 串口 | USART2，TX=PA2，RX=PA3 | 常驻 USART2 | USB 接 CH343，发 `HELP`/`PING`/`TEL` | **实测**：`20261201-f/serial.log`、`20261201-i/serial-m4.log` |
| 3 | ST-LINK 接口 | SWDIO=PA13，SWCLK=PA14 | 系统辅助（烧录 / 调试） | CLI 2.24 `-v` 烧录、寄存器读回 | **实测**：`20261201-f1`、`h`、`i/flash-verify.log` |
| 4 | 舵机接口 | 5V，PWM=PB8 | M2 | `M2 SERVO 45` 读 TIM4 `CCR3`；无舵机时看寄存器/角度显示 | **实测（寄存器）**：`20261201-h/reg-tim4.log`；机械角度未验证 |
| 5 | 循迹模块接口 | 高低电平，PB14 | M3 | 手指/卡片遮 PB14，看 `TRK` 0/1 | **实测（静态）**：`20261201-f1/INDEX.md`；遮挡动态未复测 |
| 6 | 超声测距接口 | TRIG=PA11，ECHO=PA10 | M3 | 手/纸板改变距离，看 `M3 stat`/`TEL`；可杜邦线自环 | **实测（读数）**：`20261201-h/serial-m3.log`；未用尺子校准 |
| 7 | 蓝牙模块接口 | USART3，TX=PB10，RX=PB11 | 常驻 USART3 | 串口助手 9600 发同一命令；无模块时 USART2 镜像/替身 | **实测（继承）**：`evidence/bt-verify2.log`；本树物理链路未复验 |
| 8 | 电机驱动接口 | DRV8833，PWM1=PA0，PWM2=PA1 | M2 | `M2 MOTOR FWD 30` 读 TIM2 `CCR1/CCR2` | **实测（寄存器）**：`20261201-h/reg-tim2.log`；实际转动未验证 |
| 9 | OLED 显示屏 | I2C，8 位地址 0x7A，SCL=PB6，SDA=PB7 | 常驻 OLED | 看屏 + `OLED dump` 读显存文本 | **实测（文本）**：`20261201-h/serial-oled-m2-m3.log`、`20261201-i/serial-m4.log`；像素未目视 |
| 10 | 轻触按键 | KEY1=PB12，KEY2=PB13 | 常驻输入 | 按 KEY1 循环模式、KEY2 选择 | **实测（EVENT 复放）**：`20261201-g/serial-control.log`、`20261201-h/serial-m2-local2.log`；物理按压未重测 |
| 11 | 旋转编码器 | A=PA8，B=PA9，按键=PB15 | 常驻输入（M1/M2/M4 调参） | 转轮看 `ENC` 与 OLED 参数，按键切模式 | **实测（继承 + EVENT）**：`evidence/manual-m8-encoder.log`；本树物理动态未复测 |
| 12 | BOOT 选择 | BOOT0 接 L 正常启动，接 H 下载模式 | 系统辅助（启动 / 下载） | BOOT0=L 正常启动；H 用于串口下载 | **实测（正常启动）**：banner/串口日志；H 下载未单独记录 |
| 13 | 单片机复位 | 硬件复位按键 | 系统辅助（复位） | 按复位看 banner 与 `boot` 递增 | **实测**：`20261201-f/serial.log`、`20261201-i/serial-m4.log` |
| 14 | 供电输出口 | 5V / 3.3V | 系统辅助（零外接供电） | 3.3V 用杜邦线接 PA5，`ADC pot_mv` 应约 3300；5V 不得直接进 ADC | **未验证**：本树未接线测量 |
| 15 | 彩色 LED | 蓝=PA6，绿=PA7，红=PB0 | 常驻/M1/M2 | `RGB stat` + TIM3 `CCR1/2/3`；每模式固定色 | **实测（寄存器）**：`20261201-k/reg-rgb-modes.log`；颜色/亮度未目视 |
| 16 | I2C 接口 | 可外接 I2C 模块，SCL=PB6，SDA=PB7 | 常驻 I2C1（OLED + AHT20 共用） | `I2C` 扫描 0x70/0x7A，证明 PB6/PB7 总线和上拉可用；外扩模块需实物 | **实测（总线扫描）**：`I2C found=0x70,0x7A`；外扩设备未接 |
| 17 | 自定义 I/O | 未使用的排针 | IDLE（本树选 PA12） | IDLE 下读 `GPIOA ODR` bit12 翻转；`GPIOA CRH` PA12 nibble=`0x2` | **实测（寄存器）**：`20261201-k/reg-pa12.log`，`GPIOA CRH=0x88822488`，`ODR` 在 `0xA308/0xB308` 交替；IDLE 1 Hz 心跳，其他模式恒低（`reg-m2-idle.log`） |
| 18 | NTC 传感器 | β3950，R10K@25℃，ADC=PA4 | 常驻 ADC（M1 的 NTC 通道） | `ADC`/`TEL` 看 `ntc`；手握升温 | **实测（静态）**：`20261201-f1/INDEX.md`；升温动态未复测 |
| 19 | 电位器 | ADC=PA5 | 常驻 ADC（M1 的 POT 通道） | `ADC`/`TEL` 看 `pot`；旋转需螺丝刀 | **实测（静态）**：`20261201-f1/INDEX.md`；旋转未验证 |
| 20 | 无源蜂鸣器 | PWM=PB9，建议占空比保持 20% | M1 报警 / M2 短响 | `M2 BUZ 100` 看 `buz=1→0`；`PWM stat` 看 200Hz/20% | **实测（状态/ODR）**：`20261201-h/serial-m2.log`；声音未采集 |
| 21 | 温湿度传感器 | I2C，8 位地址 0x70，SCL=PB6，SDA=PB7 | 常驻 AHT20 | `AHT` + OLED 行 2 | **实测**：`20261201-f/serial.log` |
| 22 | 继电器输出 | 控制脚=PB5，常闭 / COM / 常开 | M1 报警 / M2 | `RELAY stat`/`M2 RELAY` 读 `pb5` 与 GPIOB ODR | **实测（锁存）**：`20261201-h/reg-gpiob-on.log`；触点/吸合声未验证 |

> 原文第 17 项只写“未使用的排针”，没有指定引脚；本树从空闲排针中选 **PA12** 作 IDLE 心跳，其他模式拉低。PA12 原是 `.ioc` 的浮空输入，阶段 K 起由手写平台层改为推挽输出。

---

## 2. 10 条验收逐条对照（按原文逐字）

来源同上，逐字取自原文“六、验收标准（可观测现象）”。最后一列是本树对照结论，不是原文。

| # | 验收原文（逐字） | 对应实现 | 证据路径 | 还差什么 / 本树结论 |
| --- | --- | --- | --- | --- |
| 1 | 上电后 OLED 立即显示模式、上电时间、温湿度，且全程不黑屏 | `mode_dev` + `oled_ui` + `aht20_dev` | `20261201-k/serial-aht-boot.log`、`serial-layout.log` | **证据等级：实测（部分）**。模式/上电时间立即显示；温湿度先显示固定占位 `T= --.-C RH= --.-%`，0.7–1.6 s 仍为占位，约 2.0 s 出数。按原文“立即”**不满足**；按“先占位后出数”**如实满足**；长时不黑屏未长时间目视 |
| 2 | 旋转编码器 / 按键切换模式，OLED 第 1 行与第 4 行同步变化，RGB 颜色对应改变 | `mode_dev` 的 KEY/ENC 入口；`rgb_dev` 固定模式色 | `20261201-k/serial-layout.log`、`reg-rgb-modes.log` | **证据等级：实测（串口 + 寄存器）**。行 1/行 4 同步；RGB 固定 IDLE 蓝、M1 绿、M2 黄、M3 青、M4 白，TIM3 CCR 逐模式核对；物理旋钮未复测，不升级为目视 |
| 3 | 通过蓝牙（或其镜像通道）下发切模式指令，效果与本地操作一致 | USART3/USART2 共用解析器与 `mode_dev` | `20261201-g/h/i` 的 `MODE`/`EVENT` 对照；`evidence/bt-verify2.log` | USART2 镜像通道通过；USART3 物理链路为继承证据，本树未复验 → **部分** |
| 4 | 下发设参数指令后，OLED 立即显示新值，且下一帧上报数据包含新值 | `SET`/`GET`；`TEL` 含 `thr_t/thr_rh/thr_ntc/thr_pot` | `20261201-g/serial-select.log`、`serial-alarm.log` | 下一帧 `TEL` 含新阈值；OLED 为 200 ms 周期刷新，不是严格“立即” → **基本通过** |
| 5 | 拔插 / 半帧 / 连续多发指令后，链路仍能正常解析 | `pm_linebuf` 分帧、`pm_cmd` 解析 | `20261201-e/host-tests.log`、`20261201-f/serial.log` | 半帧/粘包/溢出断包有主机单测；USB 拔插、蓝牙断连本树未实测 → **部分** |
| 6 | 用手握 NTC 或旋转电位器，OLED 数值与上行数据同步变化 | `adc_dev` + `TEL` + OLED 行 3 | `20261201-f1/INDEX.md`、`20261201-f/serial.log` | 静态 ADC 与 DMA 缓冲一致；本树未手握/旋转复测，电位器缺螺丝刀 → **部分** |
| 7 | 触发超阈值时，继电器、蜂鸣器、RGB、OLED 报警行与蓝牙上报同时动作 | `env_mon_dev` 四阈值联动 | `20261201-g/serial-alarm.log`、`serial-short-alarm.log` | 串口/寄存器四路同步通过；蓝牙侧未接，LED/蜂鸣器/触点物理表现未目视 → **部分** |
| 8 | 每个模式下至少有一个独占执行器或独占显示内容可被观察 | M1 继电器/报警、M2 舵机/电机/RGB/蜂鸣器、M3 超声/循迹/编码器、M4 日历；IDLE PA12 心跳 + `IDLE HB=` | `20261201-k/serial-layout.log`、`reg-pa12.log` | **证据等级：实测（串口 + 寄存器）**。IDLE 新增 PA12 1 Hz 翻转与递增 `IDLE HB=`；M1–M4 原有独占项保留 |
| 9 | 从任一模式切回，OLED 常驻信息不丢失、I2C 不卡死、PWM 频率正确 | 固定四行布局 + M2 `safe_outputs()` | `20261201-k/serial-layout.log`、`reg-m2-idle.log` | **证据等级：实测（部分）**。行 1/2/3 在所有模式保持模式/up、温湿度、NTC/POT；M2 退出后 TIM2/3 CCR=0、TIM4 90°、PB5/PB9=0；未做 100 次两两切换与长时 I2C 压测 |
| 10 | 22 项资源在报告映射表中逐条有归属、有验证方法 | 本报告第 1 节 | `docs/FINAL-REPORT.md` | 22 项均有归属与零外接方法；#17 已由 PA12 心跳闭环，#16 用 `I2C` 总线扫描闭环；#14 供电输出**只有方法、未实测** → **通过（文档口径）**，实测缺口见 §4.4 |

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
| 2026-12-01 | J | 本报告提交 | 按飞书原文校准 22 项覆盖表与 10 条验收，时间台账、实现报告、两条演示脚本 | `docs/FINAL-REPORT.md`、`coordination/tasks/20261201-j.md` |
| 2026-12-01 | K | `1cb6a64` | 固定四行布局、模式固定色、IDLE PA12 心跳、AHT 占位口径；OFF 50656/7216 B、ON 51612/7240 B；295 checks；CLI 2.24 `-v` | `evidence/20261201-k/` |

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

| 模式 | 行 1 | 行 2 | 行 3 | 行 4 | 本地输入 |
| --- | --- | --- | --- | --- | --- |
| IDLE | 模式 + 上电秒数 | `T=..C RH=..%` | `NTC=.. POT=..` | `IDLE HB=.. E=..` | KEY1 切模式 |
| M1 | 模式 + 上电秒数 | `T=..C RH=..%` | `NTC=.. POT=..` | `M1 OK/ALM ...` | KEY2 选阈值，旋钮改值 |
| M2 | 模式 + 上电秒数 | `T=..C RH=..%` | `NTC=.. POT=..` | `M2 S45 M30 R1 C1` | KEY2 选执行器，旋钮调，编码器按键执行 |
| M3 | 模式 + 上电秒数 | `T=..C RH=..%` | `NTC=.. POT=..` | `M3 D=98.7 T=0 E=0` | 旋钮计数，编码器按键切模式 |
| M4 | 模式 + 上电秒数 | `T=..C RH=..%` | `NTC=.. POT=..` | `12-01 13:05:55 TUE H` | KEY2 选时/分，旋钮改时/分 |

所有本地输入都走 `mode_dev_post()` 的同一队列，与串口 `MODE`/`SET`/`EVENT` 共用入口。M2 进入/退出调用 `safe_outputs()`：舵机 90°、电机停、RGB 灭、继电器断、蜂鸣器关。

### 4.3 门禁与体积（阶段 I 最终）

| 项 | 结果 |
| --- | --- |
| OFF 构建 | Flash 50656 B（77.30%），RAM 7216 B（35.23%） |
| ON 构建（`PM_ENABLE_SONAR=ON`） | Flash 51612 B（78.75%），RAM 7240 B（35.35%） |
| 主机单测 | 295 checks，0 failure |
| 分层检查 | 0 ERROR / 4 WARN（既有 ISR 钩子），`main.c` glue 86 行闸门通过 |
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
9. **22 项中的未闭环项**：#17 已由 PA12 心跳闭环；#16 用 `I2C` 扫描 0x70/0x7A 证明总线可用，外扩设备未接；#14 供电输出只有零外接方法，**本树未接线测量**；#1 电源灯、#3 ST-LINK、#12 BOOT、#13 复位只在系统辅助层面使用。
10. **AHT20 上电占位**：0.7–1.6 s 实测仍为 `T= --.-C RH= --.-%`，约 2.0 s 出数；不写成“上电立即显示温湿度”。
11. **PA12 心跳只做了寄存器级验证**：`GPIOA ODR` bit12 在 `0xA308/0xB308` 间翻转、`CRH` PA12 nibble=`0x2`；未接示波器/灯，排针上的实际波形未目视。
12. **模式色只做了寄存器级验证**：TIM3 CCR 与 `RGB stat` 一致；LED 实际颜色/亮度未目视。M2 允许用户命令覆盖黄色，M1 告警可临时覆盖为红。
13. **OLED 固定布局只做了显存文本级验证**：`OLED dump` 行 1/2/3/4 正确；面板像素、残影、刷新观感未目视。

---

## 5. 演示脚本

### 脚本 A：纯本地按键 + OLED（对应交付物“路径 A”）

目标：只用手按和旋钮，走完 IDLE→M1→M2→M3→M4，并确认 M2 安全退出。原文路径 A 允许同时开串口助手看日志；本脚本刻意不依赖串口，是更严的本地版本。

准备：只插 USB 供电/看屏；舵机、电机、继电器负载可接可不接（不接时看 OLED 与状态即可）。

```text
1. 上电
   期望 OLED 行 1：MODE=IDLE  UP=   Ns
   期望 OLED 行 2：T= --.-C RH= --.-%（约 2 s 后变成实测值）
   期望 OLED 行 3：NTC=.... POT=....
   期望 OLED 行 4：IDLE HB=.... E=...
   RGB 固定为蓝色；PA12 排针 1 Hz 翻转

2. 按 KEY1 一次 -> M1
   行 1 变 MODE=M1；行 4 显示 M1 状态；RGB 固定为绿色
   按 KEY2 选阈值（T -> RH -> N -> P），转旋钮改值
   注意：不要把阈值调到触发告警；若触发，立即按 KEY1 四次回 IDLE，
         或反向转旋钮恢复阈值。不要在无人看管时让蜂鸣器长响。

3. 按 KEY1 一次 -> M2
   行 4：M2 S90 M0 R0 C4（安全态 + 固定黄色）
   KEY2 选 S，转旋钮：舵机角度 ±5°，OLED 角度跟随
   KEY2 选 M，转旋钮：占空比 ±10%，OLED 跟随；转到 0 即停
   KEY2 选 C，转旋钮：RGB 预设 灭/红/绿/蓝/黄/白
   KEY2 选 R，转旋钮或按编码器键：继电器翻转
   KEY2 选 B，按编码器键：蜂鸣器短响 100 ms，自动停
   按 KEY1 一次 -> M3（离开 M2 时所有输出回安全态）

4. 已在 M3
   行 2/3 仍是温湿度与 NTC/POT
   行 4：M3 D=.. T=.. E=..
   用手/纸板靠近超声：行 4 的 D 变化
   手指遮 PB14：行 4 的 T 在 0/1 间变化
   手转编码器：行 4 的 E 计数变化
   RGB 固定为青色

5. 按 KEY1 一次 -> M4
   行 2/3 仍是温湿度与 NTC/POT
   行 4：MM-DD HH:MM:SS WDAY H（例如 12-01 13:05:55 TUE H）
   按 KEY2 在 H / M 间切换
   转旋钮：时或分 ±1，秒继续走
   观察至少 10 s，确认秒在递增
   RGB 固定为白色

6. 按 KEY1 一次 -> IDLE
   行 4 回 IDLE HB=.. E=..；RGB 回蓝色；PA12 恢复 1 Hz 翻转
   M2 输出保持安全态
```

安全提醒：M2 电机/继电器演示后必须回 IDLE；蜂鸣器只允许短响；M1 告警连续音不要无人看管。

### 脚本 B：串口助手模拟手机蓝牙下发（对应交付物“路径 B”）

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
- 人工验收：`docs/MANUAL-ACCEPTANCE.md`（22 项 + 10 条逐项动作、现象、判据与留证）；
- 任务与决策：`coordination/tasks/`、`coordination/decisions/`。
