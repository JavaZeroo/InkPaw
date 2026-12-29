# 墨爪 1.7 的回头与入睡测试

## 对照视频

| 视频时间 | 画面 | 速度 |
|---|---|---|
| 0.00 至 4.48 秒 | 网页实录、墨爪 1.6、墨爪 1.7 在同一段鼠标操作后停下，坐好，趴下睡觉 | 原速 |
| 4.48 至 12.72 秒 | 1.7 从侧面、斜后方、正后方分别坐下回望 | 半速 |
| 12.72 至 15.75 秒 | 三个方向分别沿原路径轻推鼠标，直到伸完懒腰 | 原速 |

视频为 1920 × 1080、每秒 60 帧、无声。右下角标出当前片段在原始输入中的经过时间。半速段将每个采样显示两帧。对照图使用第一段的第 27、67、104、156 和 233 帧，依照新版的动作进度标注。三个版本使用一致的取帧时间和裁切范围，没有为对齐动作单独改变播放速度。

第一段的网页画面由独立 Chrome 测试页采集自 [Cat Cursor](https://cat-cursor-xi.vercel.app/)。Chrome 视口 1360 × 840，设备比例 1.5。网页和墨爪依次重放相同的合成鼠标路径。两版桌面程序调用各自的 Motion、Follow、Rig、Artist 生成动画帧，黑猫大小 84，缩放 150%。每个机位使用固定视野，唤醒时沿用之前的视野。回放把闲置时间设成 2 秒，用户设置保持不变。网页只提供对照画面，桌面端使用本地程序绘制。

## 测量

- `mouse.csv` 是 60 Hz 下的合成输入。场景 -1 只更新动画状态，0 是与网页对照的动作，1 至 4 是正面、侧面、斜后方和背面的休息动作，5 至 8 是相应的唤醒动作。正面路径供数值检查使用。没有采集电脑上的真实鼠标或键盘输入。
- `v16.csv` 和 `v17.csv` 各含 1,985 帧。身体转向取 `bodyYaw` 和该方向刚停下时身体朝向的最小夹角。头部转角取当帧 `faceYaw` 与 `bodyYaw` 的最小夹角。记录中 `neck` 保留方向，角度列以弧度为单位。视频标注两者的绝对值，转换成度，保留一位小数。唤醒后允许正常跟随新的移动方向。
- `tools/rest-film.py` 在输出前逐帧比较两版记录的帧号、时刻、身体朝向、中心坐标。`tests/check.cpp` 的 `testRestGaze` 在同一姿势下分别启用和关闭回望，比较肩、胯、膝、足端和尾巴，同时检查头部转速、连续性以及不同刷新率下的进度。起身与再次入睡的时机经过调整，检查骨架时使用同一帧的相同姿态，避免混入这些时序变化。
- 1.7 中侧坐保留少量侧脸，趴下后再向前看。正背向时，回头量限制在约 125°，保留一侧肩膀作为支点。起身被点击或滚轮打断时，从上一帧姿态起身，动作立即开始。动态更新测试覆盖 30、60、90、120、144、165、240、360 和 540 Hz。实际画面帧率还取决于显示器与桌面合成器。

## 复现

在 1.7 源码包根目录运行，将 1.6.0 的源码解压至 `build/v16`。需要 Windows、MinGW-w64、Node.js、Playwright、Chrome、Python 3、Pillow 和 FFmpeg。预留约 1.5 GB 用于未压缩帧。只有采集公开网页这一步需要网络。若只跑动画与 Windows 测试，执行第一行即可。

```powershell
.\build.ps1 -Stage -Test
node tools/rest-path.js build/lab17 --web
node tools/capture-web.js build/lab17
node tools/rest-path.js build/lab17
$flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-finput-charset=UTF-8','-O2','-ffast-math','-static','-s')
if (Test-Path build/nomanifest.specs) { $flags += '-specs=build/nomanifest.specs' }
$libs = @('-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
foreach ($v in '16','17') {
    $inc = if ($v -eq '16') { '-Ibuild/v16/src' } else { '-Isrc' }
    $runner = "build/lab17/enginev$v.exe"
    & g++ @flags $inc tools/replay.cpp build/resources.o -o $runner @libs
    if ($LASTEXITCODE) { throw 'Replay build failed' }
    & $runner build/lab17/mouse.csv "build/lab17/v$v.csv" "build/lab17/v$v.bgra" 2
    if ($LASTEXITCODE) { throw 'Replay failed' }
}
python tools/rest-film.py
```

视频和静帧输出至 `build/lab17/comparison.mp4` 和 `build/lab17/lookback.png`。若要检查裁切、字幕和取帧，使用 `python tools/rest-film.py --draft`。公开网页可能更新，重新采集后请检查画面是否仍在固定视野内。
