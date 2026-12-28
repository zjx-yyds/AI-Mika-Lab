[← 项目首页](../README.md)

# 复现指南

六个目录是各自独立的应用。统一入口 [check.py](../check.py) 会在 out 下建立临时副本，完成测试后清理副本。它不接触串口、烧录器或开发板。请在仓库根目录运行命令。

## 先跑离线测试

本次验证使用 Windows、Python 3、MinGW GCC。建议使用英文短路径。先运行 `python --version` 和 `gcc --version` 确认环境。

~~~powershell
python -B check.py 02-relevel
python -B check.py 03-lightgate
python -B check.py 04-beat
python -B check.py 05-keyscope
~~~

| 目录 | 测试内容 | 额外依赖 |
| --- | --- | --- |
| [01-station](../projects/01-station/) | 记录、断电恢复、串口协议、桌面端 | MIKA_VENDOR、Pillow、宋体、微软雅黑、Bahnschrift、.NET Framework 4 的 csc.exe |
| [02-relevel](../projects/02-relevel/) | 倾角、稳定判断和传感器异常 | 无 |
| [03-lightgate](../projects/03-lightgate/) | 阈值、计时回绕和历史轨迹 | 无 |
| [04-beat](../projects/04-beat/) | 节拍、按键和显示 | 浏览器可打开输出的 preview.html |
| [05-keyscope](../projects/05-keyscope/) | 波形、计数和窗口边界 | 无 |
| [06-starbreak](../projects/06-starbreak/) | 关卡、校准、回放和存档 | Pillow、宋体 |

微候和星际突围用 `python -m pip install Pillow` 安装所需的图像库。字模从本机字体生成。微候还要从 WXM_Demo 的 oled.c 读取 ASCII 表。微候的测试同时生成 out/01-station/MikaStation.exe，自动运行的仅为其离线测试模式。

## 复编六份固件

1. 从[威芯米实战营资料页](https://www.eepw.com.cn/event/action/weixin_semi/index.html)取得 WXM_Demo。保留目录里的全部配套文件，选中直接含 i2c_hw.c、oled.c 的源码目录。官方示例、字体和工具链需自行准备。
2. 安装 Microchip XC8 4.00 和 PIC18F-Q_DFP 1.31.492。目标器件为 PIC18F27Q10。以下三个值是路径示例，请改成本机绝对路径。
3. 在同一 PowerShell 窗口执行命令。只想编译一项时，把 all 换成目录名，例如 06-starbreak。

~~~powershell
$env:MIKA_VENDOR = 'C:/Mika/WXM_Demo-source'
$env:MIKA_CC = 'C:/Mika/xc8-v4.00/bin/xc8-cc.exe'
$env:MIKA_DFP = 'C:/Mika/PIC18F-Q_DFP/1.31.492/xc8'
python -B check.py all --build
~~~

每个项目先做离线测试，再编译、校验 HEX 并比对[实测版本的 SHA-256](firmware.json)。成功时出现 HEX MATCH 和对应的 PASS。确认本次通过后再用 out 下的文件。曾经生成的文件可能来自上次运行。

| 项目 | 通过校验后的文件 | WXM_Demo 主要依赖 |
| --- | --- | --- |
| 微候 | out/01-station/station.hex | I²C、按键、串口、SHT40、RPR-0521RS、RTC 寄存器定义及 OLED 字表 |
| 复角 | out/02-relevel/relevel.hex | I²C、按键、QMI8658B |
| 掠影 | out/03-lightgate/lightgate.hex | I²C、按键、RPR-0521RS |
| 藏拍 | out/04-beat/beat.hex | I²C |
| 第二下 | out/05-keyscope/bounce.hex | I²C |
| 星际突围 | out/06-starbreak/starbreak.hex | I²C、按键、QMI8658B |

如果摘要不符，先核对工具链、官方驱动版本与系统字体。消抖项目额外按反汇编检查采样中断的时序预算，换编译器后要重新核对。不要为了通过检查而覆盖参考值。

## 实板操作前

先保存原固件和需要的历史数据。对照主办方关于 U3 的硬件说明核实板卡版本及 X5 状态。确认设备无异常后，再按官方文档操作。切换项目会替换当前程序，涉及存档的项目还可能共用同一块外部 EEPROM。仓库没有自动烧录步骤。
