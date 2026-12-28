[← 项目首页](../../README.md)　/　04　/　盲拍训练 · 毫秒计时

# 藏拍 · 提示消失后，能跟准几拍？

实拍一轮命中 2/8，记录到的 6 拍平均绝对偏差为 171 毫秒。漏掉的两拍另外统计。

[看实机视频](https://www.bilibili.com/video/BV1Ut2pzLERL/)　·　[读 EEPW 原帖](https://forum.eepw.com.cn/thread/403061/1)　·　[配置工具链](../../docs/BUILD.md)

| 第 2 拍偏晚 | 第 8 拍命中 |
| :---: | :---: |
| ![第 2 拍偏晚](photos/second.jpg) | ![第 8 拍命中](photos/last.jpg) |

## 在板上试一次

1. 左右拨动选择 60、80、100 或 120 BPM，中键开始。
2. 看完屏幕上的四次提示，再等一个拍距才敲第一下。接下来盲打八拍。
3. 结算后左右拨动逐拍回看。中键按相同速度重试，AN3 回到选速页。

## 实验原理

以 100 BPM 为例，每拍相隔 600 毫秒。记录窗口从目标前 300 毫秒起，到目标后 300 毫秒前结束。每格只记第一次，偏差不超过 80 毫秒才算命中。第 2 拍慢了 289 毫秒，有记录却不得分。第 8 拍慢了 13 毫秒，命中。

![实拍结算](photos/hits.jpg)

## 读源码与复测

[main.c](main.c)　·　[beat.c](beat.c)　·　[view.c](view.c)　·　[offline.py](offline.py)　·　[offline_test.c](offline_test.c)

离线跑 185 轮，覆盖 4 档速度和 15 帧显示。运行后在本机打开 out/04-beat/preview.html 即可看模拟屏幕。

在仓库根目录运行以下命令。

~~~powershell
python -B check.py 04-beat
~~~

按复现指南配置好环境后，在命令末尾加 `--build` 可同时复编和核对固件。
