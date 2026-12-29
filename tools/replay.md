# 网页与桌面端的同轨迹测试（1.3 与 1.4）

此页保留历史测试流程。复现这组结果请在 1.4.0 源码目录运行。1.5 的流程见 [拍爪与慢走](steps.md)。

[Cat Cursor 试玩页](https://cat-cursor-xi.vercel.app/) 在独立的 Chrome 测试页面运行，左栏是试玩区的实际画面。中栏和右栏是 1.3 和 1.4 桌面程序中相同的输入处理、跟随和绘制代码，在同一条鼠标轨迹下离线渲染。测试工具只生成合成输入，不采集本机的真实鼠标或键盘记录。

## 测试条件

- 测试窗口为 1360 × 840 逻辑像素，录制比例为 1.5。浏览器时钟按约 16.67 毫秒一帧推进。每帧先派发输入，再推进到该帧的结束时刻。浏览器内部动画可能在自己的刷新时刻更新。
- 桌面两栏均用 84 像素黑猫、默认眼睛、描边与阴影、12 秒入睡。1.4 用「平衡」。网页使用原始默认值。三个画面按每段共同的固定区域裁切，统一叠加代表真实输入位置的黄点。
- 网站开场和移向毛线球的过渡不计入成片。完整输入文件共 2520 行，成片 2210 帧，60 FPS。网页有毛线球，桌面呈现实际拖动反应。视频不包含音频。
- 轮廓中心按每帧灰度低于 45 的像素坐标求平均，换算为逻辑像素。范围为这一段中最大值减去最小值。这个指标会受到姿态、摆尾和黑色特效影响，只用来观察运动趋势。视频的帧率和桌面端实时性能分开测量。
- `mouse.csv` 每行依次为帧号、相对结束时刻（毫秒）、场景编号、鼠标 X、鼠标 Y、按键掩码、滚轮变化和网页裁切区域左上角坐标。按键掩码中 1、2、4 分别对应左、右、中键。负场景编号只用于准备或转场。

## 复测步骤

这些工具仅用于生成对比视频。运行桌面小猫不需要这些依赖。复测需要可调用的 MinGW-w64、Chrome、Node.js、Playwright、Python 3、Pillow、NumPy 和 FFmpeg，预留约 2 GB 临时空间。把 1.3 源码解压到 `build/v13`，在 1.4 项目根目录运行以下命令。第二条命令生成轨迹，第三条通过浏览器访问公开试玩区。

```powershell
.\build.ps1 -Stage
node tools/mouse-path.js
node tools/capture-web.js
$flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-finput-charset=UTF-8','-O2','-ffast-math','-static','-s')
if (Test-Path build/nomanifest.specs) { $flags += '-specs=build/nomanifest.specs' }
$libs = @('-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
foreach ($v in '13','14') {
    $inc = if ($v -eq '13') { '-Ibuild/v13/src' } else { '-Isrc' }
    $runner = "build/lab14/engine$v.exe"
    & g++ @flags $inc tools/replay.cpp build/resources.o -o $runner @libs
    if ($LASTEXITCODE) { throw 'Replay build failed' }
    & $runner build/lab14/mouse.csv "build/lab14/v$v.csv" "build/lab14/v$v.bgra"
    if ($LASTEXITCODE) { throw 'Replay failed' }
}
python tools/motion-film.py --measure
```

视频在 `build/lab14/same-input.mp4`。给最后一条命令加上 `--draft` 可只检查九个段落的版面。录制日期、网站更新、启动状态与不同的浏览器版本可能影响网页结果。桌面端的测试不会改变正在运行的宠物或用户设置。
