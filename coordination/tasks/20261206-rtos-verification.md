# 20261206-rtos-verification

- 目标：补 FreeRTOS 栈余量、短时分帧、运行压力与 OFF 上板回归；只验正常功能和稳定性，不验精度。
- 可动：本任务证据、测试脚本、README/PLAN 和任务记录；除非实测暴露缺陷，不改固件。
- 不可动：已验证业务模式、FreeRTOS 配置、third_party、模型仓和用户媒体文件。
- 资源：ST-Link、COM11；当前 ON 固件 `5fe4395` 对应树。
- 验收：input/worker 栈余量有实测；串口分帧正常；soak 无挂死/错误计数增长；OFF 启动和模式正常后恢复 ON；结束 IDLE、PB5/PB9 低。
- 排除：RTC 长期漂移、测距/电位器/舵机角度等精度项目均不验收。

## 完成记录（2026-12-06）

- [x] hotplug 单次连接确认 worker/input TCB 与静态栈；300 s 压力后最小已观测余量分别为 1576/384 B，未见栈溢出。
- [x] 串口碎片、粘包、100 ms 空闲成帧、超长行丢弃与恢复全部通过，回包已完整写入 `serial-framing.log`。
- [x] 301528 ms soak：61 PONG、40 HELP、27 MODE ok，零命令错误、overflow 和 I2C 故障；OLED 1481 帧，104–510 ms。只证明本轮短时运行，不宣称长期稳定性或实时性上界。
- [x] OFF 56876 B 镜像烧录回读，五模式、RTC、I2C、OLED 正常，`DIST err=disabled` 符合配置；恢复 ON 57812 B 后 PING/DIST/I2C/OLED 正常。
- [x] 最终 IDLE，`GPIOB ODR=0x0000F810`，PB5/PB9 低，继电器与蜂鸣器关闭。
- 证据索引：`evidence/20261206-rtos-verification/INDEX.md`。本轮未改业务源码，未新增模型仓提交。
