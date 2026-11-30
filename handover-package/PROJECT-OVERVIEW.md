# 项目概览：STM32F1 四层架构、外设模型与板级验证

## 一句话

这个项目产出三个可独立复用的仓：**四层架构规范与静态检查器**、**外设通用模型库**、**板级验证固件**；另有一个 `coordination` 协作仓记录任务与决策。检查器管“层有没有破”，模型仓提供与硬件无关的 `pm_*` core，板端仓把模型 core 逐字接进真实固件并用六条外设链验证，协作仓保存“为什么这样定”。三个仓可以分开拿走：只要分层规矩，拿第一个；只要外设代码，拿第二个；想看模型在真板上怎么落地，拿第三个。

## 定位：一系列项目的第一个底座

这是这一系列项目的第一个，不是一次性 demo。判断它是否成功的标准不是“这块板子跑通了没有”，而是“有没有留下后续项目可以直接拿走的东西”。下面四样已经能脱离这块板子和这次任务独立使用。

| 可拿走的东西 | 是什么 | 从哪儿拿（仓 + 入口文件 + 版本） |
| --- | --- | --- |
| 四层分工与分层检查器 | APP → components → OSAL → BSP 的依赖规则，加单文件 Python 检查器；ERROR 进 CI 门禁，WARN 只提示。28 项规则、50 个回归用例 | `firmware-four-layer-architecture`（HEAD `d62c226`，`checker-version: 3.4.1`，无 tag）；入口 `rules.md`、`docs/checker.md`、`skill/scripts/check_layering.py`、`tests/run_tests.py`；接入方用 `tools/CHECKER.lock` 锁上游提交（板端锁 `d62c226`，模型仓仍锁 3.3.1 `3c507b7`，原因见其 `tools/CHECKER.lock` 末注） |
| 外设模型库 | 契约在外、实现在 port、核心可在 PC 上单测。包含契约文档、对外接口、端口要求，以及固定 8 条的定时器 claim 表 | `stm32-peripheral-model`（`v0.8.0` → `0e56b1c`，HEAD `723a7ff`）；入口 `docs/00-contract.md`（§20 定时器仲裁）、`include/pm/`、`include/pm/pm_port.h`、`src/port/stm32f1/`、`tests/host/`。新项目接入改两处：换板只改 `platform/stm32f103/board_f103c8.c` 的引脚表，换芯片只换一个 `src/port/<chip>/` 目录（自写后端时另补一份 OSAL） |
| 多会话协作区 | 任务卡写边界与验收、收件箱只追加、决策记录编号存档、资源表只登记物理独占资源；信息只认仓库文件和提交 | `coordination`（HEAD `5a5408e`，无 tag）；入口 `README.md`、`tasks/_TEMPLATE.md`、`inbox/_TEMPLATE.md`、`decisions/_TEMPLATE.md`、`resources/LOCKS.md`；现有决策 0001–0024 |
| 经验清单 | 哪些坑不必再踩：PWM 时基量纲要反算、AHT20 不能直接 repeated START、命令半行会污染下一条、`HELP` 文案不等于解析器关键字、行数闸门只降不升、推送两次失败就停 | 板端仓 `stm32f103-bringup`（`v1.0.0` → `91a4f49`，HEAD `f0b95dd`）的 `PATCHES.md` 与 `TECH_DEBT.md`；取舍编号在 `coordination/decisions/`（0009、0011、0019、0022、0023） |

这两个仓不是冻结依赖。`firmware-four-layer-architecture` 与 `stm32-peripheral-model` 都是持续打磨的活仓库，第二个项目同样有更新它们的责任。使用中遇到契约不够用、检查器误报、端口缺能力、文档说不清，正确做法是回到对应仓修改、发新版本，再更新接入方的锁文件与 changelog；不要在新项目里打补丁、拷一份私有分支，或绕过检查器。改动要能追溯到具体问题和证据，不做顺手优化。新项目要在自己的 README 或锁文件里记下所用版本：检查器记 `CHECKER.lock`，模型记 tag 或提交；升级时写清为什么升。

使用指引：这几样不要重造，按上表的版本接进来，优先用最新发布版本，不要抄某次任务里的中间态。如果发现文档与实际不符，先信仓库里的代码、锁文件和上板证据，再去改文档。

