<p align="center">
  <img src="docs/media/inkpaw.gif" width="100%" alt="墨爪 InkPaw 1.15.0 · 橘猫抓住金色圆点慢慢走，松开后折返，双击拍爪，坐下看你" />
</p>

<p align="center">
  <strong><a href="https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe">下载 InkPaw.exe</a></strong>
  &nbsp; · &nbsp; <a href="https://github.com/JavaZeroo/InkPaw/releases/latest">更新记录与校验值</a>
  &nbsp; · &nbsp; <a href="使用说明.txt">使用说明</a>
  &nbsp; · &nbsp; <a href="README.en.md">English</a>
</p>

<p align="center"><a href="https://github.com/JavaZeroo/InkPaw/releases/tag/v1.15.0"><strong>v1.15.0</strong></a>　·　Windows 10 / 11 x64　·　单文件 1.37 MiB　·　免费开源　·　离线运行</p>

**墨爪** 是一只住在鼠标旁边的桌面宠物。你慢慢拖动文件，它就伸出前爪抓住，后脚一步一步跟着走。你双击，它连拍两下。等你开始打字，它会走到旁边，给正在写的那行字留出空间。

| 按住慢慢拖 | 打字时让开 | 快捷键小动作 |
| :---: | :---: | :---: |
| ![小棕狗用前爪按着金色圆点，后腿交替迈步](docs/media/dragging.gif) | ![黑猫走出便笺，等输入结束再回来](docs/media/typing.gif) | ![橘猫复制一张纸条，连续粘贴两次，再收进文件夹](docs/media/shortcuts.gif) |
| 前爪抓住，后脚轮流蹬地 | 选字和滚动时留在框外 | 连续粘贴，第二次拍得更快 |

## 把它带到桌面

