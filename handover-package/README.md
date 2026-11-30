# 交付包：STM32F1 四层架构与外设模型

## 这个包是什么

这是这一系列项目第一个项目沉淀出的可复用底座，打包给第二个项目的 Agent 读。

包里有两份正文：`PROJECT-OVERVIEW.md` 说明这个项目做了什么、为什么这样设计、撞过哪些坑；`LESSONS-LEARNED.md` 是抽掉项目细节后的通用经验。另有四份协作模板，供第二个项目直接启用任务卡、收件箱、决策记录和资源表。

包里不含固件源码、构建产物和上板日志。这些东西会随提交变化，正确做法是按下面的远端地址取最新发布版本。

本包写于 **2026-11-21**，四仓锚点是当时的 HEAD。之后若有新提交，一律以仓库当前 HEAD 与 tag 为准，包里的话不作数。

## 给谁读、按什么顺序读

给第二个项目的 Agent 读，也给人读。

1. 先读本文件，知道包里有什么、哪些口径会误导。
2. 再读 `PROJECT-OVERVIEW.md`，建立项目全貌：成果、四个仓、关键设计决定、限制清单。
3. 后读 `LESSONS-LEARNED.md`，开工前通读，动手时按章节对照。
4. 需要启用协作流程时，从 `templates/` 复制对应模板到新项目的协作仓。

`PROJECT-OVERVIEW.md` 是事实说明，`LESSONS-LEARNED.md` 是行为建议。两者冲突时，事实以概览和仓库证据为准。

## 包内清单

```
handover-package/
├── README.md                     本文件：包说明、锚点、口径问题
├── PROJECT-OVERVIEW.md           项目概览：做了什么、怎么做的、限制
├── LESSONS-LEARNED.md            经验教训：跨项目通用的做法与禁忌
└── templates/
    ├── task-card_TEMPLATE.md     任务卡模板（来源 coordination/tasks/_TEMPLATE.md）
    ├── inbox_TEMPLATE.md         收件箱模板（来源 coordination/inbox/_TEMPLATE.md）
    ├── decision_TEMPLATE.md      决策记录模板（来源 coordination/decisions/_TEMPLATE.md）
    └── resource-LOCKS.md         资源占用表（来源 coordination/resources/LOCKS.md）
```

## 四个仓的锚点

| 仓名 | 远端地址 | 当前 HEAD | tag | 检查器版本 | 模型库版本 |
| --- | --- | --- | --- | --- | --- |
| 四层架构规范与检查器 | `https://github.com/BiscuiTs2026/firmware-four-layer-architecture.git` | `d62c226` | 无 | 3.4.1（本仓即检查器源；28 项规则、50 个用例） | — |
| 外设通用模型库 | `https://github.com/BiscuiTs2026/stm32-peripheral-model.git` | `723a7ff` | `v0.8.0` → `0e56b1c`；另有 `v0.7.1`、`v0.7.0` | 3.3.1（`tools/CHECKER.lock`，`3c507b7`；末注说明升锁留独立一轮） | `v0.8.0`（`0e56b1c`） |
| 板级验证固件 | `https://github.com/BiscuiTs2026/stm32f103-bringup.git` | `f0b95dd` | `v1.0.0` → `91a4f49` | 3.4.1（`tools/CHECKER.lock`，`d62c226`；复跑 0 ERROR / 4 WARN，与原基线逐行相同） | `v0.8.0` 已逐字并入 |
| 多会话协作区 | `https://github.com/BiscuiTs2026/coordination.git` | `5a5408e` | 无 | — | — |

上表的 HEAD、tag 与远端地址核对于 **2026-11-21**。

## 两个活仓库，不是冻结依赖

`firmware-four-layer-architecture` 与 `stm32-peripheral-model` 会持续更新，第二个项目同样有责任改它们，不要把当前版本当成冻结依赖。

使用中遇到契约不够用、检查器误报、端口缺能力、文档说不清，正确做法是回到对应仓修改、发新版本，再更新接入方的锁文件与 changelog；不要在新项目里打补丁、拷一份私有分支，或绕过检查器。改动要能追溯到具体问题和证据，不做“顺手优化”。

新项目要在自己的 README 或锁文件里记下所用版本：检查器记 `CHECKER.lock`，模型记 tag 或提交；升级时写清为什么升。

## 没有放进包里的东西，以及为什么

- **三个 git 仓与协作仓的源码树**：复制进来会脱离提交历史，后续在包内改动还会造成版本漂移。按上面的远端地址取最新发布版本，需要追溯时直接看原仓历史。
- **构建产物、固件 hex、map 文件**：每次构建都会变，体积也大。需要时在板端仓按 README 重新构建。
- **上板抓包与人工验收原始记录**：在板端仓的 `evidence/` 目录，随仓库版本一起演进，不在包里冻结一份。
- **工具链、SDK、CubeMX、驱动**：属于本机环境，按各仓 README 的版本要求安装，不随包分发。
- **协作仓的现有任务卡与决策记录**：那是第一个项目的执行痕迹，第二个项目应当新建自己的记录，只带走模板。

