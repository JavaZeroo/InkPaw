# 墨爪 1.8 追赶、转向与快捷键

在 [Cat Cursor 网页](https://cat-cursor-xi.vercel.app/) 的独立 Chrome 测试页和两版桌面渲染器中，回放同一条带时间戳的合成路径。视频里的黄色圆点标出鼠标。网页使用默认设置，桌面使用大小 84、平衡手感、黑猫、默认眼睛、描边与阴影。测试窗口为 1360 × 840，按 150% 采样，浏览器时钟以每秒约 60 帧推进。网页截图只用于比较。桌面跟随、骨架和绘制由程序独立实现，EXE 不包含网页脚本或画面。

## 结果

取各段第一次改变鼠标位置起的 30 帧，比较每帧黑猫轮廓中心与网页的水平距离，取绝对值再平均，单位为逻辑像素。两侧都使用灰度小于 45 的像素，排除下方的毛线球。姿态、尾巴、起始朝向与浏览器帧时钟都会影响这个指标。它描述一次回放的屏幕位置差，不能表示任意输入下的误差范围。

| 同步测试 | 1.7 | 1.8 固定 2400 | 1.8 自动 |
|---|---:|---:|---:|
| 8 帧横扫 760 像素 | 19.30 | 138.37 | 5.05 |
| 1 帧跳转 788 像素 | 248.15 | 8.84 | 8.80 |
| 连续快速折返 | 30.01 | 189.65 | 6.56 |

在 788 像素的跳转中，网页轮廓中心在追赶中段每帧移动的中位数为 39.39 像素。连续划动的实测速度更高。自动模式对跳转使用随距离变化的限速，最大 2400 像素/秒。连续快划仍有 7200 像素/秒的上限。这些参数根据观察调节，无法推断网页内部的精确公式。

1.7 在同一次跳转首帧的身体中心移动了 584.53 像素，1.8 自动模式为 4.32 像素。这个量使用桌面渲染器的浮点身体中心坐标。速度限制约束的是身体中心的二维移动距离，四肢、尾巴、视角和像素取整会让轮廓中心有所不同。固定 1200、1800、2400 三档从跳转开始到身体中心距鼠标小于 66 像素分别花费约 700、534、450 毫秒。跨屏重新放置、避让打字区域和按住拖动使用单独规则。

另做了 14 组不同距离、停顿时长和划动帧数的测试。表格见测试包中的 `spectrum/distance.csv`。这些场景使用全部移动和随后 20 帧，平均横向差在约 4 至 32 像素之间。特别快的连续横扫会触及上限。坐下时桌面版保留原来的身体朝向，和网页的起点可能不同。

微动测试在两个桌面版本中用 120 Hz 更新，隔帧录成 60 FPS。鼠标前 4 秒左右各晃动 13 像素，频率为 1.3 Hz，同时有约 1 像素的纵向变化。身体朝向的横向分量跨到另一侧并超过 0.71 时计一次。1.7 共换侧 5 次，身体中心横移范围 107.05 像素。1.8 换侧 0 次，横移范围 18.02 像素。接着向左移动 142 像素，两版均正常向左转身。

## 视频与快捷键

视频 1920 × 1080，60 FPS，时长 27.7 秒，无声。0 秒比较跳转，4.4 秒比较折返，8.3 秒比较固定速度，10.9 秒开始轻晃，16.9 秒起预览八个快捷键。慢放采用重复帧。快捷键片段直接调用预览函数，不向 Windows 或任何其他应用发送组合键。普通按键、额外修饰键、按住不重复、快速换键、拖动、输入框旁等待、暂停和关闭功能均有程序化测试。组合键动画不表示前台程序一定执行了相关操作。

## 复现方法

开发环境使用 MinGW-w64、Node.js、Playwright、Chrome、Python 3、Pillow、NumPy、FFmpeg。预留约 2 GB 的临时空间。将 1.7.0 的源码解压到 `build/v17`，确认其中包含 `src` 目录。日常运行桌面程序无需这些工具，也不需要联网。

在 1.8.0 的源码根目录用 PowerShell 执行下列命令。`capture-web.js` 会打开独立 Chrome 测试页面，使用合成输入。只在需要重新采集网页时执行访问网页的两行命令。

```powershell
.\build.ps1 -Stage -Test
$lab = "build/lab18"
node tools/speed-path.js "$lab/speed"
node tools/speed-samples.js "$lab/spectrum"
node tools/capture-web.js "$lab/speed" --wide
node tools/capture-web.js "$lab/spectrum" --wide
$flags = @('-O2','-std=c++17','-municode','-static','-s','-ffast-math','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-finput-charset=UTF-8')
if (Test-Path 'build/nomanifest.specs') { $flags += '-specs=build/nomanifest.specs' }
$libs = @('build/resources.o','-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
foreach ($name in 'v17','v18','slow','middle','fixed') {
    $inc = @('-Isrc')
    if ($name -eq 'v17') { $inc = @('-DINKPAW_LEGACY_REPLAY','-Ibuild/v17/src') }
    if ($name -eq 'slow') { $inc += '-DINKPAW_REPLAY_SPEED=1200' }
    if ($name -eq 'middle') { $inc += '-DINKPAW_REPLAY_SPEED=1800' }
    if ($name -eq 'fixed') { $inc += '-DINKPAW_REPLAY_SPEED=2400' }
    & g++ @flags @inc tools/replay.cpp -o "$lab/$name.exe" @libs
    if ($LASTEXITCODE) { throw 'Replayer build failed' }
    & "$lab/$name.exe" "$lab/speed/mouse.csv" "$lab/speed/$name.csv" "$lab/speed/$name.bgra"
    if ($LASTEXITCODE) { throw 'Replay failed' }
    if ($name -in 'v17','v18') {
        $v = $name.Substring(1)
        & g++ @flags @inc tools/turn-demo.cpp -o "$lab/turn$v.exe" @libs
        if ($LASTEXITCODE) { throw 'Turning test build failed' }
        & "$lab/turn$v.exe" "$lab/turn$v.csv" "$lab/turn$v.bgra"
    }
}
& "$lab/v18.exe" "$lab/spectrum/mouse.csv" "$lab/spectrum/v18.csv" "$lab/spectrum/v18.bgra"
& g++ -std=c++17 -O3 -ffast-math -static -s -Isrc tools/shortcut-frames.cpp -o "$lab/draw.exe"
& "$lab/draw.exe" "$lab/keys.bgra"
python tools/feedback-stats.py
python tools/feedback-film.py --draft
python tools/feedback-film.py
```

最终视频输出在 `build/lab18/demo.mp4`。网页版的实时刷新、随机动作与浏览器计时在不同录制中可能略有变化。视频里几个版本都使用固定画面区域，不对猫的位置做二次平滑。
