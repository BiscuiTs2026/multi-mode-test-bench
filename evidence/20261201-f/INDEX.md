# 2026-12-01 上板验证日志（阶段 E 收口）

板卡：STM32F103C8T6 学习板；ST-Link V2J48S7；USART2 调试口 = `USB-Enhanced-SERIAL CH343 (COM11)`，115200 8N1。

## 烧录

本机未安装 `STM32_Programmer_CLI`（`Get-Command` 与注册表均无），改用 **xPack OpenOCD 0.12.0** 经 ST-Link 烧录并校验：

```
program "D:/All the work/TRAEwork/AI-STM32F1-2/build-off-e1/pm_f103_demo" verify reset exit
```

结果：`** Programming Finished **`、`** Verified OK **`（`flash-verify.log`）。烧录镜像为 OFF 默认版，Flash 41000 B / RAM 6592 B。

## 串口证据（`serial.log`）

复位后抓到的原文要点：

- banner：`multi-mode-test-bench`、`core clock = 72000000 Hz`、`USART2 115200 8N1, command channel ready`、`BT USART3 9600 8N1, command channel ready`；
- `MODE enter=IDLE`；
- `TEL` 1 Hz：`seq=1 up=101 ... rh10=-1 t10=-1 ntc=2276 pot=4095` → `seq=3 up=2101 ... rh10=593 t10=209 ...`（AHT 在约 2 s 后出数）；
- `TIME y=2026 mo=1 d=1 h=0 mi=0 s=18 wd=3 epoch=820540818 up_ms=3205 boot=2`；
- `SET ok tel=500` → `GET tel=500`；
- `MODE exit=IDLE` / `MODE enter=RUN` / `SET ok mode=1`；
- `EVENT ok`；
- `ADC pot=4095 pot_mv=3300 ntc=2277 ntc_mv=1835 vref=3300`；
- `AHT ok rh=59.5 t=20.9 raw=18 98 87 25 AD CF rst=0`；
- `HELP` 共 23 行（新增 TIME/TIMESET/PARAM/MODE/SET/GET/TEL/EVENT）；
- `OLED live ok ms=98 col=2 af=0 berr=0 to=0` 连续出现，说明整页 8 页 I2C 在约 98 ms 内完成、200 ms 周期有余量。

调试中修掉两处实机问题，均已重新烧录复测：

1. 遥测周期用无符号比较导致 `next=now+period` 立刻回绕，1 Hz 变每循环一帧（首次抓包 88 KB）；改为有符号差 `(int32_t)(now-next) >= 0`；
2. RTCEN 可能跨复位保留而计数器仍是上电垃圾（首次 `TIME` 回 2058）；BKP layout 升到 2，并在 magic/layout 不匹配时用 2026-01-01 播种一次。

## LSE / RTC / BKP 寄存器（`openocd-lse.log`）

```
BDCR=0x8103        # LSEON=1, LSERDY=1, RTCSEL=LSE(01), RTCEN=1
RTC_CRL=0x29       # RTOFF=1, RSF=1
CNT_H=0x30e8  CNT_L=0x7607
CNT_H2=0x30e8 CNT_L2=0x7608   # 1.1 s 后 +1，1 Hz 走时
BKP_DR1=0xa5c3  BKP_DR2=0x2  BKP_DR3=0x2
```

结论：LSE 32.768 kHz 起振并作为 RTC 时钟源；RTC 秒计数递增；BKP magic/layout/boot 跨复位保持（boot=2）。

## 未验证 / 限制

- `STM32_Programmer_CLI -v` 未执行（工具未安装），用 OpenOCD `verify` 代替；
- OLED 四行内容只通过同源 `TEL` 数据核对，**面板像素/残影未拍照或目视验收**；
- USART3 蓝牙物理链路未接，分帧只验证到 USART2 实机 + 主机断言；
- BKP 只在复位后保持，**断电/VBAT 保持未验证**；
- AHT20/ADC 读数链路通，但温湿度与电位器的物理标定未做；
- 推送：本地网络到 github.com:443 连接超时（直连与 127.0.0.1:10808 均失败），未推送。
