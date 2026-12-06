# OLED 启动动画与冷启动恢复证据（2026-12-06）

## 范围

- CH1116 完整初始化重试与 `OLED ON/SHOW` 恢复均复用同一序列，包含 `A1/C8` 方向配置。
- 启动前同步播放 `multi-mode-test-bench`、`BOOTING` 和 10 格进度条；最终每步 200 ms，暖启动日志计时约 2.01 s。
- 最多 3 次完整初始化 + 动画写入，失败间隔 100 ms；全部失败时不开启 live。
- 不修改 FreeRTOS 任务、其他模式页面或 RGB R/B 映射。

## 主机与构建

- `host-tests-final.log`：717 checks，0 failure。
- `rtos-host-tests-final.log`：69 checks，0 failure；合计 786。
- NACK 注入验证首次 init 失败不被记为已应用；reinit 重发完整 26 字节序列。
- `build-off-final.log`：Flash 56860 B（86.76%），RAM 10856 B（53.01%）。
- `build-on-final.log`：Flash 57796 B（88.19%），RAM 10880 B（53.13%）。
- `layering.log`：锁一致，0 ERROR / 4 条既有 ISR WARN。
- `dynamic-symbols.log`：未匹配 `malloc/free/_sbrk`；`diff-check-final.log` 无 whitespace error。

## 上板

- `flash-on-final.log`：ON HEX 57796 B，`Download verified successfully`。
- `warm-boot-final.log`：完整 init 成功，启动页八行与 100% 进度可见，约 2.01 s 后进入 IDLE；后续 OLED 整帧约 104–105 ms，温湿度正常。
- 用户实测 **5 次真实断电约 10 s 再上电均正常**：自动播放动画、方向正常、结束进入 IDLE。
- `after-cold5.log`：PING、RTC、PARAM、I2C 与八行均正常；最后一次启动累计 `af=1`，连续读取不增长。五次未逐次抓启动日志，不据此断言具体重试次数。
- 用户随后用 KEY1 实测新固件 IDLE/M1/M2/M3/M4 循环切换正常。
- `safe-idle.log`：IDLE、PB5=0、buz=off、motor stop/0%；GPIOB ODR 三次均 `0x00000010`，PB5/PB9 为低。

## 限制

- 动画在 FreeRTOS 任务启动前同步执行，期间不处理命令；不能作为任务并发证据。
- 长期 RTC 精度、任务 stack high-water mark 和长期调度 soak 不在本任务内。
- RGB R/B 物理对调已在后续 `20261206-rgb-map` 修正并人工复验。