## 背景：为什么做

起点是一块 KEYSKING STM32F103C8T6 学习板上的裸机固件：OLED、AHT20、电机、舵机、编码器、继电器、循迹、超声都堆在 `main.c`，检查器口径 1669 行（`PATCHES.md` 另一处记 1668）。问题不是功能不够，而是三件事同时成立：

- 分层规则只写在文档里，AI 生成代码可以不断越层，规则没有执行力；
- 外设逻辑和 HAL、引脚、中断绑死，换板或拿到 PC 上做回归都困难；
- 主机 mock 再完整，也替代不了真实定时器时基、中断优先级和引脚复用。

目标因此定得很窄：让分层可执行、让外设 core 可移植可单测、让模型在真板上被对照验证。不追求一次把外设做全，也不追求检查器抓全所有坏味道。

## 过程：四个阶段

### 1. 规范仓：把“四层架构”变成可执行门禁

**为什么**：原工程的 `main.c` 已到 1669 行，规则写在文档里却挡不住新代码继续往里堆。**做了什么**：把 BSP/OSAL/components/common/glue 的依赖规则写成单文件 Python 检查器，3.3 增加忙等、硬编码引脚、长函数、字符串分发等语义规则，3.4.0 增加 `feature_gate`，3.4.1 移除 `bsp_`/`osal_` 前缀兜底。**结果**：检查器 3.4.1、28 项规则、50 个回归用例；模型仓和板端仓用 `CHECKER.lock` 锁版本，ERROR 进 CI 门禁，WARN 只提示。

### 2. 模型仓：把外设逻辑从 HAL 和引脚里剥出来

**为什么**：外设代码和芯片、引脚、中断绑在一起，无法在 PC 上回归，也没法换板复用。**做了什么**：公共 API 收进 `include/pm/`，芯片相关全部压到 port 层，核心逻辑用内存 mock 在主机跑单测；实现 GPIO、UART、SPI、I2C、ADC、PWM、音调、循迹、编码器、继电器、电机、舵机 12 类；v0.8.0 把定时器占用从各模块自行配置改成显式 claim 表。**结果**：tag `v0.8.0`（`0e56b1c`），`src+include` 41 个文件 221.6 KB，分层检查 0 ERROR/18 WARN；主机单测实跑 705 条断言、0 失败。

### 3. 板端仓：用真实硬件做对照验证

**为什么**：mock 证明不了真实时基、ISR 优先级和引脚复用；板端确实撞过 ARR 被覆盖、sonar 停用后 EXTI 仍使能这类只在硬件上出现的问题。**做了什么**：把模型 core 按 git blob 逐字并入板端仓，port 保留板级实现；把 `main.c` 从 1669 行拆到 86 行；接入电机、舵机、编码器、继电器、循迹、超声六条链；保留 ON/OFF 两种构建。**结果**：tag `v1.0.0` + GitHub Release，175 项主机断言，分层 0 ERROR/4 WARN，ON 35968/6048 B、OFF 35132/6024 B；六条外设链均通过人工验收（人眼/人耳判定），未做角度、距离、转速等定量测量，这类精度非本项目所需。

### 4. 协作仓：让并行会话有可查的记录

**为什么**：多个会话并行，ST-Link、串口、源码树和文档需要独占与交接记录，不能靠对话记忆。**做了什么**：建 `coordination/` 独立仓，任务卡写边界与验收，决策记录写取舍，资源表只登记物理独占资源。**结果**：24 条决策、15 张任务卡；关键取舍都能追到编号，例如 0009 PWM 时基、0011 行数闸门、0019 推送兜底、0024 文档口径更正。

## 成果与现状

核对时点 2026-11-21；HEAD 为各仓 `main`；体积为 git 跟踪文件合计。

### 四层架构规范与检查器

