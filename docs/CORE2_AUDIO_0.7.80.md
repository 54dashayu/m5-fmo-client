# Core2 for AWS 音频实现（0.7.80-core2aws 开发线）

本文件记录 Core2 移植的音频路径、与 M5Stack 官方出厂固件的对照，以及实机验收结论。
官方出厂固件是本硬件的权威参考：`m5stack/Core2-for-AWS-IoT-Kit/Factory-Firmware`。

## 1. 官方实现（对照基准）

| 部件 | 官方做法 | 出处 |
| --- | --- | --- |
| 扬声器 I2S | `I2S_NUM_0`，MASTER+TX，16 bit，`I2S_CHANNEL_FMT_ONLY_RIGHT`，标准 I2S，44100 Hz | `components/core2forAWS/speaker/speaker.c` |
| 扬声器引脚 | BCK=GPIO12，LRCK=GPIO0，DATA_OUT=GPIO2 | 同上 |
| 功放使能 | `Core2ForAWS_Speaker_Enable(1)` → `Axp192_SetGPIO2Level(1)`：**AXP192 0x94 的 bit2**，同时 0x92 的 bit[2:0]=0（输出） | `components/core2forAWS/core2forAWS.c`、`axp192/axp192.c` |
| 麦克风 | PDM RX，`I2S_NUM_0`，CLK=GPIO0，DIN=GPIO34，16 bit，MONO，44100 Hz | `components/core2forAWS/microphone/microphone.c` |

## 2. 本移植的取舍

| 项 | 我们的实现 | 与官方差异的原因 |
| --- | --- | --- |
| 麦克风 | I2S0 PDM，CLK=GPIO0，DIN=GPIO34，16 kHz，16 bit | 引脚与官方一致；16 kHz 已足够覆盖 8 kHz 语音协议，省 CPU 与内存 |
| 扬声器 | **I2S1**，MASTER+TX，16 bit，右声道单发（`slot_mask=I2S_STD_SLOT_RIGHT`），24 kHz | ESP32 的 PDM RX 只能在 I2S0，故扬声器让到 I2S1；24 kHz 是 8 kHz 语音的 3 倍上采样输出 |
| 功放使能 | `axp192_set_speaker()`：0x92 bit[2:0]=0，再按需置/清 0x94 bit2 | 与官方寄存器语义完全一致 |

引脚：BCK=GPIO12、LRCK=GPIO0、DOUT=GPIO2、DIN=GPIO34，与官方相同。

## 3. 实机结论（2026-12-14，Core2 for AWS / ESP32-D0WDQ6-V3）

- 证书与中继：BH1JSS 体系签发，`provider=bh1jss`、`certificateValid=true`，呼号 `BH7JAG`、设备 UID `17910118`、显示 `M.BH7JAG`，`relay=中继认证成功`。
- 双向语音：上行可被 AI 语音助手正确识别并回复，下行语音可闻。
- 本机测试音：`op=tone` 触发 1 kHz 测试音，`pcmSamplesWritten` 递增、`outputErrors=0`。
- 声道：右声道单发可用；**曾用 32 bit + 左声道单发，完全无声**——位宽与槽位必须按官方 16 bit 处理。

## 4. 踩过的坑

1. **功放寄存器写错**：早期写 `0x93`（GPIO0-2 的 LDO 设置）当作使能，等于从未驱动 SPK_EN，导致"数据在流、喇叭不响"。官方语义是 `0x92` 定模式、`0x94` bit2 定电平。
2. **32 bit 左对齐槽 + 左声道**：自己组帧看似自洽，但对 NS4168 完全静音；改 16 bit 后立即有声。
3. **`audio_stop()` 缺早退**：空闲循环每 ~12 ms 调用一次，会反复写 AXP192 并刷日志。现已改为状态未变时直接返回。
4. 不要用"日志里出现 error/停止字样"推断音频失败：空闲循环本来就会反复停止，判断依据应是 `pcmSamplesWritten`、`outputErrors` 与实听。

## 5. 未覆盖项

- 麦克风 ADC 域指标（dc/rms/50Hz/100Hz）仍为 M5 专属，Core2 只报告峰值与削顶计数（`metricsAvailable=false`）。
- SSTV 发送链路未在 Core2 实机验证（接收已验证）。
- 长时间语音的抖动、双音尾音未专项测试。
