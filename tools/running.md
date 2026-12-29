# 墨爪 1.9 · 跑步与落脚

## 怎么看视频

这次比较桌面版 1.8 的「自动」和 1.9 的「自然」。两版使用大小 84 的黑猫、平衡手感、100% 屏幕缩放。每个场景以 120 Hz 输入同一组整数鼠标坐标，调用各自的跟随、骨架与绘制代码。回放在本地离屏生成，未移动系统鼠标。猫的身体和四肢均由原生程序绘制，标线与读数由合成程序添加。坐标和速度使用 Windows 逻辑像素。视频为 1920 × 1080、60 FPS、无声，时长 22.22 秒。

| 起点（秒） | 场景 | 播放速度 |
|---:|---|---|
| 0.00 | 0 · 横划 720 像素，历时 0.60 秒 | 原速 |
| 2.50 | 0 · 同一次横划，放大前爪 | 1/32 |
| 6.77 | 1 · 突然折返 | 原速 |
| 10.32 | 2 · 慢走、加速、收步 | 原速 |
| 14.57 | 7 · 一次跳远 788 像素 | 1/2 |
| 18.97 | 8 · 沿椭圆转一圈 | 原速 |

原速隔帧播放，半速逐帧播放。前爪特写对齐两版同一时间的第 58 到 73 帧，每个采样点显示 16 帧，保持两侧放大倍数和各自机位不变。虚线对准这一回落地时近侧前爪的中心，圆点跟着前爪走。数值取同一只爪子触地期间的累计位移，不计抬起后的空中摆动。旧版第 61 至 69 帧移动了 51.37 像素，新版第 65 至 71 帧的位移小于 0.01 像素。两段实际触地时间不同。这个例子不能代表所有输入。

## 测量结果

`demo18.csv` 和 `demo19.csv` 包含每帧的时间、鼠标坐标、身体中心、速度与四个爪垫的最终投影坐标。`support.csv` 对每个场景逐帧统计。若爪垫高度与骨架地面高度 3.42 的差小于 0.0005，且整体腾空量小于 0.0005，就视为支撑。对同一爪子连续两帧都在支撑的样本，把爪垫在屏幕上的位移长度相加，再除以所有对应样本的身体中心位移长度之和。多只爪子同时支撑时，分子和分母均按爪子分别累加。该比值越低，表示脚掌落地后越稳。使用合成前的浮点坐标，画面上的描边、阴影、缩放和取整仍会产生细微差异。

| 回放 | 1.8 自动 · 触地滑动比例 | 1.9 自然 · 触地滑动比例 |
|---|---:|---:|
| 横划 | 74.77% | <0.01% |
| 折返 | 65.21% | <0.01% |
| 慢走、加速、收步 | 10.54% | 0.13% |
| 绕圈 | 44.85% | 0.39% |

横划从 0.25 秒开始。以身体中心到最终站位不足 1 像素为准，两版分别用 0.892 秒和 1.508 秒追上。原有「自动」速度现为「紧跟」。在「自然」档，横向最高速度等于设定大小 × 1.5 × 4.2。每周期从同一只脚落地算到下次落地，按方向缩短斜向和纵向步幅。大小 84 时横向每周期最多 126 像素，最快约 529 像素/秒，纵向约 407 像素/秒。启动、刹车、转弯和抬爪会影响瞬时速度。控件预览按自己的时间轴播放，桌面奔跑按真实位移推进。

`run18.csv` 和 `run19.csv` 分别记录 4 个方向、14 档鼠标速度的持续移动。预热 2 秒后统计 4 秒。角度由屏幕向下方向起算，90 度为向右。横向输入 300 像素/秒时，新版实际速度约 300，周期约 3.47 次/秒。输入 1200 像素/秒时，旧版每个周期前进约 258 像素，新版为 126 像素。鼠标本身的速度和点击位置始终不受影响。按住拖动、打字避让和跨屏切换沿用各自规则。

## 复现

本机使用 64 位 MinGW-w64、PowerShell、Python 3、Pillow、FFmpeg 和 Windows 自带的微软雅黑与 Consolas 字体。运行桌面程序不需要这些开发工具。将 1.8.0 的源码解压到 `build/v18`，并确认 `build/v18/src/application.hpp` 存在。重制视频需要约 2.6 GB 临时空间。以下命令从 1.9.0 的源码根目录运行。

```powershell
.\build.ps1 -Stage -Test
$lab = 'build/lab19'
$null = New-Item -ItemType Directory -Force -Path $lab
$flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-finput-charset=UTF-8','-O2','-ffast-math','-static','-s')
if (Test-Path 'build/nomanifest.specs') { $flags += '-specs=build/nomanifest.specs' }
$libs = @('build/resources.o','-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
foreach ($v in '18','19') {
    $inc = if ($v -eq '18') { '-Ibuild/v18/src' } else { '-Isrc' }
    & g++ @flags $inc tools/run-demo.cpp -o "$lab/demo$v.exe" @libs
    if ($LASTEXITCODE) { throw 'Replay build failed' }
    & "$lab/demo$v.exe" "$lab/demo$v.csv" "$lab/demo$v.bgra"
    if ($LASTEXITCODE) { throw 'Replay failed' }
    & g++ @flags $inc tools/run-trace.cpp -o "$lab/probe$v.exe" @libs
    if ($LASTEXITCODE) { throw 'Probe build failed' }
    & "$lab/probe$v.exe" "$lab/run$v.csv"
    if ($LASTEXITCODE) { throw 'Probe failed' }
}
python tools/run-film.py --stats
python tools/run-film.py --draft
python tools/run-film.py
```

只复核数字时，也可直接将测试包里的 `demo18.csv` 和 `demo19.csv` 放到 `build/lab19`，执行带 `--stats` 的命令。视频输出到 `build/lab19/demo.mp4`。性能日志 `benchmark-120hz.txt` 测量透明窗口提交速率，实际可见帧率还受显示器和桌面合成器影响。
