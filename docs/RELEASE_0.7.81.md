# M5 / 小智 / Core2 for AWS 0.7.81

Core2 for AWS 由 [osagem](https://github.com/54dashayu/m5-fmo-client/pull/1) 贡献。仅限 ESP32 16MB、AXP192 的 AWS 版。构建命令为 `python tools/build_board.py core2`。使用屏幕下方触摸区操作 A/B/C。首次安装前备份整机，已有同板型同分区 FMO 固件可选择保留配置升级。切勿与 FIRE 或普通 Core2 混刷。贡献者已测试移植版，合并版尚未独立真机验收。

收图完成后，若通联仍在进行，按一次保存即可。设备会等通联结束后自动保存，重复按键不会重复写入。

请留在 SSTV 收图页等待保存成功提示。退出或继续收图会取消等待。残图仍需手动保存。若相册已满或写入失败，请按提示处理。

[在线刷写](https://bh1jss.net/m5-flasher/)时选择对应板型和“保留配置升级”。Plus 保持 0.1.0。

已验证通联忙、连续按键及取消等待的离线场景。两款设备的真机收图保存效果待验证。