- **本地**：`2026-11-18/repo-hardening/work/firmware-four-layer-architecture`
- **远端**：`https://github.com/BiscuiTs2026/firmware-four-layer-architecture.git`
- **HEAD / tag**：`d62c226`，无 tag；`checker-version: 3.4.1`。板端 `CHECKER.lock` 已锁到 `d62c226`（3.4.1）；模型仓仍锁 3.3.1，原因写在其 `tools/CHECKER.lock` 末注。
- **用途**：四层架构的规范文本、可执行检查器、回归夹具和接入文档；给模型仓、板端仓当分层门禁，也可单独接入别的工程。
- **关键数字**：28 项检查（`docs/checker.md`）、50 个回归用例全过；检查器单文件 87,905 B，`rules.md` 41,787 B，仓跟踪体积约 300 KB。README 仍写“覆盖 21 项”，是 3.4.0 之前的旧口径。

### 外设通用模型库

- **本地**：`2026-11-18/peripheral-model/work`
- **远端**：`https://github.com/BiscuiTs2026/stm32-peripheral-model.git`
- **HEAD / tag**：`723a7ff`；`v0.8.0` → `0e56b1c`，另有 `v0.7.1`、`v0.7.0`。tag 之后只有 `README.md`、`docs/00-contract.md` 与 `tools/CHECKER.lock` 末注三处文档改动，代码未变。
- **用途**：契约优先的外设库。上层只依赖 `include/pm/`，换板只改引脚表，换芯片只换 port 目录，核心逻辑可在 PC 上用 mock 跑单测。
- **关键数字**：12 类外设；`src+include` 41 个文件 221.6 KB，`tests` 5 个文件 98.8 KB；跟踪体积约 15.3 MB（`third_party` 占大头）；分层检查 0 ERROR/18 WARN（本仓锁 3.3.1；升到 3.4.1 与复跑留独立一轮，原因见 `tools/CHECKER.lock` 末注）；主机单测实跑 705 条断言、0 失败。README 仍写 689 项，是更早口径；695 只是静态检索到的 `CHECK(` 文本数，两者都不再作为当前断言数。

### 板级验证固件

- **本地**：`2026-11-18/board-bringup/work`
- **远端**：`https://github.com/BiscuiTs2026/stm32f103-bringup.git`（公开）
- **HEAD / tag**：`f0b95dd`；`v1.0.0` → `91a4f49`，GitHub Release 于 2026-11-20 发布（`https://github.com/BiscuiTs2026/stm32f103-bringup/releases/tag/v1.0.0`）。tag 之后已有 6 笔提交：D26 收口 3 笔、`MOTOR force` 取证 1 笔、工具链可移植性 1 笔、检查器锁同步 3.4.1 1 笔。
- **用途**：上板验证台架，不是对外交付的库。它保留这块 KEYSKING 学习板的实测改动与证据，模型契约漂移时以模型仓为准。
- **关键数字**：175 项主机断言（`evidence/timebase-hosttest.log`）；分层检查 0 ERROR/4 WARN（`--glue-max-lines 86`；锁 3.4.1，同树 3.4.0/3.4.1 输出 8 行逐行相同）；`src/app/main.c` 86 行；ON 35968 B Flash/6048 B RAM（54.88%/29.53%），OFF 35132 B/6024 B（53.61%/29.41%）；`src+include` 87 个文件 290.3 KB，跟踪体积约 17.3 MB（`third_party` 为主）。

### 协作仓

- **本地**：`coordination`
- **远端**：`https://github.com/BiscuiTs2026/coordination.git`
- **HEAD / tag**：`5a5408e`，无 tag。
- **用途**：任务卡、决策记录、收件箱与资源占用表；不存放固件代码，只保存“谁在做什么、为什么这样定、哪些资源被占”。
- **关键数字**：24 条决策、15 张任务卡、3 条收件箱；跟踪体积约 121 KB。

**现状**：四个仓的 `main` 都与远端一致；板端仓是唯一有 GitHub Release 的仓，Release 对应 `v1.0.0`，不含 tag 后的 6 笔提交；模型仓 tag 后只有文档改动；检查器仓和协作仓没有 tag。

## 关键设计决定

### 四层架构：让“层”可以被机器判定

四层指 APP → components → OSAL → BSP；`common` 是与硬件无关的纯逻辑/契约叶子层，`glue` 是入口胶水角色，不算第五层。落到目录是：`platform/` 与 `src/port/`（BSP）、`src/osal/`（OSAL）、`src/core/` 与 `src/components/`（components）、`include/pm/`（common，只放纯类型、常量、原型）、`src/app/main.c`（glue）。检查器把越层调用、反向依赖、厂商类型泄漏、跨模块全局变量、ISR 阻塞、胶水层职责等做成 28 项规则；ERROR 是 CI 门禁，WARN 只打印、不判失败。

