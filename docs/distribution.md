# 墨爪 InkPaw 1.17.1 · 构建、发布与素材登记

本页记录 [Roadmap #1](https://github.com/JavaZeroo/InkPaw/issues/1) 中与 Windows x64 分发有关的构建输入、测试范围及待核事项。**[v1.17.1](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.17.1) 供免费试用，EXE 尚未签名。** Release 只提供一个程序附件 [InkPaw.exe](https://github.com/JavaZeroo/InkPaw/releases/download/v1.17.1/InkPaw.exe)，SHA-256 见[发布说明](releases/v1.17.1.md)。下文的 `-Original` 仅供内部检查。正式销售和宣传仍需独立审核。

## 选择构建

在仓库根目录运行 PowerShell，使用 `-Stage` 保留现有的 `release` 目录。

| 用途 | 命令 | 临时验证目录中的文件 | 包含内容 |
| --- | --- | --- | --- |
| 1.17.1 主程序 | `.\build.ps1 -Stage -Test` | `build/candidate/InkPaw.exe` | 8 只内置宠物及 4 种音效 |
| 内部素材检查 | `.\build.ps1 -Stage -Original -Test` | `build/asset-check/InkPaw.exe` | 8 只内置宠物，无宠物音效 |

两种构建使用同一套内置宠物、外观控件、步态和点击逻辑。八只宠物均可调整眼睛颜色、试穿和取下邮差装扮。首次使用及恢复默认时选择黑猫与系统指针。主程序读取 `%LOCALAPPDATA%\InkPaw\settings.ini`。若主配置缺失且仅有可读的旧独立配置，会询问是否导入，并保留原文件。内部检查构建使用 `settings-original.ini`。配置中的角色不可用时回到黑猫。

`-Original` 同时将 `INKPAW_ORIGINAL` 传给 C++ 编译器与 Windows 资源编译器。内部检查构建排除四个音效资源，仍可使用系统输出音量变化触发无声动作。

**配色与升级。** [海蓝样例](../themes/sea.inkpaw)随源码提供，独立于程序。首次改写旧设置前保存 `.pre-1.17` 快照。回退时先退出、保留新设置副本、再将快照复制回原文件名。正式发售前按[签名与渠道预审](signing.md)核实主体、时间戳及签后验签。

**插件边界。** 主程序可以独立运行，默认不加载插件。使用 `--plugin` 时只应指定受信任的本地原生 DLL。用户确认后仅本次加载。插件在宿主进程内执行，遵循各自的许可和数据处理方式。分发检查请从无插件的环境开始，公开发布流程不附带插件。扩展方式见[插件说明](plugins.md)。

## 素材与权利状态

以下编号用于追踪审核事项。标为“待核”的条目均缺少已确认的销售或宣传范围，适用地区、发行渠道和期限均未定。商业发布前逐项补充对应的凭证编号、用途、地区、渠道及起止日期。合同与原始凭证由发行方内部保管。

| 登记号 | 素材与来源 | 用途与当前处理 | 商业发布前 |
| --- | --- | --- | --- |
| IP01 | 项目代码和开发文档，[LICENSE](../LICENSE) 与 [NOTICE](../NOTICE.md) | 两种构建内置原始 MIT 许可及版权声明，资源 201 | 核对贡献与第三方依赖的随附声明 |
| IP02 | 产品名称“墨爪 InkPaw”与 [图标生成器](../tools/icon.cpp) | 程序名称、图标及托盘，两种构建均包含 | 名称、商标及图形权属待核 |
| IP03 | [宠物目录](../src/pets.hpp)、[绘制](../src/animal.hpp)和[骨架](../src/rig.hpp) | 黑猫 0、橘猫 1、小棕狗 2、巴哥 3、腊肠犬 4、金毛 5、仓鼠 6、灰兔 7。两种构建均包含 | 每款角色造型与宣传用途待核 |
| IP05 | [邮差装扮](../src/animal.hpp) 与 [盖章道具](../src/keyprops.hpp) | 八只内置宠物共用，免费试穿与取下 | 核对商业素材与宣传使用范围 |
| FX01 | [call.wav](../assets/call.wav) | 猫叫，资源 101，仅个人试用 | 待核 |
| FX02 | [purr.wav](../assets/purr.wav) | 猫呼噜，资源 102，仅个人试用 | 待核 |
| FX03 | [bark.wav](../assets/bark.wav) | 犬叫，资源 103，仅个人试用 | 待核 |
| FX04 | [squeak.wav](../assets/squeak.wav) | 仓鼠及灰兔回应，资源 104，仅个人试用 | 待核 |
| RT01 | WinLibs x64、MinGW-w64、GCC 静态运行时、系统 UCRT 和 Win32 接口 | 两种构建均使用，见 [编译及链接参数](../build.ps1) | 逐项核对实际链接组件、许可证、例外条款及随附文本 |
| PR01 | 首页动画、角色图集和开发工具输出 | 演示独立于 EXE，商店素材另行审核 | 针对获准角色重新录制。网页画面、字体、商店图文及其他外部内容另行核验 |

[音效转换脚本](../tools/sounds.py) 记录了四个生成音效的截取、降混与转换方式。原始生成记录及其使用范围有待补充。主程序将仓库的 [NOTICE](../NOTICE.md) 嵌入资源 202，内部检查构建使用 [独立说明](original-notice.txt)。源码许可不扩展到角色、商标和其他独立素材。

## 通过 GitHub Actions 发布

从 v1.16.0 开始，发版统一使用 [Windows verification and release](https://github.com/JavaZeroo/InkPaw/actions/workflows/windows.yml)。

1. 更新程序版本、README、演示和验收记录。按[示例](releases/v1.17.1.md)编写 `docs/releases/vX.Y.Z.md`。首行一级标题作 Release 名称，空一行后是正文。用下方复现脚本得到的 SHA-256 小写摘要独占一行。
2. 将代码、脚本和文档合入 `main`。在 Actions 中选择 **Run workflow** 可预演完整构建和校验，不会发布。确认候选提交后创建并推送对应版本标签。普通分支推送不会触发发布。
3. 两个 Windows 验证任务均通过后，发布任务核对标签、提交和文件摘要，对同一份 EXE 生成 [GitHub 构建来源证明](signing.md)，只把公开构建的 `InkPaw.exe` 放入 Release。内部素材检查程序不参与传递。已有同名 Release 时只校验，避免覆盖已交付的文件。
4. 核对发布页的文件名、版本、直链和下载后的哈希，确认首页、使用说明和发布说明中的版本、链接与校验值一致。失败时先查工作流日志，临时网络问题可在 Actions 重跑。变更程序内容请发新版本。已发布的标签与下载链接保留。

## 双构建与检查

使用 WinLibs x64 POSIX UCRT `16.2.0-14.0.0-r3`，GCC 16.2.0 和 Binutils 2.47.20260726。将 `mingw64\bin` 放在 PATH 首位。CI 按 [WinGet 对应版本的 x64 清单](https://github.com/microsoft/winget-pkgs/blob/master/manifests/b/BrechtSanders/WinLibs/POSIX/UCRT/16.2.0-14.0.0-r3/BrechtSanders.WinLibs.POSIX.UCRT.installer.yaml) 固定压缩包及 SHA-256。日常开发仍可直接调用 `build.ps1` 使用其他兼容工具链。

```powershell
.\tools\reproduce.ps1 -Test
.\tools\reproduce.ps1 -Original -Test
```

[复现脚本](../tools/reproduce.ps1) 验证本机编译器与链接工具的版本，将当前源码分别复制到新的 `build/repro/<编号>/a` 和 `b`，在两处独立生成图标、资源和程序。只有 a 包含测试。内部检查构建仅嵌入对应的声明，排除四个音效文件。若未签名 EXE 的 SHA-256 不一致，脚本会终止。通过时打印测试副本的完整路径。正式候选应从固定提交的干净检出运行，脚本不会自动检查工作区是否有未提交的改动。

- [Windows CI](../.github/workflows/windows.yml) 在拉取请求中分别运行两种构建的快速回放和双构建，手动或推入 `v*` 标签时运行 `-Test` 和额外的步态矩阵，原生编辑区测试跳过时该验证失败。构建任务只有读取权限。手动预演包含文件传递和 SHA-256 核对，发布步骤只在推送版本标签时运行。
- 两种构建的快速回放覆盖动作与绘制、输入队列、跨屏 DPI、慢拖临界速度、设置迁移和会话中断。[候选检查](../tests/candidate.cpp) 以数据方式读取 EXE，核对资源、角色和命令。可直接运行 `.\build.ps1 -Stage -Quick`，内部检查构建另加 `-Original`。
- 主程序 `-Test` 运行完整的 Windows 集成与编辑器测试。内部检查构建 `-Test` 运行专用检查并增加慢拖、光栅落点、追赶后点击、复杂混合轨迹及试玩场回放。此套测试未覆盖主程序全部原生窗口和编辑器路径。
- 放行前分别核对支撑爪相对首次落点、连续贴地两帧的屏幕位移。两项超过 0.0025 物理像素的次数都应为零。另查停步、转向与换脚的实时和慢放画面。
- 分开列出实际通过、跳过及未执行的检查。真实多屏、不同缩放、高刷新率、会话切换、输入法及指针恢复需在目标环境实测。主程序的 `-TestPointer` 会实际切换系统指针，仅在专用交互桌面手动运行。
- 商业发布前核清上表，对照分发渠道验签并记录发布者、版本与回退步骤。对签名后的最终文件重新计算 SHA-256，勿沿用签名前的比对结果。
