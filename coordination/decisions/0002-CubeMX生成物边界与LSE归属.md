# 决策记录 0002：CubeMX 生成物边界与 LSE 归属

| 字段 | 内容 |
| --- | --- |
| 编号 | 0002 |
| 日期 | 2026-11-30 |
| 状态 | 有效 |
| 相关任务 | 20261130-baseline |

## 决定

`cubemx/multi_mode_test_bench.ioc` 是时钟/外设/引脚的配置来源；`cubemx/generated/` 的 CubeMX 生成物只作独立试验和 diff 参考，不进固件验证表，也不得覆盖手写平台层。LSE 32.768 kHz 的初始化由手写平台层负责，不因生成物缺失而删除 `.ioc` 中的 LSE 声明。

## 理由

- CubeMX 6.19 的 STM32F103C8 数据库缺少 `VP_RIF_VS_RIF1`，RTC 无法实例化，生成的 `SystemClock_Config` 不含 LSE；PC13 配 GPIO 还会报一条非致命导入错误；
- 手写平台层已经承担实际时钟树初始化，生成物只适合做对照；
- 固件验证表只能登记本树实际编译、运行、上板的结果，生成物本身不是验证；
- 保留 `.ioc` 的 LSE 声明，保证换工具或升级 CubeMX 后仍能恢复完整时钟配置。

## 影响面

- 受影响的任务 / 工作区：`20261130-baseline`、后续 CubeMX diff/合并任务；
- 需要同步修改的文件：`HARDWARE.md`、`PLAN.md`、`AGENTS.md`、`cubemx/multi_mode_test_bench.ioc`；
- 生成物目录：`cubemx/generated/`（只读参考，Drivers 可重新生成）；
- 推翻的记录编号：无。