它是启发式检查，不是证明：宏间接展开、K&R 函数、`#if` 分支里的定义等都有已知漏报，仓里把这些盲区明确列出来，而不是假装能抓全。取舍是“先让规则可执行、可回归，再逐步补规则”，不追求一次完美。

行数闸门是单向棘轮：`main.c` 从 1669 行拆到 86 行，`--glue-max-lines` 只允许下调、不允许上调；86 是实测值，没有余量，再加一行就红。历史上涨过三次阈值（1280→1500→1700），每次都能“过关”，但结构没有变好，这条教训写进了决策 0011。

### 模型库：契约在外、实现在 port、核心可在 PC 上跑

`include/pm/` 不出现厂商类型；每个外设由“公共 API + port ops + 主机 mock”三件套组成。核心状态机不碰寄存器，port 只负责时钟、引脚、中断和寄存器细节；换板只改 `platform/stm32f103/board_f103c8.c` 的引脚表，换芯片只换一个 port 目录。

定时器是共享资源，v0.8.0 用固定 8 条的 claim 表管理：模块在 init 时声明 TIM/PSC/ARR/通道，兼容判据只有“同 PSC/ARR 且通道不重叠”；表满返回 `PM_ERR_NOMEM`。`pm_timer_claim_at()` 按 index 取回 `owner_id` 与配置，越界返回 `PM_ERR_RANGE`，用于现场查“谁占着”。

错误码分工是这套设计里最容易被误用的部分：

- `PM_ERR_CONFLICT`：共享资源被**不兼容配置**占用，重试不会成功；要么换配置，要么等对方 release。只表达表内冲突。
- `PM_ERR_BUSY`：同一对象/同一硬件实例重复 init；PWM 兄弟通道请求不同频率；或定时器已被**非本模型代码**启动/重配。前两种自己 release 或换通道可解，第三种要么停掉外部使用者，要么按 `PM_ERR_DISABLED` 处理。
- `PM_ERR_DISABLED`：功能被**有意关闭**，调用方不得当作可用，也不该重试。

v0.7.1 及之前把“外部代码占用定时器”误归到 `PM_ERR_CONFLICT`，v0.8.0 改成 `PM_ERR_BUSY`；接入方如果用 `== PM_ERR_CONFLICT` 判断“外部忙”，需要改判。这个语义分工是板端 ARR 被覆盖事故倒逼出来的，不是纸面设计。

### 板端：不是 demo，是对照验证台架

板端仓把模型 core 按 git blob 逐字并入，port 保留板级实现；组件层改调模型 API，串口回包文本尽量不变。这样模型仓的改动可以在真实固件里被对照，而不是只靠 mock。

六条外设链都通过了人工验收，证据形态不同：电机正反转与调速（寄存器读回 + 目视）、舵机五档角度与 sweep（目视）、编码器计数与左右方向（回包/目视）、继电器吸合/释放（电平读回 + 目视/听声）、循迹遮挡（回包/目视）、超声测距读数（回包）。蜂鸣器响与停、制动与滑行的区别、测距与计数并发也做过人工验收。验收方式是人眼/人耳判定；未做角度精度（到几度）、距离误差（到几厘米）、转速具体值等定量测量，这类精度非本项目所需。ON 构建带超声和故障注入诊断，OFF 构建是默认发布形态，两版体积都记录在案。

证据以寄存器读回、串口回包原文、人工目视/耳听为准。物理功能通过人工验收即可；未做定量测量不等于没验证。只有真正没跑过的分支才写“未验证”，这是板端仓和模型仓 README 的共同口径。

## 这个项目撞过什么

这些坑解释了上面的设计为什么长成这样，不是排错手册。

1. **PWM 时基不能只看表达式。** `SERVO_PSC` 原写成 `(1000000 / 1000000) - 1`，表达式恒为 0，本意降到 1 MHz，实际仍是 72 MHz 计数，输出变成 3.6 kHz/20.8 µs，舵机完全不动。改成 `PSC = 71` 后目视确认有动作。此后 PWM 契约要求按“定时器实际时钟 ÷ (PSC+1) × 1/(ARR+1)”反算频率与脉宽，再和回包比对（决策 0009）。

