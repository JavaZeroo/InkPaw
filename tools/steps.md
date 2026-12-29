# 墨爪 1.5 拍爪与慢走复测

视频取自 [Cat Cursor 试玩页](https://cat-cursor-xi.vercel.app/) 的真实浏览器画面，以及 1.4.0 和 1.5.0 两个版本的桌面动画代码。所有输入由脚本生成，没有采集用户的实际键鼠记录。网页只用于观察，软件包不包含网页的代码、截图或模型。运行桌面宠物无需以下测试工具。

## 怎样看视频

| 时间 | 画面 |
|---|---|
| 0 秒 | 面向右、下、上的三次原速单击 |
| 2.65 秒 | 侧身单击，四分之一速 |
| 5.65 秒 | 正面单击，四分之一速 |
| 8.65 秒 | 连点四次，二分之一速 |
| 11.52 秒 | 每秒 12 逻辑像素，水平慢走 |
| 18.13 秒 | 每秒 24 逻辑像素，斜向走 |
| 23.75 秒 | 每秒 36 逻辑像素，向下走 |
| 28.37 秒 | 每秒 57 逻辑像素，向左走后停步 |

黄点标出实际输入坐标。水平走路时每小格相隔 10 逻辑像素。各段使用相同的固定裁切区域对齐三栏，慢放由重复源帧得到。阴影、摆尾、肢体和轮廓均保留各自原有的绘制结果。按键时间轴上方的橙线表示按住左键的时间。

## 输入和统计口径

- 每秒 60 次输入，逻辑画布 1360 × 840，渲染倍率 1.5。桌面用 84 像素黑猫、平衡档和默认外观。浏览器从独立 Chrome 测试窗口采集，使用页面默认值。每个时间段开始时派发事件，在该时间段结束时采样。页面有自己的内部更新时钟，网页与桌面可能相差约一帧。
- `mouse.csv` 依次记录帧号、结束时刻（毫秒）、场景、鼠标横纵坐标、按键掩码、滚轮和裁切区域左上角横纵坐标。负场景为准备或转场。0 到 7 是八方向单击，8 为坐姿，9 为连点，10 为切换到拖动，11 到 14 为走路。共 3810 条输入，1915 帧有效画面，选段和慢放后输出 1949 帧。
- 两个桌面版本使用同一份离线驱动。转角来自骨架实际朝向 `bodyYaw`，从按下前最后一帧开始，测量随后约 433 毫秒的最大绝对变化。连点按落爪特效强度上升越过 0.6 的次数统计。网页不做关节数值估测。
- 滑动比例是四只脚在连续两帧都着地时，脚掌中心的屏幕移动距离之和，除以相同脚和相同时段的身体中心位移之和。着地判据为脚掌高度与骨架地面基准 3.42 的差小于 0.0005。排除步行末尾静止的 37 帧。比例越小，脚掌越稳。该指标描述计算出的关节位置，最终显示还会受抗锯齿、合成和屏幕刷新影响。
- 测试用固定种子，日常启动时会换种子。步幅、抬脚和尾巴会有轻微差别。连续慢走与转身、急停、奔跑、屏幕边缘属于不同的测试条件，急转和跑动允许伸腿约束逐渐放松。
- 另有 `tests/footwork.hpp` 的 1152 条行走测试。它们在 6 种帧率、8 个方向、2 个缩放比例、3 种大小和 4 档速度下运行，每条轨迹取末 4 秒，与视频中 4 段 60 Hz 实例的统计范围不同。

## 复现步骤

请在 1.5.0 源码包的根目录运行以下命令。将 1.4.0 的源码包解压至 `build/v14`，确认能看到 `build/v14/src`。运行这些命令需要 Windows、MinGW-w64、Python 3、Pillow、NumPy、FFmpeg、Chrome、Node.js 和可由 Node 加载的 Playwright。建议预留约 2 GB 空间。独立浏览器测试需要联网访问公开试玩页。

```powershell
.\build.ps1 -Stage -Test
node tools/tap-path.js build/lab15
node tools/capture-web.js build/lab15
$flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-finput-charset=UTF-8','-O2','-ffast-math','-static','-s')
if (Test-Path build/nomanifest.specs) { $flags += '-specs=build/nomanifest.specs' }
$libs = @('-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
foreach ($v in '14','15') {
    $inc = if ($v -eq '14') { '-Ibuild/v14/src' } else { '-Isrc' }
    $runner = "build/lab15/enginev$v.exe"
    & g++ @flags $inc tools/replay.cpp build/resources.o -o $runner @libs
    if ($LASTEXITCODE) { throw 'Replay build failed' }
    & $runner build/lab15/mouse.csv "build/lab15/v$v.csv" "build/lab15/v$v.bgra"
    if ($LASTEXITCODE) { throw 'Replay failed' }
}
python tools/steps-film.py --measure
```

视频位于 `build/lab15/comparison.mp4`，给最后一条命令加上 `--draft` 可只检查版面。网页更新与启动时间会影响画面。源文件中的 `tools/gait-trace.cpp` 还可替换上面的 `tools/replay.cpp` 单独编译，直接运行会打印 120 Hz 下不同速度的滑动统计，附加一个 CSV 路径可保存整段关节坐标。
