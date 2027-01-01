![AI MIKA LAB · 8 projects / 1 board](docs/art/cover.svg)

**一块米卡，八个实板项目。** 从温湿度记录到体感赛车，点开卡片看源码、实拍和复测方法。

[第一次烧录（32 步图文）](docs/flash/) · [复现指南](docs/BUILD.md) · [固件校验值](docs/firmware.json) · [运行检查](check.py) · [实战营资料](https://www.eepw.com.cn/event/action/weixin_semi/index.html)

## 新作试玩

<table>
<tr>
<td width="50%" valign="top"><a href="projects/07-road/"><img src="docs/art/p7.gif" width="100%" alt="极速公路的OLED模拟回放"/><br/><b>极速公路</b></a><br/>倾斜米卡转向，贴身超车多拿120分。<br/><sub><a href="https://www.bilibili.com/video/BV1A22PznEo9/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403080/1">实践帖</a> · <a href="projects/07-road/race.c">超车判定</a></sub></td>
<td width="50%" valign="top"><a href="projects/08-chrono/"><img src="docs/art/p8.gif" width="100%" alt="时空仓库的OLED模拟回放"/><br/><b>时空仓库</b></a><br/>推错了就倒带，最多能退回96步。<br/><sub><a href="https://www.bilibili.com/video/BV1qH2KzLEMa/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403084/1">实践帖</a> · <a href="projects/08-chrono/engine.c">倒带逻辑</a></sub></td>
</tr>
</table>

上方是程序输出的OLED模拟回放。两款游戏都能在Windows上用键盘试玩，实板操作见视频。

## 前六个项目

<table>
<tr>
<td width="33%" valign="top"><a href="projects/01-station/"><img src="docs/art/p1.svg" width="100%" alt="微候"/><br/><b>微候</b></a><br/>温湿度记录<br/><sub><a href="https://www.bilibili.com/video/BV1Qi2JzGEib/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403054/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/02-relevel/"><img src="docs/art/p2.svg" width="100%" alt="复角"/><br/><b>复角</b></a><br/>双档倾角<br/><sub><a href="https://www.bilibili.com/video/BV1cE2JzRE5u/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403055/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/03-lightgate/"><img src="docs/art/p3.svg" width="100%" alt="掠影"/><br/><b>掠影</b></a><br/>光学计圈<br/><sub><a href="https://www.bilibili.com/video/BV1wL2JzoE5X/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403056/1">实践帖</a></sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="projects/04-beat/"><img src="docs/art/p4.svg" width="100%" alt="藏拍"/><br/><b>藏拍</b></a><br/>盲拍训练<br/><sub><a href="https://www.bilibili.com/video/BV1Ut2pzLERL/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403061/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/05-keyscope/"><img src="docs/art/p5.svg" width="100%" alt="第二下"/><br/><b>第二下</b></a><br/>按键消抖<br/><sub><a href="https://www.bilibili.com/video/BV1kE1fzPEAY/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403065/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/06-starbreak/"><img src="docs/art/p6.svg" width="100%" alt="星际突围"/><br/><b>星际突围</b></a><br/>双操控游戏<br/><sub><a href="https://www.bilibili.com/video/BV1TY2wzHEX4/">实拍</a> · <a href="https://forum.eepw.com.cn/thread/403074/1">实践帖</a></sub></td>
</tr>
</table>

## 实板对照｜第二下去哪了？

同一块板、同一个按键，只把第二下按得早一点。看两张实拍图最下面的**20M**，它从1变成了2。

| 第二下靠近采集末尾 | 第二下稍微提前 |
| :---: | :---: |
| ![第一次双击](projects/05-keyscope/photos/late.jpg) | ![第二次双击](projects/05-keyscope/photos/early.jpg) |

200毫秒采集结束时，第一轮的第二次按下还没持续满20毫秒。可以从[采样逻辑](projects/05-keyscope/scope.c)和[离线测试](projects/05-keyscope/test.py)复查这个差别。

## 在电脑上试一局

Windows装好Python 3、MinGW GCC和宋体，在仓库根目录打开PowerShell。先安装字模工具，再选一组命令运行。

~~~powershell
python -m pip install Pillow fonttools

# 极速公路
python -B check.py 07-road
.\out\07-road\Rush64.exe

# 时空仓库
python -B check.py 08-chrono
.\out\08-chrono\Chrono08.exe
~~~

想试试节拍训练，运行 `python -B check.py 04-beat` 后打开 `out/04-beat/preview.html`。

按[复现指南](docs/BUILD.md)配置XC8和官方驱动后，运行 `python -B check.py all --build` 可复编八份固件并核对SHA-256。整个过程无需接板，也不会烧录。