2. **I2C 命令触发型器件不能直接 repeated START。** AHT20 要“触发写 + STOP → 等 80 ms → 普通读”，转换才会开始；直接 repeated START 读到的是上一次结果。板端的 `AHTS` 就是保留的对照命令，用来现场演示这个差异。模型仓的固定单参数 I2C ops 无法在 80 ms 窗口里一直握着总线，所以 port 改成 STOP + 定时 + 普通 START，`repeated_start` 路径不上线（TECH_DEBT D21、契约 §12.3）。

3. **命令解析器的半行会污染下一条命令。** 页面发 `AHT` 没带行尾，再发 `STAT\r\n`，回包是 `ERR unknown=AHTAHTSTAT`：上一轮的半行和这一条拼在了一起。修法是 100 ms 空闲冲刷，以及把 AHT 改成非阻塞状态机（PATCHES §13）。

4. **`HELP` 文案不等于解析器实际识别的关键字。** `HELP` 里写“buzzer”，解析器只认 `buz`，照文案敲 `PWM buzzer 4000` 得到 `PWM err=usage`。`HELP` 是给人看的说明，命令表里的 `name` 才是解析依据；`MOTOR force` 这类隐藏诊断命令也不在 `HELP` 里（evidence INDEX §138）。

5. **胶水行数闸门不能靠抬阈值解决。** `main.c` 涨到 1669 行时，阈值从 1280 抬到 1500、再到 1700，检查器仍然 0 ERROR，但结构没有变好。决策 0011 把阈值冻结为“只降不升”，之后拆到 86 行；86 没有余量，再往 `main.c` 加行就必须先下沉。

6. **推送连续失败两次就停，不靠重试碰运气。** 默认走本机 `git push`；连续两次失败才进 MCP 兜底窗口。兜底通道会产生与本地不同的 commit hash，验收以远端 blob/tree 哈希与本地内容一致为准，不以提交 hash 为准（决策 0010、0019）。

## 已知限制与未验证项

### 仍开着的技术债（板端 `TECH_DEBT.md`）

| 条目 | 内容 | 状态 |
| --- | --- | --- |
| D14 | `pm_sonar_pulse()` 里仍有 TRIG 高电平忙等；因 `DIST_TIME_BASE_READY` 为 0，当前不可达。重开测距时要换成非阻塞实现 | 规则口径外、代码不可达，**未修复** |
| D21 | AHT20 触发后释放总线，80 ms 后普通 START；不是真正的 repeated START。固定单参数 I2C ops 无法保留拆前“握总线 80 ms”的线序 | **仍开放**，代码标注 `repeated_start` 不上线 |
| D22 | 检查器把 `adc_` 前缀的本工程组件函数误判为 SPL 调用，登记了 `arch-allow` | **待检查器补前缀白名单后撤销** |
| D23 | 每 500 ms 约 98 ms 被 OLED 整页 I2C 占住，期间按键零采样；短于约 100–118 ms 的点按可能整段丢失，两轮实测各丢 1–2 记 | **待处理，未排期** |
| D27 | `MOTOR force` 的 `err=precond` / `err=restore` 两条回包路径从未在板上触发；运行中注入 timer/remap 已实测且自洽 | **开放**，需调试钩子或调试器改 RAM 才能覆盖 |

### 仓库与文档层面的不一致

