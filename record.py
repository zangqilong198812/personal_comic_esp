"""Request one 10-second clip from the XIAO Sense over USB."""
import array
import datetime
import math
import os
from pathlib import Path
import sys
import time
import wave
import zlib

import serial
from serial.tools import list_ports

os.umask(0o077)
ports = [p.device for p in list_ports.comports() if p.vid == 0x303A and p.pid == 0x1001]
if len(sys.argv) == 2:
    ports = sys.argv[1:]
if len(ports) != 1:
    sys.exit("请指定串口，例如 record.py /dev/cu.usbmodem1101")

with serial.Serial(ports[0], 115200, timeout=0.5, write_timeout=2) as dev:
    for _ in range(12):
        dev.reset_input_buffer()
        dev.write(b'PING\n')
        if dev.readline().strip() == b'SENSE10':
            break
    else:
        sys.exit('未收到测试固件响应，请检查串口。')
    for i in (3, 2, 1):
        print(i, flush=True)
        time.sleep(1)
    dev.reset_input_buffer()
    print('开始录音，请说话，10 秒后自动停止。', flush=True)
    dev.write(b'REC10\n')
    dev.timeout = 16
    header = dev.readline().split()
    if len(header) != 3 or header[:2] != [b'PCM', b'320000']:
        sys.exit(f'录音失败 {header!r}')
    raw = dev.read(320000)
    if len(raw) != 320000 or zlib.crc32(raw) != int(header[2], 16):
        sys.exit(f'USB 数据校验失败，已收到 {len(raw)} 字节。')

folder = Path(__file__).resolve().parent / 'recordings'
folder.mkdir(exist_ok=True)
path = folder / datetime.datetime.now().strftime('sense-%Y%m%d-%H%M%S.wav')
with wave.open(str(path), 'wb') as out:
    out.setparams((1, 2, 16000, 0, 'NONE', ''))
    out.writeframes(raw)
samples = array.array('h', raw)
peak = max(map(abs, samples))
levels = [round(math.sqrt(sum(v*v for v in samples[i:i+16000])/16000)) for i in range(0,len(samples),16000)]
print(path)
print(f'峰值 {peak}/32768，每秒 RMS {levels}，CRC32 校验通过')
if peak <= 2 or max(samples) == min(samples):
    print('未检测到有效声音，请检查扩展板连接。')
