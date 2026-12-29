<p align="center">
  <img src="docs/media/inkpaw.gif" width="100%" alt="墨爪 InkPaw · 罗小黑追着鼠标跑，伸爪拍下圆点，打个滚再坐下" />
</p>

<p align="center">
  <strong><a href="https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe">下载 InkPaw.exe</a></strong>
  &nbsp; · &nbsp; <a href="https://github.com/JavaZeroo/InkPaw/releases/latest">更新记录与校验值</a>
  &nbsp; · &nbsp; <a href="使用说明.txt">使用说明</a>
  &nbsp; · &nbsp; <a href="README.en.md">English</a>
</p>

<p align="center"><a href="https://github.com/JavaZeroo/InkPaw/releases/tag/v1.12.2"><strong>v1.12.2</strong></a>　·　Windows 10 / 11 x64　·　单文件约 1.32 MiB　·　免费开源　·　离线运行</p>

**墨爪** 是一只住在鼠标旁边的桌面宠物。轻轻挪动鼠标，它会慢慢踱步。快速划过屏幕，它会迈开步子追上来。往上移动再单击，它会背对你抬起左爪，拍在鼠标落点上。等一会儿，它还会坐下，回头看你。

| 背身也能拍爪 | 打字时让开 | 快捷键小动作 |
| :---: | :---: | :---: |
| ![罗小黑背对你抬起左爪，拍下后自然收爪](docs/media/back-tap.gif) | ![黑猫走出便笺，等输入结束再回来](docs/media/typing.gif) | ![橘猫捧起纸张、贴好纸条并把它收进文件夹](docs/media/shortcuts.gif) |
| 左键单击或连点，后脚站在原地 | 编辑、选字和滚动时留在框外 | 复制、粘贴、保存等 8 种反馈 |

## 把它带到桌面

1. [下载最新版](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe)，双击运行。更新前先从托盘退出旧版，原有设置会保留。
2. 在「外观」里挑一只宠物，调整大小。喜欢保留 Windows 箭头就选「系统指针」，也可以选圆点、爪印或仅宠物。
3. 关闭设置窗口后，墨爪会留在通知区域。单击托盘图标可重新打开设置，右键可以切换宠物、暂停或退出。

![黑猫、橘猫、罗小黑、小棕狗、巴哥、腊肠犬、金毛、仓鼠和灰兔](docs/media/pets.png)

**临时暂停**　默认按 <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd>，再按一次继续。若快捷键已被占用，可在「偏好设置」改用 <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd>。

## 1.12.2 的背身拍爪

盯着两边的金色圆点看。左边是 1.12.1，右边是 1.12.2。两只猫收到相同的鼠标操作，依次演示背身、斜背身和靠近屏幕上沿时的左键单击。

[![同轨迹半速回放。旧版向外伸爪，新版贴近指针，用左前爪原地拍下](docs/media/back-tap-compare.gif)](https://github.com/JavaZeroo/InkPaw/releases/download/v1.12.2/InkPaw-1.12.2-back-tap.mp4)

[下载 60 帧慢放视频](https://github.com/JavaZeroo/InkPaw/releases/download/v1.12.2/InkPaw-1.12.2-back-tap.mp4)　·　[查看本次更新](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.12.2)　·　[复现动图](docs/development.md#复现首页动画)

新版会贴着指针站定，有时会盖住图标。点击会穿过宠物窗口，仍由下方的应用接收。靠近屏幕边缘时，猫的一部分可能超出画面。打字时它会照常走出编辑区。

## 试试这几件事

- **向上移动，再点一下。** 猫背对你时，鼠标圆点落在身体轮廓内。左键抬左爪，右键抬右爪。爪子拍下时会被身体自然挡住，波纹从落点散开。
- **慢慢拖动一个图标。** 前爪抓住目标，后腿按实际走过的距离换脚。突然拉远时，它会先追过去，靠近后再抓住。
- **滚一下滚轮。** 连续滚动只翻一次身。打字时它会留在编辑区外，可以在「偏好设置」关闭翻滚或自动避让。
- **打开「试玩场」。** 拖一拖毛线球，或在「动作」里用空格暂停、方向键逐帧看清落脚过程。

跟随手感和最高速度可以分开调节。默认的「自然」适合日常使用，「紧跟」适合频繁跨窗口移动。自动帧率跟随显示器刷新率，闲置和睡觉时降低刷新频率。

<details>
<summary><strong>输入、隐私与指针恢复</strong></summary>

墨爪使用鼠标位置、按键状态、焦点控件和编辑区边界驱动动画，不读取剪贴板或输入框正文，不保存键入内容。快捷键动画可关闭。部分自绘编辑器没有提供可靠的边界，避让效果可能不同。

选择圆点、爪印或仅宠物时，程序会临时隐藏普通系统箭头。任务管理器里可能有两个 InkPaw 进程，辅助进程负责在主程序退出或无响应时恢复指针。设置保存在 `%LOCALAPPDATA%\InkPaw\settings.ini`，程序不会自行添加开机启动项。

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

程序运行时可用 `.\build.ps1 -Stage -Test` 构建到 `build\candidate\` 并运行测试。动画由 C++17 和 Win32 实时绘制，首页动图使用同一套代码和预设输入生成。

| 想了解什么 | 从这里开始 |
| --- | --- |
| 如何追赶鼠标、缓和细小抖动 | [跟随与停靠](src/pointer.hpp) · [动作与转向](src/motion.hpp) |
| 后脚怎样踩住屏幕上的同一点 | [步幅与换脚](src/footwork.hpp) · [支撑点约束](src/contacts.hpp) |
| 身体姿态与背身拍爪 | [骨架投影](src/rig.hpp) · [背身专项测试](tests/backtap.hpp) |
| 本地测试与动图生成 | [开发指南](docs/development.md) · [演示工具](tools/showcase.py) |

欢迎在 [Issues](https://github.com/JavaZeroo/InkPaw/issues) 留下反馈。遇到动作异常时，请附上宠物、大小、显示缩放、刷新率和能复现问题的操作。

## 许可与致谢

原创代码与开发文档采用 [MIT 许可证](LICENSE)。桌面互动的灵感来自 [Cat Cursor](https://cat-cursor-xi.vercel.app/)。墨爪是独立的非官方项目，罗小黑等第三方角色形象的权利归原权利人所有，详见[权利说明](NOTICE.md)。