- **模型仓 `v0.7.0` tag 不自洽**：tag 指向 `4dd390a`，该提交的 README 写“当前版本 v0.7.0”，但版本表只到 v0.6，没有 v0.7.0 行；`v0.7.1` 是纯文档补丁（代码同 v0.7.0），用来补这个缺口。已发布 tag 不移动。
- **模型仓 README 断言数未同步**：README 仍写 689 项，`docs/02-changelog.md` 的 v0.8.0 记录与本地主机单测均为 705 条、0 失败；695 只是静态检索到的 `CHECK(` 文本数，不代表运行条数。以 705 为准。
- **检查器 README 旧口径**：README 写“覆盖 21 项”，`docs/checker.md` 已是 1–28 项；第 28 项 `feature_gate` 是 3.4.0 新增。
- **模型仓检查器版本落后**：`tools/CHECKER.lock` 仍是 3.3.1（`3c507b7`），板端已升到 3.4.1（`d62c226`）。模型仓不是漏改：`tools/CHECKER.lock` 末注写明升锁要重跑并重新确认 0 ERROR/18 WARN 基线，留独立一轮。
- **检查器 3.4.1 的行为变化**：第 9 项删掉按 `bsp_` / `osal_` 名字前缀判层的兜底，函数定义行也不再算调用。误报减少（APP 层自建同前缀本地函数不再报），但漏报面扩大：只声明没有实现的 `bsp_*` / `osal_*` 符号不再被第 9 项拦截。其余规则、严重级与默认开关不变。
- **板端 Release 与 HEAD**：`v1.0.0` 在 `91a4f49`，HEAD 已在其后 6 笔；Release 资产不含这 6 笔（D26 收口、`MOTOR force` 取证、工具链可移植性、检查器锁同步 3.4.1）。

### 已验收、未做定量测量与仍未验证

- 模型仓主机单测已在本地 Windows 实跑 705 条、0 失败；但作为 GitHub Actions 步骤尚未在 CI 执行；固件作业固定的 GCC 14.3.rel1 下载地址本地无法获取，同样未实测（模型仓 README）。
- 板端 `MOTOR force` 的 `err=precond` / `err=restore` 分支从未触发（D27）；这是防御路径，不等于已验证。
- 已通过人工验收、但未做定量测量的项目：电机正反转与调速、舵机五档角度与 sweep、蜂鸣器响与停、继电器吸合/释放（听声）、循迹遮挡、编码器计数与左右方向、超声测距读数、ADC 电位器满量程转动、制动与滑行的区别、测距与计数并发。ADC 电位器按 S7 判据于 2026-11-20 补测通过：`pot` 0→769→2464→3564→4095→3599→1459→0 覆盖满量程、两方向单调，`pot_mv` 与四舍五入式 `(pot*3300+2047)/4095` 逐点相符（板端 `evidence/MANUAL-CHECKS.md` M6、`evidence/manual-m6-pot.log`）；S7 拆分取证另记 OLED 第 4 行与最近一次 `ADC` 采样一致（`evidence/INDEX.md` §71、§74）。验收方式是人眼/人耳判定；未测角度精度（到几度）、距离误差（到几厘米）、转速具体值、电位器中间任意位置的定位精度、触点电阻/极性、带负载表现等，这类精度非本项目所需。
- 真正没跑到的硬件/接口：SPI 未接从机；只有 HAL 源与默认关闭的 `PM_DEMO_SPI`，本树没有 demo 实现（板端 `README.md` 外设表「SPI」行与「已知限制」节）。循迹只有单路，单路遮挡与全黑不可区分，这是传感器形态限制，不是未验收。

## 事实索引

路径相对工程根 `d:\All the work\TRAEwork\AI-STM32F1-1`。

| 事实 | 来源 |
| --- | --- |
| 检查器 3.4.1、28 项规则、50 个用例 | `repo-hardening/.../docs/checker.md`、`tests/run_tests.py`、`skill/scripts/check_layering.py` 版本头 |
| 模型契约、定时器仲裁、错误码语义 | `peripheral-model/work/docs/00-contract.md` §20 |
| 模型 tag 与断言数 | `peripheral-model/work/README.md`、`docs/02-changelog.md`、本地主机单测（705 条、0 失败） |
| 板端六条链、体积、HELP、验收方式 | `board-bringup/work/README.md`、`TECH_DEBT.md`、`PATCHES.md`、`evidence/INDEX.md` |
| 行数闸门只降不升 | `coordination/decisions/0011-main.c拆分与行数闸门冻结.md` |
| PWM 时基回算 | `coordination/decisions/0009-PWM预分频量纲教训.md` |
| 推送两次失败转 MCP、按内容验收 | `coordination/decisions/0010-推送与MCP通道政策.md`、`0019-推送兜底通道补充GitData.md` |
| HEAD、tag、远端一致性 | 各仓 git 元数据（HEAD、tag、`origin/main`），2026-11-20 核对 |