| 下载 | 包含内容 |
| --- | --- |
| [**InkPaw.exe**](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe) | 个人试用版，含 9 只宠物和 4 种音效。也可下载[带说明的便携包](https://github.com/JavaZeroo/InkPaw/releases/download/v1.15.0/InkPaw-1.15.0-win64.zip) |
| [InkPaw-Original.exe](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw-Original.exe) | 原创候选版，含 8 只宠物，无罗小黑和宠物音效。两版的跟随和点击动作相同 |

1. **双击运行。** 首次使用会看到黑猫和原来的 Windows 箭头。已有旧版运行时，确认版本号再切换，旧设置会保留。
2. **选一只宠物。** 在「外观」里换宠物、调整大小。在设置窗口按 <kbd>F1</kbd>，可以先试试圆点和爪印。按 <kbd>Esc</kbd> 返回，或将喜欢的指针应用到桌面。
3. **收起到托盘。** 关闭设置窗口后，单击托盘图标可重新打开。右键可暂停、恢复系统指针或退出墨爪。

![黑猫、橘猫、罗小黑、小棕狗、巴哥、腊肠犬、金毛、仓鼠和灰兔](docs/media/pets.png)

**临时暂停**　默认按 <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd>，再按一次继续。若快捷键已被占用，可在「偏好设置」改用 <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd>。

## 1.15.0 · 看看后脚怎么换步

左右两只黑猫走的是同一条路线。彩环标出正在承重的后脚，下方的圆点按落地顺序排列。先看原速，再看四分之一倍速。左侧偶尔会出现两个相邻的同色圆点，右侧的两种颜色交替出现。

[![左侧 1.14.0 试用版出现三次同脚连踩，右侧 1.15.0 的两只后脚交替落地](docs/media/pull-compare.gif)](https://github.com/JavaZeroo/InkPaw/releases/download/v1.15.0/InkPaw-1.15.0-compare.mp4)

[下载完整对比视频 · 60 帧/秒](https://github.com/JavaZeroo/InkPaw/releases/download/v1.15.0/InkPaw-1.15.0-compare.mp4)　·　[测试结果](docs/validation-1.15.md)　·　[复现动图](docs/development.md#复现首页动画)

**跨屏后立即点击。** 视频后半段演示了同样的 8 个物理像素为什么会触发不同动作。刚跨进 200% 缩放的屏幕就按下，移动 8 像素再松手，小猫会拍一下。反向跨进 100% 的屏幕做相同操作，它会跟着拖动。判断依据是按下时所在屏幕的缩放比例，猫的身体仍会平滑地变大或变小。

**从 1.13 升级**，还能体验到双击回弹、短拖收爪、输入避让时淡出和熟睡时抬眼回应。设置左下角可在「日常」「精细操作」「演示」之间切换。

## 试试这几件事

- **向上移动，再点一下。** 猫背对你时，鼠标圆点落在身体轮廓内。左键抬左爪，右键抬右爪。爪子拍下时会被身体自然挡住，波纹从落点散开。
- **慢慢拖动一个图标。** 前爪抓住目标，后腿按实际走过的距离换脚。突然拉远时，它会先追过去，靠近后再抓住。
- **滚一下滚轮。** 连续滚动只翻一次身。打字时它会留在编辑区外，可以在「偏好设置」关闭翻滚或自动避让。
- **打开「试玩场」。** 拖一拖毛线球，或在「动作」里用空格暂停、方向键逐帧看清落脚过程。

小猫贴着指针站定时可能盖住图标，靠近屏幕边缘时也可能有一部分身体超出画面。点击会穿过宠物窗口，由下方的应用接收。

跟随手感和最高速度可以分开调节。默认的「自然」适合日常使用，「紧跟」适合频繁跨窗口移动。自动帧率跟随显示器刷新率，闲置和睡觉时降低刷新频率。

<details>
<summary><strong>输入、隐私与指针恢复</strong></summary>

墨爪使用鼠标位置、按键状态、焦点控件和编辑区边界驱动动画，不读取剪贴板或输入框正文，不保存键入内容。可单独关闭快捷键动画、输入避让和输出音量反应。部分自绘编辑器没有提供可靠的边界，避让效果可能不同。按 F1 可预览版本、显示缩放和帧统计，确认后保存到本地，程序不会自动上传。

选择圆点、爪印或仅宠物时，程序会临时隐藏普通系统箭头。任务管理器里可能有两个 InkPaw 进程，辅助进程负责在主程序退出或无响应时恢复指针。程序不会自行添加开机启动项。

个人版设置保存在 `%LOCALAPPDATA%\InkPaw\settings.ini`，首次升级旧格式时会备份为 `settings.ini.pre-1.15`。原创版首次导入可用偏好，之后单独使用 `settings-original.ini`。如需回退，请先退出墨爪，按[使用说明](使用说明.txt)恢复设置。

</details>

<details>
<summary><strong>校验下载的 EXE</strong></summary>

当前版本没有代码签名。可在存放文件的目录打开 PowerShell，将下方命令输出的 SHA-256 与[对应版本](https://github.com/JavaZeroo/InkPaw/releases)的 `SHA256SUMS.txt` 核对。

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\InkPaw.exe
```

</details>

## 从源码构建

在 Windows 上准备 x86_64 MinGW-w64（UCRT），确保 PowerShell 能找到 `g++` 和 `windres`。构建程序无需 Python 或 FFmpeg。

```powershell
git clone https://github.com/JavaZeroo/InkPaw.git
Set-Location InkPaw
.\build.ps1
.\release\InkPaw.exe
```

运行 `.\build.ps1 -Stage -Test` 可在 `build\candidate\` 生成一个独立副本并运行测试。加上 `-Original` 可构建原创候选版。[构建与分发说明](docs/distribution.md)列出了编译器版本、双构建步骤和两版的素材范围。

| 想了解什么 | 从这里开始 |
| --- | --- |
| 如何追赶鼠标、缓和细小抖动 | [跟随与停靠](src/pointer.hpp) · [动作与转向](src/motion.hpp) |
| 后脚怎样踩住屏幕上的同一点 | [步幅与换脚](src/footwork.hpp) · [支撑点约束](src/contacts.hpp) |
| 身体姿态与背身拍爪 | [骨架投影](src/rig.hpp) · [背身专项测试](tests/backtap.hpp) |
| 慢拖、跨屏和双击回放 | [步态验证](tools/validate-pulls.cpp) · [按键与屏幕缩放](tests/input115.hpp) |
| 本地测试与动图生成 | [开发指南](docs/development.md) · [演示工具](tools/showcase.py) |

欢迎在 [Issues](https://github.com/JavaZeroo/InkPaw/issues) 留下反馈。遇到动作异常时，请附上宠物、大小、显示缩放、刷新率和能复现问题的操作。

## 许可与致谢

原创代码与开发文档采用 [MIT 许可证](LICENSE)。桌面互动的灵感来自 [Cat Cursor](https://cat-cursor-xi.vercel.app/)。墨爪是独立的非官方项目，罗小黑等第三方角色形象的权利归原权利人所有，详见[权利说明](NOTICE.md)。
