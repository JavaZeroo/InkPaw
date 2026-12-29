<p align="center">
  <img src="docs/media/mail-carrier.gif" width="100%" alt="墨爪 InkPaw 1.16.0 · 黑猫背上邮包，拖动、拍爪，复制时盖章，粘贴时投递" />
</p>

<p align="center">
  <strong><a href="https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe">下载 InkPaw.exe</a></strong>
  &nbsp; · &nbsp; <a href="https://github.com/JavaZeroo/InkPaw/releases/latest">更新记录与校验值</a>
  &nbsp; · &nbsp; <a href="使用说明.txt">使用说明</a>
  &nbsp; · &nbsp; <a href="README.en.md">English</a>
</p>

<p align="center"><a href="https://github.com/JavaZeroo/InkPaw/releases/tag/v1.16.0"><strong>v1.16.0</strong></a>　·　Windows 10 / 11 x64　·　单文件 1.47 MiB　·　免费试用　·　离线运行</p>

**墨爪** 是一只住在鼠标旁边的桌面宠物。你慢慢拖动文件，它就伸出前爪抓住，后脚一步一步跟着走。你双击，它连拍两下。等你开始打字，它会走到旁边，给正在写的那行字留出空间。

| 按住慢慢拖 | 打字时让开 | 快捷键小动作 |
| :---: | :---: | :---: |
| ![小棕狗用前爪按着金色圆点，后腿交替迈步](docs/media/dragging.gif) | ![黑猫走出便笺，等输入结束再回来](docs/media/typing.gif) | ![橘猫复制一张纸条，连续粘贴两次，再收进文件夹](docs/media/shortcuts.gif) |
| 前爪抓住，后脚轮流蹬地 | 选字和滚动时留在框外 | 连续粘贴，第二次拍得更快 |

## 把它带到桌面

1. [**下载 InkPaw.exe**](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe) 并双击运行。九只宠物、四种音效和邮差猫装扮都在这一个文件里。首次启动保留 Windows 箭头，已有旧版运行时，核对版本后再切换。
2. **试穿邮差猫。** 在「外观」里选黑猫或橘猫，点「试穿邮差猫」预览，再点「应用到桌面」。在日常模式下，按 <kbd>Ctrl</kbd> + <kbd>C</kbd> 给信件盖章，接着按 <kbd>Ctrl</kbd> + <kbd>V</kbd> 让它投递。想换回原样，点「取下装扮」。
3. **试用指针。** 在设置里按 <kbd>F1</kbd> 体验圆点和爪印。按 <kbd>Esc</kbd> 返回，或将喜欢的指针应用到桌面。

![黑猫、橘猫、罗小黑、小棕狗、巴哥、腊肠犬、金毛、仓鼠和灰兔](docs/media/pets.png)

关闭设置会收起到托盘。单击图标重新打开，右键可以暂停、恢复系统指针或退出。按 <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> 暂停或继续。若被占用，可在「偏好设置」切换到 <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>Shift</kbd> + <kbd>P</kbd>。

## 1.16.0 · 抓稳后，看看第一步

左右两只黑猫跟着同一条鼠标轨迹向右下方慢拖，画面以三分之一速度播放。A 和 B 分别标记两只后脚。看下方的落脚顺序，1.15 是 **A A B B A**，1.16 是 **B A B**。这条路线里两版的支撑脚都踩得稳，差别在于抓住鼠标后有没有多迈一步。

![同一条慢拖路线，左侧 1.15.0 有两次同脚连落，右侧 1.16.0 的后脚交替落地](docs/media/pickup-compare.gif)

| 合成回放 | 1.15.0 | 1.16.0 |
| --- | ---: | ---: |
| 3,240 次抓稳首秒，同一只后脚连续落地 | 1,253 次 | 0 次 |
| 同一批回放，落脚过早 | 1,989 次 | 0 次 |
| 松手后马上移动，396 个定向用例中把点击当成拖动 | 396 次 | 0 次 |