## 已知口径问题

这几条会直接误导读文档，先看清再动手。

### 1. 工程根 `AGENTS.md` 的 `.ioc` 旧说法已更正

`AGENTS.md` 早期写“.ioc 是外设配置唯一来源”，但本工程没有 `.ioc` 文件，是手写初始化工程。该口径已更正：工程根 `f15bf2b`（`AGENTS.md`）、`0e42d8f`（`PLAN.md`），协作仓决策 0024（`5a5408e`）。推送成功的依据是 push 输出的 `f15bf2b..0e42d8f`；本轮远端哈希比对因网络连续失败未完成，不能写成“已核对”。引脚与外设事实以 `HARDWARE.md` 附录 B 和板端 `platform/stm32f103/board_f103c8.h` 为准，不要按 `.ioc` 去找配置。

### 2. 模型仓 `v0.7.0` tag 内容不自洽

`v0.7.0` 指向 `4dd390a`，该提交的 README 写“当前版本 v0.7.0”，但版本表只到 v0.6，没有 v0.7.0 行。`v0.7.1` 是补这个缺口的纯文档补丁，代码同 `v0.7.0`。接入时以 `v0.8.0`（`0e56b1c`）为准，不要从 `v0.7.0` 起。

### 3. 板端 `v1.0.0` tag 与 HEAD 的关系

`v1.0.0` 打在 `91a4f49`，当前 HEAD `f0b95dd` 在其后 6 笔，主要是文档收口、`MOTOR force` 取证、工具链可移植性与检查器锁同步，功能等价。取发布版看 tag，核对最新状态看 HEAD，两者不要混用。

### 4. 验收状态分三档，不能混写

本轮已上板验证，六条外设链（电机、舵机、编码器、继电器、循迹、超声）均通过人工验收；ADC 电位器、蜂鸣器、制动与并发另测通过。SPI 仍未接从机。具体分三档：

- **已通过人工验收**（人眼/人耳判定）：电机正反转与调速、舵机五档角度与 sweep、蜂鸣器响与停、继电器吸合/释放、循迹遮挡、编码器计数与左右方向、超声测距读数、ADC 电位器满量程转动、制动与滑行的区别、测距与计数并发。
- **已验收、但没做定量测量**：角度精度（到几度）、距离误差（到几厘米）、转速具体值、电位器中间任意位置的定位精度、触点电阻/极性、带负载表现。这些精度不是本项目所需，不能据此写成“未验证”。
- **真没验**：SPI 未接从机，只有 HAL 源与默认关闭的 `PM_DEMO_SPI`，本树没有 demo 实现。另有 `MOTOR force` 的 `err=precond` / `err=restore` 两条防御分支未触发、模型仓 CI Actions 与 GCC 14.3.rel1 下载未实测，详见概览的限制章节。

### 5. 文档里的旧数字

模型仓 README 仍写 689 条断言，实测为 705 条、0 失败；695 只是静态检索到的 `CHECK(` 文本数。检查器 README 仍写“覆盖 21 项”，`docs/checker.md` 已是 28 项。引用数字前先看当前仓里的实测记录。

### 6. 检查器 3.4.1 的行为变化

3.4.1 删掉了按 `bsp_` / `osal_` 名字前缀判层的兜底，函数定义行也不再算调用。两条后果都要知道：APP 层自建同前缀本地函数不再误报（误报减少）；只声明没有实现的 `bsp_*` / `osal_*` 符号，函数索引找不到定义，第 9 项不再拦截（漏报面略扩）。其余规则、严重级与默认开关不变。板端用 3.4.1 复跑与原基线一致：同树 8 行输出逐行相同，`0 ERROR / 4 WARN`。

## 模板怎么用

| 模板 | 用途 | 落到新项目的位置 |
| --- | --- | --- |
| `task-card_TEMPLATE.md` | 开工前建卡，写目标、边界、依赖、验收 | `coordination/tasks/<task-id>.md` |
| `inbox_TEMPLATE.md` | 跨任务或跨会话的变更申请与结论 | `coordination/inbox/<时间>-<发件>-to-<收件>.md` |
| `decision_TEMPLATE.md` | 记录取舍，编号顺延，不改历史 | `coordination/decisions/NNNN-短标题.md` |
| `resource-LOCKS.md` | 只登记物理独占资源，收工删自己那行 | `coordination/resources/LOCKS.md` |

## 版本核对

本包所有数字与哈希核对于 **2026-11-21**。核对方法：

- HEAD：各仓 `git rev-parse --short=7 HEAD`。
- tag：各仓 `git tag --points-at HEAD` 与 `git describe --tags`。
- 远端：各仓 `git remote get-url origin`。
- 检查器版本：仓内 `CHECKER.lock` 与 `docs/checker.md`。
- 断言数：模型仓主机单测实跑结果，不取 README 旧文案。

如果包内文字与仓库现状不符，先信仓库里的代码、锁文件和上板证据，再回来改文档。
