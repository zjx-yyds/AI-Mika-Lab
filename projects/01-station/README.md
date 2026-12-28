[← 项目首页](../../README.md)　/　01　/　温湿度记录 · Windows 上位机

# 微候 · 断电后，报警记录还在吗？

把温度上限调到室温以下，再断电重启。前后对照的 9 条记录，时间、读数和报警标记都一致。

[看实机视频](https://www.bilibili.com/video/BV1Qi2JzGEib/)　·　[读 EEPW 原帖](https://forum.eepw.com.cn/thread/403054/1)　·　[配置工具链](../../docs/BUILD.md)

| 重启后查看高温记录 | 温度分钟曲线和光照秒级曲线 |
| :---: | :---: |
| ![重启后查看高温记录](photos/event.jpg) | ![温度分钟曲线和光照秒级曲线](photos/curves.jpg) |

## 在板上试一次

1. 将 SW2 切到串行口，关闭占用串口的程序。打开编译生成的 MikaStation.exe，连接开发板。核对电脑时间和时区后再点「设备校时」。
2. 在正常室温下把高温阈值暂时调低。等到跨过下一分钟、记录写入后，再断电重启。
3. 从首页向右拨三次查看最近超限记录。在桌面端下载历史，导出 CSV 对照，最后恢复原阈值。

## 实验原理

固件每秒判断，每分钟写入一次。连续 3 次达到上限才报警，恢复留出 1°C 回差。每条占 16 字节，记录区保存最近 1,000 条。上电时根据序号和 CRC 重建先后顺序。中途断电会留下时间缺口，不能把报警点的数量直接当成持续分钟数。

## 读源码与复测

[main.c](station/main.c)　·　[logbook.c](station/logbook.c)　·　[station.c](station/station.c)　·　[Protocol.cs](station/desktop/Protocol.cs)　·　[test.py](test.py)

固件测试覆盖 33,001 次写入和 67 种写入中断情形，也会编译 C# 桌面端并执行离线测试。

在仓库根目录运行以下命令。先按复现指南设置 MIKA_VENDOR 并准备本地字体。

~~~powershell
python -B check.py 01-station
~~~

按复现指南配置好环境后，在命令末尾加 `--build` 可同时复编和核对固件。
