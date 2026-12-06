# 20261206-manual-acceptance — 当前固件逐项人工验收

## 目标

在用户配合下逐项验证当前 FreeRTOS ON 固件的 OLED、五模式、物理输入、传感器、通信、执行器、RTC/BKP 与 FreeRTOS 运行成果。一次只进行一项，机器证据与人工目视/耳听结论分开记录。

## 可动 / 不可动

- 可动：`evidence/manual-20261206/`、本任务卡、资源锁本任务行；发现缺陷时另登记最小修复范围。
- 不可动：`third_party/`、`cubemx/generated/`、既有证据与他人任务卡。
- 蜂鸣器只允许 `M2 BUZ 100` 或受控 ≤500 ms 告警窗口；结束必须 `MODE 0`，PB5/PB9 为低。

## 依赖与验收

- 当前 `build-20261205-freertos-on` 固件；COM11 115200 8N1。
- 无模块或无法观察的项目记 NA，不记 PASS；串口 dump 不代替真实面板目视。
- 每项保存串口日志；需要视觉/声音的项目记录用户原话，必要时补照片或视频。

## 进度

- [x] 01 OLED IDLE 八行显示。用户回复“应该是正常的”并提供照片 `01-oled-idle.jpg`；照片可见八行完整清晰、无裁字/重叠，串口 `01-oled-idle.log` 为 live 200 ms、整帧约 104 ms、I2C 0x70/0x7A、af/berr/to=0。
- [ ] 02 五模式页面、固定色与选中值反白。M1 已由用户目视确认“目前也没有问题”，原视频 `02-m1-page.mp4` 留档；当前工具无法解析视频，不把工具判读取代用户目视。M2 页面与 SERVO 反白由用户“第4项正常”确认，`04-m2-state.log` 显示电机停止、继电器关闭、蜂鸣器 READY；M3 页面由 `06-key1-to-m3.log`、`06-m3-state.log` 和用户“第6项正常”确认；M4 日期/走时/星期四/HOUR 反白由 `09-m4-state.log` 和用户“第9项正常”确认；KEY2 时/分切换由“第10项正常”确认；`11-m4-hour-edit.log` 记录小时 00→01→02→01→00、enc 回 0，用户“第11项正常”。
- [ ] 03 KEY1/KEY2。M1 KEY2 已通过：用户连续 20 次物理按压并确认无异常，`03-m1-key2-retry.log` 抓到 20 个 pressed 及对应 released，sel 在 T/RH/N/P 间循环，alm/out=0。KEY1 单次 M1→M2 已由 `04-key1-to-m2.log` 和用户“第4项正常”确认；M2 KEY2 选择由 `05-m2-key2.log`、`05-m2-state.log` 和用户“第5项正常”确认，最终回 SERVO，mo=stop/rly=0/buz=0；M4 KEY2 时/分切换由用户“第10项正常”确认；`12-key1-to-idle-retry.log` 明确记录 KEY1 pressed 和 M4→IDLE。KEY1 的 M3→M4 单段仍待补测。
- [x] 04 编码器旋转与按键。旋转：`07-enc-baseline.log` 清零，`07-enc-rotate.log` 记录 0→20→16→12→7→4，`07-enc-final.log` 回 0，用户“第7项正常”；按键：用户观察到 M3→M4，`08-enc-button-retry.log` 首个 TEL 已为 mode=4 且 ev 602→603，符合 mode_dev 中“除 M2 外切下一模式”的设计；500 ms 轮询未直接抓到 btn=0 电平，但功能响应已实测。
- [x] 13 AHT20 哈气响应：`13-aht-breath.log` 湿度约 54.0→81.3%、温度约 20.9→23.8℃，OLED/TEL 更新；高频命令产生的 busy oled/pending 另行注明，I2C af/berr/to=0。
- [x] 14 NTC 手指响应：`14-ntc-finger.log` 原始值约 2311→1916，OLED/TEL 更新。
- [x] 15 电位器双向响应：`15-pot-turn.log` 约 2447→4095/3300mV，`15-pot-reverse.log` 反向降至 4024、末值 3928；仅记双向和高端满量程，不宣称完整线性度。
- [x] 16 循迹遮挡：`16-track-cover.log` 两次 raw=0 后恢复 1，TEL trk=0→1。
- [x] 17 超声动态：`17-sonar-hand.log` 手掌移动产生约 2～101.8cm 连续变化；仅记动态响应，不记尺子绝对精度。
- [x] 18 BLE PING：用户使用电脑 BLE 串口助手连接 DX-BT24，`18-ble-ping.png` 明确记录两次 PING 4 Bytes / PONG 6 Bytes；COM11 调试日志未显示镜像，不把其缺失误判为 BLE 失败。
- [x] 19 BLE MODE 3 / M3：`19-ble-mode3.png` 记录 MODE ok 和 M3 stat dist=23 trk=1 enc=0，用户确认 OLED 同步 M3。
- [x] 20 BLE HELP：`20-ble-help-a.png`、`20-ble-help-b.png` 拼接后从 HELP 到 EVENT 完整；253/208 Bytes 分块不记丢字。
- [x] 21 BLE 断开重连：用户“第21项正常”，重连 PING/PONG、MODE 0 和 OLED IDLE 正常。
- [x] 22 RGB：原单通道日志确认仅 R/B 对调；`20261206-rgb-map` 已修正并烧录。用户复验 M2 默认黄、R 红、G 绿、B 蓝，M1 报警红、IDLE 蓝均正确。
- [x] 24 M1 报警：`24-m1-alarm.log` 500ms 窗口内 alm=1/out=1/rgb=1，结束 alm=0/out=0、PB5=0、buz=off；用户“其他都是正常”。
- [x] 23 执行器基本动作：用户在 M2 测试期间确认舵机、电机和蜂鸣器均能正常工作；只记基本动作，不扩展为角度/转速/频率精度。安全回读随后留档。
- [x] 26 RTC：`26-rtc-set.log` TIMESET epoch 成功，2026-12-06 11:09:15、wd=6/SUN，用户目视正常；首次日期字符串按协议正确返回 TIMESET err。
- [x] 27 复位保持：`27-bkp-before/after.log`，PARAM 12345、RTC 连续、boot 1→2。
- [x] 28 断电保持：用户断主电源约10s后重上电；`28-power-after.log` boot=3、param=12345、RTC 11:12:03→11:13:17 连续。
- [x] 29 OLED 冷启动：原故障留档后已由 `20261206-oled-boot` 修复；完整初始化 + 动画有界重试，ON/SHOW 恢复也重发方向序列。用户实测新固件 5 次冷上电均正常，KEY1 五模式循环正常。
- [ ] 后续完成串口分帧、任务栈/压力/OFF 回归和最终安全状态。
