# RGB R/B 映射修正证据（2026-12-06）

## 根因与修正

人工单通道实测：软件 R→PA6 实际蓝、G→PA7 绿、B→PB0 红。`rgb_dev.c` 保持公共 `r,g,b` 状态与命令不变，仅在 `apply()` 将 B 写 PA6/CH1、G 写 PA7/CH2、R 写 PB0/CH3。

## 门禁

- `host-tests.log` / `rtos-host-tests.log`：717 + 69 = 786 checks，0 failure。
- `build-off.log`：Flash 56876 B（86.79%），RAM 10856 B（53.01%）。
- `build-on.log`：Flash 57812 B（88.21%），RAM 10880 B（53.13%）。
- `layering.log`：0 ERROR / 4 条既有 ISR WARN；`git diff --check` 无 whitespace error。
- `flash.log`：ON HEX 57812 B，`Download verified successfully`。

## 人工复验

- `visual-repeat.log`：进入 M2 默认黄（R+G），再依次 R/G/B；用户实测为黄→红→绿→蓝，最后 IDLE 蓝。
- `m1-red.log`：500 ms 报警窗口内 alm/out/rgb=1；用户确认报警红色、恢复 IDLE 蓝色；结束 PB5=0、buz=off。
- 最终安全回读见 `safe-idle.log`，GPIOB ODR 连续三次应为 `0x00000010`（以文件实际值为准）。
