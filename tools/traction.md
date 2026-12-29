# 墨爪 1.10 · 速度与落脚

## 同轨迹回放

`InkPaw-1.10-run.mp4` 时长 31.60 秒，1920 × 1080，60 帧/秒，无声。1.9 与 1.10 分别用各自的跟随、骨架和绘制代码在本地离屏运行。大小 84，黑猫，平衡手感，100% 缩放。每个场景在 120 Hz 输入相同的整数鼠标坐标，场景 9 同时按下与松开左键，场景 10 同时单击。视频使用原生程序画出的猫，金色圆点、标线和读数在合成时添加。输入均为模拟数据，无需操纵桌面鼠标。

| 起点（秒） | 内容 | 播放 |
|---:|---|---|
| 0.00 | 1.9 紧跟、1.10 自然、1.10 紧跟同时横移 720 像素 | 原速 |
| 2.50 | 两版紧跟起跑，第 30 到 36 帧 | 1/60 |
| 6.50 | 急停折返 | 原速 |
| 10.05 | 两版紧跟转身，第 160 到 164 帧 | 1/72 |
| 13.65 | 按住快速拖动，等待追上，再转向拉回 | 1/2 |
| 19.95 | 追赶中点击 | 1/2 |
| 23.95 | 椭圆轨迹 | 原速 |
| 27.20 | 旧版自然与新版自然、紧跟对比，鼠标跳转 788 像素 | 1/2 |

原速每隔两次采样播放一帧，半速逐帧播放。两次放大均以各自片段第一帧的前爪中心为固定参考，使用同一时间段、同一只脚、相同缩放。标注数值为当前位置与起点间的直线距离，单位为桌面像素。两个片段中两版的近侧前爪在每一个采样时刻都处于地面高度。起跑 50 毫秒内，旧版前爪偏移 39.02 像素。折返 33.3 毫秒内，偏移 28.67 像素。新版这两个片段四舍五入到小数点后两位均为 0.00。

## 测量方法

`demo19.csv` 与 `demo191.csv` 分别为 1.9 的自然和紧跟，`demo20.csv` 与 `demo201.csv` 分别为 1.10 的自然和紧跟。每份文件 3410 行数据。场景 0 到 10 依次为横移、折返、慢走加速与收步、向下、向上、右下、左上、瞬移、绕圈、拖动、追赶时点击。场景 3 至 6 的鼠标持续运动到片尾。`run*.csv` 使用同一命名规则，包含 4 个方向和 14 个输入速度下的匀速追赶结果。

`support.csv` 从最终骨架独立计算每只脚的位移。相邻两帧同一爪垫的高度都与地面高度 3.42 相差不到 0.0005，且身体腾空量也小于 0.0005 时，计为一对连续触地样本。`maxSlipPx` 是每一对样本的爪垫中心位移的最大值。`slipPct` 是这些爪垫位移长度之和除以对应身体中心位移长度之和，再乘以 100。多脚同时着地时每只脚分别计入。CSV 保留 5 位小数，存在取整误差。1.9 的拖动姿势将抓住目标的前爪也画在地面高度，故该场景的旧数据会包括跟随目标的手腕移动。

| 紧跟模式 | 1.9 单次最大偏移（像素） | 1.10 单次最大偏移（像素） |
|---|---:|---:|
| 横移 | 29.6144 | <0.001 |
| 急停折返 | 25.1889 | <0.001 |
| 慢走加速与收步 | 1.7322 | <0.001 |
| 绕圈 | 15.0522 | <0.001 |
| 追赶时点击 | 18.4275 | <0.001 |

1.10 的所有速度选项都限制每帧位移，先抬脚才能换落点。快速拖动时允许猫落后，目标回到可触及的范围后再抓住。纵向和低刷新率时会缩短单步。大小 84、60 Hz 及以上的水平直跑峰值，悠闲约 529、自然约 806、紧跟约 1058 个逻辑像素/秒。测试中，鼠标直接跳转 788 像素，三个档位完全停到目标位置分别约需 1.63、1.12、0.89 秒。另一个 720 像素的横移场景持续移动了 0.60 秒，不能用这两组时间相互替换。

## Windows 验证

从工作区根目录运行 `.\build.ps1 -Stage -Test`。`tests/gallop.hpp` 验证 9720 条匀速轨迹、起步、刹车、反向和转弯。`tests/footwork.hpp` 检查 1152 条慢走轨迹。`tests/traction.hpp` 在独立统计地面高度的同时，逐帧将支撑脚与本次着地的首个屏幕坐标比较。覆盖 567 条追赶中点击轨迹，1944 条混合轨迹，拖动、按键、摇晃、滚轮、睡眠、打字让位和返回、屏幕缩放、帧间隔波动等，以及 44,418 帧试玩场。光栅测试将身体坐标分为窗口的整数位置和位图内的小数余量，读取绘制后的透明度并检验坐标还原。

`.\build\candidate\InkPaw.exe --benchmark 120 84 6` 在独立透明窗口中运行自然档步行和紧跟档快速折返。计时包含跟随、骨架、绘制、图层提交和窗口坐标检查。`maxSlipPx` 将系统返回的窗口位置与位图内的支撑脚中心相加，再与这次着地的首个位置比较。`fps` 统计程序成功提交的帧，实际显示还受系统合成、显示刷新率与其他程序负载影响。这些数字度量爪垫中心，描边、身体起伏、遮挡和抬脚后摆动会改变轮廓。

## 复现视频和数据

只重新计算表格时，将测试包中的四个 `demo*.csv` 放到 `build/lab20`，安装 Pillow 后运行 `python tools/traction-film.py --stats`。要从头生成视频，使用 MinGW-w64、PowerShell、Python、Pillow 和 FFmpeg。先解压 1.9.0 源码包到 `build/v19`，确认有 `build/v19/src/application.hpp`。从 1.10 工作区执行以下命令。中间的原始图像文件共约 6.8 GB。

```powershell
.\build.ps1 -Stage
$lab = 'build/lab20'
$null = New-Item -ItemType Directory -Force -Path $lab
$flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-finput-charset=UTF-8','-O2','-ffast-math','-static','-s')
$libs = @('build/resources.o','-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
if (Test-Path 'build/nomanifest.specs') { $flags += '-specs=build/nomanifest.specs' }
foreach ($v in '19','20') {
    $inc = if ($v -eq '19') { '-Ibuild/v19/src' } else { '-Isrc' }
    & g++ @flags $inc tools/run-demo.cpp -o "$lab/demo$v.exe" @libs
    if ($LASTEXITCODE) { throw 'Demo build failed' }
    & g++ @flags $inc tools/run-trace.cpp -o "$lab/probe$v.exe" @libs
    if ($LASTEXITCODE) { throw 'Trace build failed' }
    foreach ($mode in -1,-2) {
        $id = if ($mode -eq -2) { $v+'1' } else { $v }
        & "$lab/demo$v.exe" "$lab/demo$id.csv" "$lab/demo$id.bgra" $mode
        if ($LASTEXITCODE) { throw 'Replay failed' }
        & "$lab/probe$v.exe" "$lab/run$id.csv" $mode
        if ($LASTEXITCODE) { throw 'Trace failed' }
    }
}
python tools/traction-film.py --draft
python tools/traction-film.py
```

视频保存在 `build/lab20/demo.mp4`。把输出图像文件名换成单独一个 `-` 可以仅生成 CSV。保留旧版 9 场景回放接口时可以省略最后一个档位参数。
