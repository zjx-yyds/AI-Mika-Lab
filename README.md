![AI MIKA LAB · 6 projects / 1 board](docs/art/cover.svg)

**一块米卡，六次实板实验。** 从断电后的一条温度记录，到母舰开火前的一次闪避。点图查看源码与实测。

[复现指南](docs/BUILD.md)　·　[固件校验值](docs/firmware.json)　·　[运行检查](check.py)　·　[实战营资料](https://www.eepw.com.cn/event/action/weixin_semi/index.html)

<table>
<tr>
<td width="33%" valign="top"><a href="projects/01-station/"><img src="docs/art/p1.svg" width="100%" alt="微候"/><br/><b>微候</b></a><br/>温湿度记录<br/><sub><a href="https://www.bilibili.com/video/BV1Qi2JzGEib/">实拍视频</a>　<a href="https://forum.eepw.com.cn/thread/403054/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/02-relevel/"><img src="docs/art/p2.svg" width="100%" alt="复角"/><br/><b>复角</b></a><br/>双档倾角<br/><sub><a href="https://www.bilibili.com/video/BV1cE2JzRE5u/">实拍视频</a>　<a href="https://forum.eepw.com.cn/thread/403055/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/03-lightgate/"><img src="docs/art/p3.svg" width="100%" alt="掠影"/><br/><b>掠影</b></a><br/>光学计圈<br/><sub><a href="https://www.bilibili.com/video/BV1wL2JzoE5X/">实拍视频</a>　<a href="https://forum.eepw.com.cn/thread/403056/1">实践帖</a></sub></td>
</tr>
<tr>
<td width="33%" valign="top"><a href="projects/04-beat/"><img src="docs/art/p4.svg" width="100%" alt="藏拍"/><br/><b>藏拍</b></a><br/>盲拍训练<br/><sub><a href="https://www.bilibili.com/video/BV1Ut2pzLERL/">实拍视频</a>　<a href="https://forum.eepw.com.cn/thread/403061/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/05-keyscope/"><img src="docs/art/p5.svg" width="100%" alt="第二下"/><br/><b>第二下</b></a><br/>按键消抖<br/><sub><a href="https://www.bilibili.com/video/BV1kE1fzPEAY/">实拍视频</a>　<a href="https://forum.eepw.com.cn/thread/403065/1">实践帖</a></sub></td>
<td width="33%" valign="top"><a href="projects/06-starbreak/"><img src="docs/art/p6.svg" width="100%" alt="星际突围"/><br/><b>星际突围</b></a><br/>双操控游戏<br/><sub><a href="https://www.bilibili.com/video/BV1TY2wzHEX4/">实拍视频</a>　<a href="https://forum.eepw.com.cn/thread/403074/1">实践帖</a></sub></td>
</tr>
</table>

## 实板对照　·　第二下去哪了？

同一个按键、同一份程序，只把第二下按得早一点。看两张实拍图最下面的 **20M**，它从 1 变成了 2。

| 第二下靠近采集末尾 | 第二下稍微提前 |
| :---: | :---: |
| ![第一次双击](projects/05-keyscope/photos/late.jpg) | ![第二次双击](projects/05-keyscope/photos/early.jpg) |

200 毫秒采集结束时，第一轮的第二次按下还没持续满 20 毫秒。可以从 [采样逻辑](projects/05-keyscope/scope.c) 和 [离线测试](projects/05-keyscope/test.py) 复查这个差别。

## 在电脑上先跑一次

Windows 下安装 Python 3 和 MinGW GCC，确保两者都在 PATH 中。在仓库根目录运行以下命令，无需接板。

~~~powershell
python -B check.py 04-beat
Start-Process ./out/04-beat/preview.html
~~~

[配置 XC8 和官方驱动](docs/BUILD.md) 后，可运行 `python -B check.py all --build`，复编六份固件并比对 SHA-256。各项目独立运行，一次只加载一份固件。

---

项目图标为示意图。各目录的 photos 收录实板拍摄画面，离线测试和模拟回放另行标明。
