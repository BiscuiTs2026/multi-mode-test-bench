# FreeRTOS 实装证据索引（2026-12-05）

任务卡：`coordination/tasks/20261205-freertos.md`。本任务未提交、未推送。

## 内核与运行时

- 官方 `FreeRTOS/FreeRTOS-Kernel` **V10.6.2**；annotated tag 对象 `07055b94bac48f5808f005f22099d9a4337936f3`，源码提交 `18ed8886fe3eed9dbe433a82cdc62ce5dc0315eb`。
- 原样 vendor 到 `third_party/FreeRTOS-Kernel/`，只编译 `tasks.c`、`queue.c`、`list.c` 与 `portable/GCC/ARM_CM3/port.c`；MIT 许可见该目录 `LICENSE.md`。
- 固件始终定义 `PM_OSAL_FREERTOS=1`，1 kHz 抢占式调度，静态分配开启、动态分配关闭，无 heap、无软件定时器。host 测试继续使用确定性 OSAL，不链接 RTOS。
- `input`：128 words，优先级 2，每 5 ms 服务按键和编码器；`worker`：512 words，优先级 1，每轮让出 1 ms，承载串口、传感器、OLED、模式、心跳和 `hb`；idle 为 128 words。
- OSAL 用两个固定静态信号量槽覆盖两路 UART 等待；调度器运行后由 `xSemaphoreGiveFromISR()` 唤醒，启动前使用标志位与 1 ms 等待，不调用阻塞 RTOS API。FreeRTOS 类型不暴露到 `include/pm/`。

## 构建与静态门禁

| 项 | 本次结果 | 文件 |
| --- | --- | --- |
| OFF 构建 | text/data/bss = 55996/480/10376；linker Flash 56480 B（86.18%），RAM 10848 B（52.97%） | `build-off.log`、`size.log` |
| ON 构建 | text/data/bss = 56944/480/10400；linker Flash 57428 B（87.63%），RAM 10872 B（53.09%） | `build-on.log`、`size.log` |
| 主机测试 | 原套件 556 checks / 0 failure；新增 RTOS 并发边界套件 69 checks / 0 failure；合计 625 | `host-build.log`、`host-tests.log` |
| 分层检查 | checker 3.4.1 锁通过；0 ERROR / 4 既有 ISR WARN；`--glue-max-lines 86` | `layering.log` |
| RTOS 符号 | 含 `xTaskCreateStatic`、`vTaskStartScheduler`、`xPortSysTickHandler`、`xQueueGiveFromISR`、`xTickCount`、`pxCurrentTCB` | `rtos-symbols.log` |
| 动态分配符号 | 未匹配 `malloc` / `free` / `_sbrk` | `dynamic-symbols.log`（空文件） |

新增主机套件覆盖按键消抖、计数读取/清零、队列满、出队期间注入事件，以及 dispatch/UART 输出不在临界区内。链接器保留 libc_nano 未实现系统调用与 RWX LOAD segment 警告；项目编译无新增警告。

## 烧录与上板

| 文件 | 已实测内容 |
| --- | --- |
| `flash.log` | ON HEX 57428 B；STM32CubeProgrammer 2.24.0 回读 `Download verified successfully`，随后软件复位；目标电压 3.28 V |
| `serial-boot.log` | 启动 banner、AHT 从占位到约 2 s 出数、IDLE 八行；常规整帧 104–105 ms，`af=0 berr=0 to=0` |
| `serial-modes.log`、`commands.txt` | IDLE/M1/M2/M3/M4 五模式八行 dump；M1/M2/M4 选择路径由统一 `EVENT` 入口复放；结束 `MODE enter=IDLE` |
| `scheduler.log` | 多次调试器采样中 `pxCurrentTCB` 在 worker TCB `0x200023EC` 与另一 TCB `0x200023AC` 间变化，证明内核运行并发生任务上下文切换 |
| `serial-stress.log`、`commands-stress.txt`、`serial-stress.ps1` | 无间隔发送 12 条 HELP + PING + STAT + MODE 0：12 个 `HELP=list commands`、独立 `PONG`、1 个 STAT、1 个 `MODE ok`；无 `CMD drop=overflow`、无 ERR/挂死 |
| `safe-idle.log` | `GPIOB ODR` 地址 `0x40010C0C` 连续三次均为 `0x00000010`，PB5/PB9 均为低 |

`scheduler.log` 的多次独立 Programmer 连接会发生复位，不能把其中的 `xTickCount` 拼成连续单增序列；本项只据此确认任务切换，不宣称长期调度稳定性。压力期间出现一次 `OLED live ok ms=1351`，其余恢复到约 104 ms，始终 `af=0 berr=0 to=0`；该日志不构成实时性上界证明。采集脚本会按 100 ms 块拆分长串口输出，不能仅凭日志换行判断固件文本损坏。

本轮未压低 M1 阈值，未主动触发继电器或蜂鸣器。

## 未闭环

- 物理短按、旋钮和编码器按键未由人操作；input 任务物理响应未验证，选择路径使用 `EVENT` 复放。
- 已配置栈溢出钩子，但未读取 stack high-water mark；长期调度稳定性与实时性上界未量化。
- 真实 OLED 面板的布局美感、400 ms 局部反白闪烁、标签稳定与无残影/黑屏仍待用户目视；dump 不替代视觉验收。
