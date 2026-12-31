# Comic Sense 随身录音机

[Oat 线上试用](https://oat-journal.zangqilong.workers.dev) · [Web 开发与部署](web/README.md)

可直接通过浏览器记录日记，也可将吊坠录制的 WAV 手动导入云端，确认后生成漫画。详情见 [开发进度、实测结果与外壳设计](PROGRESS.md)。

[淘宝采购清单](shopping.html)（下载后用浏览器打开） · [外壳打印包](housing/Oat-print.zip) · [试装说明](housing/README.md)

<img src="preview.png" width="320" alt="Comic Sense 录音控制页">

## 使用已刷写的设备

接好外置天线后上电，连接 Wi-Fi `Comic-Sense`，密码见本地 `src/password.h`。此文件不提交，新环境需手动创建一行 `#define AP_PASS "替换为随机的12位英文数字"`。热点只允许一台设备连接，不提供互联网。Safari 打开 http://192.168.4.1/ ，不用安装 App 或运行 Mac 服务。

轻点开始录音，板载灯亮。停止后可试听、下载或删除。网页关闭或 Wi-Fi 断开不会立即停止录音，满 120 秒自动停止。录音仅保存在 PSRAM，覆盖或断电前请下载。知道热点密码且连上热点的人可操作设备、读取最近录音，请勿分享密码。

## USB 10 秒测试

先在网页上下载并删除最近录音，避免占用缓冲区。

将 Sense 扩展板扣好，用 USB 数据线连接 Mac。关闭占用串口的监视器。
双击 record.command 或在项目目录运行 `./record.command`。倒计时后，可以先静音两秒再说话，对比每秒 RMS。
每次只录 10 秒，录音期间板载 LED 亮，结束后通过 USB 发送，Mac 校验 CRC32 后写入 recordings/。设备同时提供本地热点，不使用摄像头或 SD 卡。
WAV 为 16 kHz、16 位、单声道，未经增益处理。请在获得在场人员同意后测试。

脚本使用本机 PlatformIO 的 Python 和 pyserial。多块板时可指定串口，例如
`./record.command /dev/cu.usbmodem1101`。

## 编译和刷入测试固件

安装 PlatformIO Core，在项目根目录执行以下命令，为新设备生成本地热点密码。已有密码文件时跳过生成。

```sh
test -f src/password.h || (umask 077 && printf '#define AP_PASS "%s"\n' "$(openssl rand -hex 8)" > src/password.h)
pio device list
```

下方示例使用 Mac 上的 PlatformIO 虚拟环境。按实际安装位置调整命令，并将串口替换为设备列表中的端口。刷写会覆盖当前程序，先保存原固件。确认串口仍是目标板后执行。

```sh
~/.platformio/penv/bin/pio run
~/.platformio/penv/bin/pio run -t upload --upload-port /dev/cu.usbmodem1101
```

## 恢复本次测试前的整片 Flash

只用于原板。此操作会覆盖测试固件及此后保存的板上数据。备份可能包含配网信息，请保存在本机。

```sh
shasum -a 256 -c backups/original.sha256 &&
  ~/.platformio/penv/bin/python -m esptool --chip esp32s3 -p /dev/cu.usbmodem1101 write-flash 0x0 backups/original.bin
```
