# 第一次给 AI 米卡烧录

用 MPLAB SNAP 把《复角》写入米卡。我们先备份板上的程序，最后拔掉下载器，用两个倾角验证烧录结果。

[下载配套包（EEPW，0 积分）](https://share.eepw.com.cn/share/download/id/397132) · [《复角》项目源码](../../projects/02-relevel/) · [31 秒实拍](https://www.bilibili.com/video/BV1cE2JzRE5u/)

> **接线前请先断电。** 先看[第 07、08 步](#wire)核对板卡版本和 X5。写入会覆盖当前程序，确认备份和恢复方案前不要点 Erase 或 Program。

| 想做什么 | 从哪里开始 |
|---|---|
| 准备好 HEX、安装 IPE | [01–06](#prepare) |
| 核对 X5、连接 J5、识别芯片 | [07–14](#wire) |
| 备份当前固件并校验 | [15–18](#backup) |
| 写入程序、校验、脱机验证 | [19–26](#program) |
| 修改源码并重新编译 | [27–32](#build) |
| 找故障、换回原程序 | [十个常见问题](#help) · [恢复与串口](#restore) · [资料来源](#links) |

<img src="images/25.png" alt="复角实板锁定" width="790">

> 《复角》实板锁定画面。左上角显示 RELEVEL，屏幕下方显示 LOCKED。

**准备好**　Windows 电脑、AI 米卡（CN2710）、MPLAB SNAP、Micro-B 数据线、米卡 Type-C 供电线。只有 Type-C 线的同学，先看文末的串口说明。

**配套附件**　从页首下载 `Mika-Flash-Guide.zip`，内含 20 页 PDF、离线图文、实板演示视频、可直接烧录的 HEX、应用源码和实测日志。解压后请先读 `Mika-Start` 里的说明。只想运行现成固件，完成第 26 步就可以了。

<a id="prepare"></a>

## 01–02　先找到要写进板子的文件

烧录会覆盖米卡当前程序。先准备固件和备份目录，暂时不用接电。

### 第 01 步　认准 relevel.hex

把配套 ZIP 全部解压到 **`D:\Mika`** 等英文目录，打开 **Mika-Start → firmware**。本例只选 relevel.hex。旁边的 JSON 是校验记录，source 文件夹里的 .c 是源码。

<img src="images/01.png" alt="认准 relevel.hex" width="735">

> **本机实截 · Windows PowerShell**　示例固件为 23,054 字节。文件大小只能用来初筛。

### 第 02 步　核对文件有没有拿错

在 **Mika-Start** 文件夹的地址栏输入 powershell，按回车。复制下面一行，按回车，逐位对照下方的 64 位校验值。大小写不影响结果。

```powershell
certutil -hashfile .\firmware\relevel.hex SHA256
```

随包 `relevel.hex` 的 SHA256 为 `4e07bdb19c6d4ed935d783297bd1ffa8fbd307db2d5b07336c903a1d76493a56`。

<img src="images/02.png" alt="核对文件有没有拿错" width="690">

> **本机实截 · Windows PowerShell**　不一致就先停下。不要把其他板子的 HEX 改名使用。

## 03–04　安装烧录软件，打开 IPE

有现成 HEX 就能直接烧录。先不用装编译器、配置工程或注册账号。

### 第 03 步　下载 Windows 安装包

[下载 MPLAB X](https://www.microchip.com/en-us/development-tool/MPLAB-X-IDE)，在下载区选 Windows 64 位版本。本文演示用 v6.35。核对文件名和数字签名后运行安装程序。已安装的同学可以直接看下一步。

<img src="images/03.png" alt="下载 Windows 安装包" width="790">

> **本机实截 · Windows PowerShell**　上半是安装包，下半是本机安装后的 IPE 路径。

### 第 04 步　保留 MPLAB IPE 组件

按向导阅读许可，进入选择组件的页面。确保勾选 **MPLAB IPE**，保留目标芯片所需的 8 位 PIC 支持。完成安装后，从 Windows 开始菜单搜索 **MPLAB IPE**。

<img src="images/04.png" alt="保留 MPLAB IPE 组件" width="506">

> **Microchip · 随软件提供的帮助图**　安装向导示例。不同版本的组件顺序和页面样式可能不同。

## 05–06　认准器件，再应用选择

板上标的是 CN2710。本教程对应的米卡实测使用 PIC18F27Q10 配置。

### 第 05 步　在 Device 一栏输入型号

打开 **Operate** 页。Family 保持 All Families。在 Device 框内输入 **PIC18F27Q10**，从匹配列表选中完整型号。不要照搬刚打开时的默认值。

<img src="images/05.png" alt="在 Device 一栏输入型号" width="537">

> **本机实截 · MPLAB IPE 6.35**　逐字核对 18F、27、Q10，尤其留意数字 0。

### 第 06 步　点 Apply，检查底部状态栏

点 **Apply（应用）**。底部 Device 应变成 PIC18F27Q10。现在尚未连接下载器，Tool 为空、部分按钮为灰色都很正常。

<img src="images/06.png" alt="点 Apply，检查底部状态栏" width="523">

<img src="images/device.png" alt="应用后确认型号" width="610">

> **本机实截 · MPLAB IPE 6.35**　下方状态栏来自同一张 IPE 截图。

<a id="wire"></a>

## 07–08　先断电，排除板卡发热风险

查看随板通知，确认板卡版本。发现异常发热或异味立即断电。

### 第 07 步　找到背面喇叭旁的 X5

拔下 USB 并断开外接供电，按活动方照片找 X5。部分版本 X5 短接时，主控 RA3 长时间保持高电平会使音频驱动 U3 发热，甚至损坏。

<img src="images/07.png" alt="找到背面喇叭旁的 X5" width="665">

> **威芯米 · 活动硬件资料 · U3 提醒**　红框来自活动方通知。X5 是元件位号，不是让你把它短接。

### 第 08 步　看不准版本或阻值就先停下

受影响的板子请先按主办方通知处理，拿不准就联系技术支持。复角不使用喇叭，进入主程序后会先拉低 RA3，但程序无法控制烧录和复位期间的引脚电平。

<img src="images/08.png" alt="看不准版本或阻值就先停下" width="554">

> **本机实截 · Windows PowerShell**　这是复角的启动代码。不要带电改板，也不要仅凭这段代码判断硬件安全。

## 09–10　两根 USB 线，各有用途

先看清两端的插座。接线前让电脑、下载器和板子之间保持断开。

### 第 09 步　找到 SNAP 的三角标记

SNAP 的 Micro-B 口用数据线接电脑。另一端黑色八孔插座用于编程。看清靠插座的三角标记，它指向第 1 脚。

<img src="images/09.png" alt="找到 SNAP 的三角标记" width="523">

> **Microchip · 随软件提供的帮助图**　按实物标记判断方向。照片旋转后，左右也会改变。

### 第 10 步　米卡从自己的 Type-C 口取电

SNAP 需要检测目标电压，米卡仍要单独供电。初次操作只用米卡规定的 USB 供电方式，先不接电池、外部直流电源或其他扩展模块。

<img src="images/10.png" alt="米卡从自己的 Type-C 口取电" width="340">

> **Microchip · 随软件提供的帮助图**　上方是电脑到 SNAP 的数据线，下方箭头表示目标板单独供电。

## 11–12　五针接八孔，先找第 1 脚

两端都断电。先确认米卡的 J5，再对照引脚，别按接头宽度居中插。

### 第 11 步　找到米卡主控旁的 J5

下图保持活动资料原始拍摄方向。找 CN2710 旁的 **J5 五针排针**，别接到较长的扩展排针。若实板没有清晰的 1 脚标识，请先核实板卡资料。

<img src="images/11.png" alt="找到米卡主控旁的 J5" width="510">

> **威芯米 · 活动硬件资料**　橙框只定位 J5，不能据此推断第 1 脚在上面还是下面。

### 第 12 步　两端按相同编号逐一对齐

对照下方原理图和接线清单检查每根线。米卡 J5 的第 2 脚接板上 3.3 V，供 SNAP 检测。**不要往该脚送入 5 V。** SNAP 余下 6、7、8 脚留空。

<img src="images/12.png" alt="两端按相同编号逐一对齐" width="474">

| J5 → SNAP | 信号 | 用途 |
|---|---|---|
| 1 → 1 | MCLR | 复位 |
| 2 → 2 | VDD | 检测 3.3 V |
| 3 → 3 | GND | 共地 |
| 4 → 4 | PGD | 数据（RB7） |
| 5 → 5 | PGC | 时钟（RB6） |

> **米卡原理图 · 第 2 页 J5**　先核实方向，再接线。

## 13–14　让 IPE 认出下载器和芯片

先关闭串口助手、其他烧录程序和占用同一探头的调试会话。

### 第 13 步　先接 SNAP，再为米卡供电

确认两端针脚没有偏一位。用 Micro-B 数据线连接 SNAP 和电脑，再给米卡接 Type-C 并按板卡说明上电。回到 IPE，在 **Tool** 里选 MPLAB Snap，再点 **Connect**。

<img src="images/13.png" alt="先接 SNAP，再为米卡供电" width="520">

<img src="images/wired.png" alt="实拍中 SNAP 竖直接在 J5 上" width="542">

> IPE 的 Connect 按钮和 SNAP 插在 J5 上的实拍。请按 1 脚标记接线。

### 第 14 步　在输出区找这一行

确认日志中出现 **Target device PIC18F27Q10 found.** 首次连接可能先更新下载器固件，正常更新时保持连接。若器件 ID 不符，停止并核对型号、供电和针序。

<img src="images/14.png" alt="在输出区找这一行" width="594">

> **实板历史日志 · 终端回看**　串口号 COM 只能说明 USB 转串口被识别。这里需要看到目标芯片。

<a id="backup"></a>

## 15–16　把当前程序单独存一份

要保留原程序，先读出并导出。不要先点 Erase，也不要先载入新 HEX。

### 第 15 步　点 Read，等待读取结束

选 **Read（读取）**。确认输出区出现读取成功信息。若提示读保护、要求擦除或读出的内容可疑，请停止并向主办方索取对应版本的恢复固件。

<img src="images/15.png" alt="点 Read，等待读取结束" width="626">

> **本机实截 · MPLAB IPE 6.35**　按钮位置图。Read 是读取，旁边的 Erase 会擦除芯片。

### 第 16 步　从 File 菜单导出 HEX

保持读回内容不变。点 **File → Export → Hex**，用日期命名，例如 before-20261227.hex，另存到独立目录。不要覆盖旧备份。

<img src="images/16.png" alt="从 File 菜单导出 HEX" width="354">

> **本机实截 · MPLAB IPE 6.35**　若看不到 Hex 子菜单，看第 17 步。

## 17–18　确认备份能用，再载入新程序

板上已有别的作品时，读回的是那个作品。恢复出厂状态需要原始出厂版本。

### 第 17 步　导出选项灰了怎么办

先检查 **Settings → Advanced Mode**。有管理权限时，可在高级模式导出，或由管理员在 Production 中允许 Allow Export Hex。没有权限就先取得可靠恢复文件。

<img src="images/17.png" alt="导出选项灰了怎么办" width="391">

> **本机实截 · MPLAB IPE 6.35**　只查看必要选项，不关闭保护、不主动擦除。[导出说明](https://onlinedocs.microchip.com/oxy/GUID-B611433A-00AE-481A-93FF-EE796652926C-en-US-5/GUID-ADF419B3-4EEE-4E60-96D6-E5C93D4BC240.html)　[权限说明](https://onlinedocs.microchip.com/oxy/GUID-B611433A-00AE-481A-93FF-EE796652926C-en-US-5/GUID-9F4CE141-F932-4316-8FC2-0BB2BEB9D41C.html)

### 第 18 步　验证备份对应当前板子

检查文件存在且非空。需要验证时，可在尚未写入新程序前载入刚保存的备份，点 **Verify** 与当前芯片核对。读保护、缺少配置数据或校验不通过时，不要依赖这份备份。

<img src="images/18.png" alt="验证备份对应当前板子" width="790">

> **实板历史日志 · 终端回看**　历史日志示例。外接存储芯片中的记录和存档需要另外保存。

<a id="program"></a>

## 19–20　选择复角固件，核对文件名

若刚才校验了备份，现在必须重新选择复角的 HEX。

### 第 19 步　点 Hex File 右侧的 Browse

回到 Operate。在 **Hex File** 这一行点 **Browse（浏览）**。下一行 SQTP File 用于其他用途，本次不用。

<img src="images/19.png" alt="点 Hex File 右侧的 Browse" width="790">

> **本机实截 · MPLAB IPE 6.35**　看左侧行名，再看右侧的按钮，防止点错。

### 第 20 步　选中 relevel.hex，点打开

进入解压后的 **Mika-Start → firmware**，选中 relevel.hex 后点“打开”。如果只看到 .c 或 .py，说明你在源码目录。

<img src="images/20.png" alt="选中 relevel.hex，点打开" width="591">

> **本机实截 · Windows 文件选择框**　图中是本机演示路径。自己的目录名可以不同。

## 21–22　先确认载入成功，再点 Program

请再确认一次。写入成功后，原来的程序会被替换为复角。

### 第 21 步　文件载入成功，还没写进板子

看 Hex File 末尾是否为 **relevel.hex**，再看输出区是否提示 **Hex file loaded successfully**。若加载失败，请重新解压并核对文件。

<img src="images/21.png" alt="文件载入成功，还没写进板子" width="790">

> **本机实截 · MPLAB IPE 6.35**　加载成功只说明 IPE 能读这个文件。

### 第 22 步　确认备份后，只点一次 Program

设备、下载器和文件都核对好后点 **Program（编程）**，等待结束。正常写入期间不要拔线、复位或切换电源。不要另外点 Erase。

<img src="images/22.png" alt="确认备份后，只点一次 Program" width="632">

> **本机实截 · MPLAB IPE 6.35**　这里标出按钮位置。离线截图中按钮呈灰色，连好并识别芯片后再操作。

## 23–24　看懂两条成功信息

写入和核对是两个动作。确认都通过后再拆线。

### 第 23 步　先看 Program Succeeded

输出里可能先出现 Erasing，这是写入过程的一部分。核对目标型号，等到 **Program Succeeded** 或相同含义的编程成功信息。

<img src="images/23.png" alt="先看 Program Succeeded" width="700">

> **实板历史日志 · 终端回看**　这是复角实际写入记录。若出现 Failed，先保留日志并排查。

### 第 24 步　再点 Verify，核对板内内容

保持刚才的 HEX 不变，点 **Verify（校验）**。确认 **Verify Succeeded** 或 Verification successful。不同 IPE 版本的文字会略有区别。

<img src="images/verifybutton.png" alt="选择 Verify" width="454">

<img src="images/24.png" alt="再点 Verify，核对板内内容" width="701">

> **实板历史日志 · 终端回看**　校验通过后点 Disconnect，给米卡和 SNAP 都断电，再拔下编程排针。

## 25–26　脱离下载器，实际试一次

只用米卡自己的电源重新开机。屏幕应进入复角，左上角显示 RELEVEL。

### 第 25 步　平放米卡，记住 A 档

向左拨五向键选 A 档。按一下导航键中央并松开，看到 STEADY 后保持不动。采样完成、位置稳定时，屏幕下方出现 **LOCKED**。

<img src="images/25.png" alt="平放米卡，记住 A 档" width="790">

> **复角 · 实板实拍**　A 档锁定。若屏幕为 NO IMU，请先检查传感器版本和连接。

### 第 26 步　垫高一边，再切回 A 档

垫高一端，向右拨选 B，按中键再松开。等 B 锁定后向左拨回 A，观察偏差。**切回 A 时别按中键**，否则会把目标重新记录。

<img src="images/26.png" alt="垫高一边，再切回 A 档" width="790">

> **复角 · 实板实拍**　实测约差 4°。角度由垫高程度决定，断电后需重新记录。[31 秒实拍](https://www.bilibili.com/video/BV1cE2JzRE5u/)

<a id="build"></a>

## 27–28　从源码开始，需要哪些工具

只想运行复角，做到第 26 步即可。以下步骤用于修改程序后重新生成 HEX。

### 第 27 步　准备 Python 和 XC8

安装 [Python 3](https://www.python.org/downloads/windows/)，确保能在终端运行 python。安装 [XC8](https://www.microchip.com/en-us/tools-resources/develop/mplab-xc-compilers/xc8) 的 Windows 版，本文用 v4.00，使用免费模式即可。记下 xc8-cc.exe 所在目录。

```powershell
python --version
```

<img src="images/27.png" alt="准备 Python 和 XC8" width="698">

> **本机实截 · Windows PowerShell**　本机版本检查。若提示找不到命令，请先核实安装位置。

### 第 28 步　下载对应的器件包

在 [器件包下载](https://packs.download.microchip.com/) 页面搜索 **PIC18F-Q_DFP**，打开版本列表选择 1.31.492。将下载的 .atpack 当作 ZIP 解压到独立目录，找到里面含 pic 子目录的 **xc8** 文件夹。

<img src="images/28.png" alt="下载对应的器件包" width="790">

> **Microchip Packs · 官网实截**　认准 Q 系列。此处是复编使用的版本，IPE 日志里的烧录器件包版本可能不同。

## 29–30　找到示例驱动和要修改的文件

复角需要官方示例中的三个驱动以及配套头文件。原厂代码需单独取得。

### 第 29 步　准备 WXM_Demo 的源码

从 [实战营资料](https://www.eepw.com.cn/event/action/weixin_semi/index.html) 或 [活动示例 ZIP](https://shareupload.eepw.com.cn/202611/c1b3f5db3386e60cf8a1d785fef2a917.zip) 获取文件。解压并保留全部配套头文件，找到直接包含 `keys_self.c`、`qmi8658b.c`、`i2c_hw.c` 的文件夹，记下这个文件夹的路径。

<img src="images/29.png" alt="准备 WXM_Demo 的源码" width="790">

> **本机实截 · Windows PowerShell**　上半是三个驱动，下半是编译器及器件包路径示例。

### 第 30 步　可以先改一处开机文字

第一次建议原样编译。之后复制一份 source，用文本编辑器打开副本里的 view.c，搜索 **RELEVEL**，替换成等长的 **MYLEVEL** 后保存。保留引号。

<img src="images/30.png" alt="可以先改一处开机文字" width="665">

> **本机实截 · Windows PowerShell**　此例只改标题。改过的版本校验值会不同，不能沿用原版实测结论。

## 31–32　运行一次本地编译

在 source 文件夹的地址栏输入 powershell 并回车。命令里的三个示例路径要换成自己电脑上的路径。

### 第 31 步　逐行执行下面的命令

检查第一行指向 exe，第二行指向 xc8 文件夹，第三行指向官方驱动目录。在同一个窗口执行，等待最后出现 **PASS**。

```powershell
$env:MIKA_CC = 'C:\Mika\xc8-v4.00\bin\xc8-cc.exe'
$env:MIKA_DFP = 'C:\Mika\PIC18F-Q_DFP\1.31.492\xc8'
$env:MIKA_VENDOR = 'C:\Mika\WXM_Demo-source'
python -B -X utf8 .\build_local.py
```

<img src="images/31.png" alt="逐行执行下面的命令" width="790">

> **本次复编 · 日志截图**　脚本会检查启动入口、RA3、时钟、看门狗和 HEX 记录。

### 第 32 步　找到新生成的 HEX

打开 **`source/build`**，检查 relevel.hex 的修改时间和 verified.json。确认本次编译通过，再返回写入步骤选择这个新文件。若编译失败，先不要用目录里的旧文件。

<img src="images/32.png" alt="找到新生成的 HEX" width="790">

> **本机实截 · Windows PowerShell**　本次用配套源码复编，生成的 HEX 与配套实测固件逐字节一致。

<a id="help"></a>

## 排错　｜　十个常见问题

异常发热或有异味时立即断电。其他故障先记录最后一条成功信息。

**找不到 SNAP**　看 Tool 列表。换一根确定能传数据的 Micro-B 线，直连电脑 USB 口，关闭占用探头的其他 IPE 或 IDE 会话。

**下载器更新超时**　先等更新进程明确结束并记录错误。确认已停止后再断开并重连，避免中途拔线。本次实测曾遇到该问题。

**无目标电压**　先断电。检查米卡单独供电、开关、J5 的 2 脚和 3 脚。不要向检测脚外加 5 V。

**器件 ID 不符**　停止写入。核对 PIC18F27Q10、J5 第 1 脚方向、PGD 和 PGC、共地及接头是否偏位。

**按钮呈灰色**　确认 Apply 已完成，选择 SNAP 后点 Connect。检查 HEX 已加载，程序不在忙碌状态。

**找不到 HEX**　解压本帖附件，在 Mika-Start 下找 firmware，自己编译的版本在 source/build 下。检查是否在压缩包里直接浏览。

**Verify 失败**　保留完整错误地址和日志。检查 HEX、芯片型号、接线及供电。不要反复擦除，先确认备份和故障原因。

**校验成功但黑屏**　结束连接并断电，取下 SNAP 后单独给米卡供电。检查电源、屏幕方向及连接，确认没有保持复位。

**NO IMU 或 MOVING**　前者表示未读到惯性传感器，核对 QMI8658B 及连线。后者表示采样时有晃动，放稳后重新按中键。

**编译器报错**　先检查三个路径。若提示临时文件无法创建，换到可写的短英文目录，确认磁盘空间和 build 目录权限。

> 求助时请附板卡版本、接线照片、Device 型号、IPE 版本和完整错误行。公开截图前遮住序列号、账号及个人目录。

<a id="restore"></a>

## 恢复与串口　｜　想换回原程序，或手头只有一根线

备份文件务必按板子和版本分别保管。不要把本人的完整备份发到群里。

### 用自己验证过的备份恢复

先确认备份属于这块板子，且保存时板内就是想恢复的版本。若当前程序也要保留，先用新文件名再备份一次。按第 07–14 步重新接好设备，再看第 19 步，在 Browse 中选择旧 HEX。

<img src="images/19.png" alt="Hex File 位置" width="790">

> 复用第 19 步的文件入口。这次选择自己的备份，不选 relevel.hex。

执行 Program 和 Verify。成功后断电移除 SNAP，独立上电确认原菜单或功能恢复。没有可靠备份时，先联系主办方取得适配的恢复方案。

### 电脑有 COM 口，能直接刷吗？

板载 MCP2221 提供串口通信，J5 的 PGD、PGC 和串口、编码器共用部分线路。烧录前关闭串口助手，别转动编码器。

<img src="images/shared.png" alt="串口与编程引脚共用" width="591">

> 米卡原理图第 1 页。可看到 PGD_UART_RX_ENCA 和 PGC_UART_TX_ENCB。

> 要通过串口烧录，需要已安装且匹配的引导程序、上位机和固件布局。本文未验证群里的串口方案。只有 Type-C 线时，先确认板内是否已有引导程序，不要直接把 HEX 当串口文本发送。

<a id="links"></a>

## 资料下载与验证范围

请把教程与配套包内的 `Mika-Start` 一起使用。下载部分资料时需要登录或同意厂商许可。

### 板卡资料

[实战营资料](https://www.eepw.com.cn/event/action/weixin_semi/index.html) · [米卡原理图](https://shareupload.eepw.com.cn/202611/25a964820dea6ae66eff5cdd63bace08.pdf) · [SNAP 引脚表](https://onlinedocs.microchip.com/oxy/GUID-671CAF55-DB13-4D9A-8881-F58C984111B5-en-US-4/GUID-ECE487E3-CCF2-49C8-97A6-01CEEDE5FD22.html) · [活动示例 ZIP](https://shareupload.eepw.com.cn/202611/c1b3f5db3386e60cf8a1d785fef2a917.zip)

硬件照片来自活动方《AI 米卡硬件描述》和 U3 注意事项。原理图第 2 页可核对 J5 和 U4。若自己的板子有改版，请以随板最新资料为准。

<img src="images/chip.png" alt="U4 主控原理图" width="790">

> 原理图局部。U4 标注 CN2710，右侧 RB7、RB6 分别接编程数据和时钟。

### 软件、器件包和帮助

[下载 MPLAB X](https://www.microchip.com/en-us/development-tool/MPLAB-X-IDE) · [XC8 下载](https://www.microchip.com/en-us/tools-resources/develop/mplab-xc-compilers/xc8) · [器件包下载](https://packs.download.microchip.com/) · [导出说明](https://onlinedocs.microchip.com/oxy/GUID-B611433A-00AE-481A-93FF-EE796652926C-en-US-5/GUID-ADF419B3-4EEE-4E60-96D6-E5C93D4BC240.html) · [权限说明](https://onlinedocs.microchip.com/oxy/GUID-B611433A-00AE-481A-93FF-EE796652926C-en-US-5/GUID-9F4CE141-F932-4316-8FC2-0BB2BEB9D41C.html)

安装组件图、SNAP 照片及连接示意来自 Microchip 随附的 IPE 与 SNAP 帮助。其余操作图为本机窗口截图、原理图局部、实板照片或真实日志回看，图注已区分来源。

### 复角案例与文件核验

[复角原帖](https://forum.eepw.com.cn/thread/403055/1) · [31 秒实拍](https://www.bilibili.com/video/BV1cE2JzRE5u/)

实板历史记录来自 2026 年 12 月 27 日。设备识别、编程与校验均有成功日志。制作教程时重新编译并在 IPE 载入 HEX，未再次操作开发板。原程序恢复流程未重新实测。

编译使用 XC8 4.00 与 PIC18F-Q_DFP 1.31.492。历史编程日志中 IPE 使用 1.30.487，两处分别记录。配套包不含私人备份、厂商安装器和官方驱动源码。
