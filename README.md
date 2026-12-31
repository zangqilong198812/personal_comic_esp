# Comic Sense 随身录音机

**[第一次组装？从这里开始 → 图文安装指南](INSTALL.md)** · [MIT License](LICENSE)

先用 USB 数据线和 Sense 开发板录一段 WAV，再按需加卡、接灯、装壳。首次编译会自动生成本地热点密码。

[Oat 线上试用](https://oat.rethinking.art) · [Web 开发与部署](web/README.md)

可直接通过浏览器记录日记，也可将吊坠录制的 WAV 手动导入云端，确认后生成漫画。详情见 [开发进度、实测结果与外壳设计](PROGRESS.md)。

[淘宝采购清单](shopping.html)（下载后用浏览器打开） · [外壳打印包](housing/Oat-print.zip) · [试装说明](housing/README.md)

<img src="preview.png" width="320" alt="Comic Sense 录音控制页">

## 按键、省电与自动同步

[按键接线、配网与验收步骤](docs/device.md) · [登录日记绑定吊坠](https://oat.rethinking.art/journal)

星形键接 D0 与 GND。单击标记，双击切换 SD 监听，长按 3 秒松开恢复热点，长按 8 秒松开进入深睡。热点连续 3 分钟没有请求会关闭，没有焊按键时可用串口命令 `AP` 重开。

同步默认关闭。绑定后，新录音在热点关闭且家庭 Wi-Fi 可用时自动上传。无需加充电检测电路。最新固件已编译，尚待实机验证按键、功耗和整条上传链路。

## 使用已刷写的设备

接好外置天线后上电，连接 Wi-Fi `Comic-Sense`，密码见本地 `src/password.h`。首次编译自动创建此文件，重复编译不会覆盖。请勿公开密码或已编译的固件。热点只允许一台设备连接，不提供互联网。Safari 打开 http://192.168.4.1/ ，不用安装 App 或运行 Mac 服务。

轻点「录制 WAV」，板载灯亮。停止后可试听、下载或删除。网页关闭或 Wi-Fi 断开不会立即停止录音，满 120 秒自动停止。录音仅保存在 PSRAM，覆盖或断电前请下载。知道热点密码且连上热点的人可操作设备、读取最近录音，请勿分享密码。

## SD 语音录音（实卡录音待验证）

1. 断电插入 FAT32 microSDHC，建议 16 或 32 GB。固件不会格式化卡。首次构建会下载并校验 Xiph Opus 1.5.2 源码。
2. 获得在场人员同意后，打开热点控制页。如有最近的 WAV，先下载并删除，再点「启动 SD 语音录音」。开机默认关闭，断开 Wi-Fi 后监听继续。[Sense 卡片选](https://wiki.seeedstudio.com/xiao_esp32s3_sense_filesystem/) 与板载灯共用 GPIO21，灯不能表示 SD 录音状态，请看页面。
3. 先安静 10 秒，再说话几秒，静音 10 秒，确认已保存段数增加。点击停止，等显示「已停止监听」后断电，读卡器导出 `/OAT-随机编号/000001.opus`。卡内原件未加密。只有主动配置同步后才上传新片段。异常断电可能留下不完整的 .part，暂不自动修复。
4. 16 kHz 单声道，ESP-SR VAD 每 20 ms 判断一次。触发前最多保留 5 秒，停顿不足 8 秒继续合并，达到 8 秒保留 3 秒尾音。每段最多 300 秒，Ogg Opus 16 kbps。网页显示监听总时长，只有确认写完的段计入保存数。

Mac 有 Homebrew 的 opus 和 FFmpeg 时可运行 `sh tests/check.sh`。测试使用模拟 VAD 判定，验证静音、预录、跨段、尾音、手动停止和解码时长。尚需真机检查噪声误触、写卡速度、满卡和续航。

## USB 10 秒测试

先在网页上下载并删除最近录音，避免占用缓冲区。

将 Sense 扩展板扣好，用 USB 数据线连接 Mac。关闭占用串口的监视器。
双击 record.command 或在项目目录运行 `./record.command`。倒计时后，可以先静音两秒再说话，对比每秒 RMS。
每次只录 10 秒，录音期间板载 LED 亮，结束后通过 USB 发送，Mac 校验 CRC32 后写入 recordings/。设备同时提供本地热点，不使用摄像头或 SD 卡。
WAV 为 16 kHz、16 位、单声道，未经增益处理。请在获得在场人员同意后测试。

脚本使用本机 PlatformIO 的 Python 和 pyserial。多块板时可指定串口，例如
`./record.command /dev/cu.usbmodem1101`。

## 编译和刷入测试固件

安装 PlatformIO Core，在项目根目录查看设备端口。

```sh
pio device list
```

下方示例使用 Mac 上的 PlatformIO 虚拟环境。按实际安装位置调整命令，并将串口替换为设备列表中的端口。刷写会覆盖当前程序，先保存原固件。确认串口仍是目标板后执行。

```sh
~/.platformio/penv/bin/pio run
~/.platformio/penv/bin/pio run -t upload --upload-port /dev/cu.usbmodem1101
```

## 两线暖白灯

![接线图](docs/led-wiring.png)

选英制 0603 暖白预焊线灯，2700–3000 K，3.3 V 已串电阻，建议常亮电流 1–3 mA。确认商品标注后断电焊接。[XIAO ESP32-S3 Sense](https://wiki.seeedstudio.com/xiao_esp32s3_getting_started/) 的 D1（GPIO2）接正极，GND 接负极。线上的电阻必须保留，裸灯不可直连。SD 片选仍使用 GPIO21。

空闲时从 115200 串口发送 `LEDTEST` 加换行。灯依次微亮、呼吸、柔闪两次、快闪、熄灭。约 6 秒后返回 `LED PWM OK` 表示 PWM 寄存器回读通过，不能检测灯是否接好。另可发 `SDCHECK` 验卡。

监听时微亮，短录或保存语音时呼吸，停止并成功保存后柔闪两次，录音异常快闪。未装灯时请看网页状态。灯孔装配详见 [前壳说明](housing/README.md)。

## 许可

本项目原创代码、文档及外壳设计采用 [MIT License](LICENSE)。第三方组件和素材遵循各自的许可。随附的 Ma Shan Zheng 字体采用 [SIL OFL 1.1](web/public/brush-LICENSE.txt)。构建时下载的 [Xiph Opus](https://opus-codec.org/license/) 许可见源码包中的 COPYING。分发编译产物时请一并保留适用的第三方声明。
