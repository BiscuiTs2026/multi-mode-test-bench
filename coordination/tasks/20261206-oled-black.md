# 20261206-oled-black — OLED 黑屏诊断

## 目标

用户开始人工验收时真实 OLED 面板全黑。用当前 FreeRTOS ON 固件区分显示关闭、页面内容、I2C/初始化与供电/排线问题，恢复八行页面。

## 可动 / 不可动

- 可动：`evidence/20261206-oled-black/`、本任务卡、`coordination/resources/LOCKS.md` 本任务行；若证据定位到固件，再登记最小修复范围。
- 不可动：`third_party/`、`cubemx/generated/`、既有证据与他人任务卡；不触发蜂鸣器、继电器、电机或舵机。

## 依赖与验收

- COM11，115200 8N1；当前 FreeRTOS ON 固件。
- 先采集 `PING`、`I2C`、`OLED dump`，再执行 `OLED on`、暂停 live、`OLED test`，由用户确认是否看见测试图案。
- 只有用户目视或照片才能判真实面板恢复；串口 dump 和 I2C 成功不能代替。

## 停点

- 2026-12-06：初次 COM11 可打开但 PING/I2C/OLED dump 全无回应，复位抓包也无 banner（`serial-observe.log`、`serial-reset.log`）。
- SWD 目标电压 3.28 V，GPIOB ODR=0x00000010；FreeRTOS 符号地址内容不合法，Flash 向量 `20005000/08004285/...` 与当前 ON 镜像 `20005000/08000335/...` 不一致，确认板上原程序并非本次 FreeRTOS ON 镜像（`swd-read.log`、`rtos-current.log`、`flash-vectors.log`）。
- 已烧回 `build-20261205-freertos-on` 并回读成功；随后 PING/PONG、I2C=0x70/0x7A、八行 dump、OLED test ms=103、af/berr/to=0 全部恢复（`flash-current-on.log`、`serial-after-reflash.log`）。
- 用户目视确认当前为“黑白相间的格子图案”，证明 OLED 面板、供电、排线和 I2C 链路可显示；黑屏直接问题为板上原程序不是当前 FreeRTOS ON 固件，不是面板损坏。原固件来源与烧入时间无法由现有证据确认。
- 已发送 `MODE 0`、`OLED on`、`OLED live on`，串口恢复 IDLE 八行 live，周期 200 ms、整帧 104 ms、af/berr/to=0（`serial-recover.log`）；`safe-idle.log` 的 GPIOB ODR=`0x0000F810`，PB5/PB9 均低。
- 已完成，无业务代码修改，未提交、未推送。八行页面的美观、反白和残影仍按人工验收项目继续观察。