**支撑脚会滑吗？** 共 34,081 次拖动回放，分别检查承重爪相对首次落点的偏移和相邻贴地帧的位移。两项都没有超过 0.0025 个物理像素。部分轨迹重复使用，实体混合缩放双屏、真实中文输入法和连续 8 小时常驻仍待验证。

[验收数据与测试范围](docs/validation-1.16.md)　·　[复现动图](docs/development.md#复现首页动画)　·　[Roadmap #1](https://github.com/JavaZeroo/InkPaw/issues/1)

## 让它跟着应用切换模式

打开「偏好设置 → 应用规则与辅助功能」，选择已打开的程序或浏览 EXE，选好行为后点「添加或更新」。例如，给绘图软件选「精细操作」，保留系统指针并静音。给播放器选「收起宠物」，切回桌面就会恢复。前台应用稳定约 250 毫秒后才切换，托盘里可以查看原因和临时覆盖规则。

用 <kbd>Tab</kbd> 移动焦点，<kbd>Enter</kbd> 确认。这里还可以开启高对比度或减少动效。减少动效会保留行走和拍爪，暂停翻滚和快捷键动画等反应。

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

选择圆点、爪印或仅宠物时，程序会临时隐藏普通系统箭头。任务管理器里可能有两个 InkPaw 进程，辅助进程负责在主程序退出或无响应时恢复指针。登录启动默认关闭。若已开启，移动或删除 EXE 前请先关闭。

应用规则只在本机保存程序文件名，同名 EXE 共用一条规则，最多 32 条。设置保存在 `%LOCALAPPDATA%\InkPaw\settings.ini`，首次升级旧格式时会备份为 `settings.ini.pre-1.16`。如需回退，请先退出墨爪，按[使用说明](使用说明.txt)恢复设置。

</details>

<details>
<summary><strong>校验下载的 EXE</strong></summary>

当前版本没有代码签名。可在存放文件的目录打开 PowerShell，将下方命令输出的 SHA-256 与 [v1.16.0 发布说明](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.16.0) 中的值核对。

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\InkPaw.exe
```

v1.16.0 的 SHA-256 为 `0cb2309d0160b4dfcf6d84d5299688202e0e2159ad9e4ee56fa864807db2ee1a`。

</details>

## 从源码构建

在 Windows 上准备 x86_64 MinGW-w64（UCRT），确保 PowerShell 能找到 `g++` 和 `windres`。构建程序无需 Python 或 FFmpeg。

```powershell
git clone https://github.com/JavaZeroo/InkPaw.git
Set-Location InkPaw
.\build.ps1
.\release\InkPaw.exe
```

运行 `.\build.ps1 -Stage -Test -Extended` 可在 `build\candidate\` 生成一个独立副本并运行测试。[构建与分发说明](docs/distribution.md)列出了编译器版本、复现步骤和素材范围。

| 想了解什么 | 从这里开始 |
| --- | --- |
| 如何追赶鼠标、缓和细小抖动 | [跟随与停靠](src/pointer.hpp) · [动作与转向](src/motion.hpp) |
| 后脚怎样踩住屏幕上的同一点 | [步幅与换脚](src/footwork.hpp) · [支撑点约束](src/contacts.hpp) |
| 身体姿态与背身拍爪 | [骨架投影](src/rig.hpp) · [背身专项测试](tests/backtap.hpp) |
| 慢拖、跨屏和双击回放 | [步态验证](tools/validate-pulls.cpp) · [按下与松开时序](tests/input116.hpp) |
| 本地测试与动图生成 | [开发指南](docs/development.md) · [演示工具](tools/showcase.py) |

欢迎在 [Issues](https://github.com/JavaZeroo/InkPaw/issues) 留下反馈。遇到动作异常时，请附上宠物、大小、显示缩放、刷新率和能复现问题的操作。

## 许可与致谢

原创代码与开发文档采用 [MIT 许可证](LICENSE)。桌面互动的灵感来自 [Cat Cursor](https://cat-cursor-xi.vercel.app/)。墨爪是独立的非官方项目，罗小黑等第三方角色形象的权利归原权利人所有。角色和音效等素材的商业用途仍待确认，详见[权利说明](NOTICE.md)和[素材清单](docs/distribution.md)。
