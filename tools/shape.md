# 墨爪 1.6 的动作与体型复测

## 画面

| 时间 | 内容 | 数据 |
|---|---|---|
| 0 秒 | 侧身喵叫 | 1.5 与 1.6 的桌面动作，半速 |
| 3.30 秒 | 连续滚动两次 | 桌面动作，半速 |
| 6.70 秒 | 忙碌指针 | 桌面动作，原速 |
| 8.93 秒 | 拖动后松开，待机坐下 | 桌面动作，原速 |
| 12.03 秒 | 水平行走 | 网页与两个桌面版本，原速 |
| 15.53 秒 | 向左奔跑 | 三栏，半速 |
| 17.83 秒 | 侧身拍爪 | 三栏，三分之一速 |
| 20.23 秒 | 六种姿态 | 网页与两个桌面版本的等比例对照 |

前四段使用两版的实际 Motion、Rig、Follow 和 Artist，输入由 `tools/actions.cpp` 合成。小猫在开始时朝右。黄色圆点标记鼠标输入，刻度显示身体相对初始方向的最小绝对夹角。屏幕内前滚翻的角度与身体在地面上的转向分开计算。连续帧使用固定视野，不逐帧对齐中心。测试不会改变电脑音量或发出声音。

三栏部分取自 [Cat Cursor](https://cat-cursor-xi.vercel.app/) 的 Chrome 画面和 1.5、1.6 两次桌面代码回放。每组输入相同，每秒 60 次。浏览器使用 1360 × 840 的逻辑窗口与 1.5 倍渲染倍率，桌面黑猫大小 84，按相同倍率绘制。慢放通过重复原帧得到。网页的内部刷新节奏、空闲朝向和尾巴相位可以不同。应用程序没有打包网页代码、截图或动画资源。

## 数据口径

- `actions15.csv`、`actions16.csv` 包含视频前四段的输入、骨架方向、主动转圈量和带正负号的额外转角。角度列 turn 的单位为度，yaw 和 spin 的单位为弧度。
- `heading15.csv`、`heading16.csv` 由 `tools/heading-trace.cpp` 生成。以每秒 120 次更新，在 16 个朝向分别测试静止、睡眠、加载、叫声、滚轮、轻摇、重摇、直接触发预览、松开拖动。maxYawDeg 扣除动作本身的整圈旋转，faceErrorDeg 以有相同自然视线和倾斜量的中性头部为基准。
- `proportions.csv` 的宽高取自静帧亮度低于 75 的像素外接矩形。排除白色轮廓和浅色阴影，保留尾巴与深色睡眠符号。六列各用相同时间点，每张图仅平移和统一缩放。正面、斜侧面、侧面、背面取自主轨迹。坐下和睡觉使用第二条从右往左的轨迹，无镜像处理。
- 更完整的数值检查随 `build.ps1 -Stage -Test` 运行。除转角外，还比较静止时宠物中心在鼠标附近的位移、转圈中断前后的朝向、恢复后的主动转向和试玩场预览。还检查宠物避让文本时，分别在离开、停住和返回阶段使用左键、右键、中键和滚轮的衔接。固定随机种子用于复测，日常运行的步幅和摆尾存在小幅差异。

## 复现

在 1.6 源码包根目录运行，将 1.5.0 的源码解压到 `build/v15`。需要 Windows、MinGW-w64、Node.js 和 Playwright、Chrome、Python 3、Pillow 及 FFmpeg。浏览器测试会联网访问公开试玩页，软件日常使用不需要这些工具。预留至少 1.5 GB 工作空间。

```powershell
.\build.ps1 -Stage -Test
node tools/shape-path.js build/lab16
node tools/capture-web.js build/lab16
node tools/shape-path.js build/lab16/rest --rest
node tools/capture-web.js build/lab16/rest
$flags = @('-std=c++17','-municode','-DUNICODE','-D_UNICODE','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-DWINVER=0x0A00','-finput-charset=UTF-8','-O2','-ffast-math','-static','-s')
if (Test-Path build/nomanifest.specs) { $flags += '-specs=build/nomanifest.specs' }
$libs = @('-lgdiplus','-lgdi32','-luser32','-lshell32','-lshcore','-lole32','-luuid','-lwinmm','-ldwmapi','-ladvapi32')
foreach ($v in '15','16') {
    $inc = if ($v -eq '15') { '-Ibuild/v15/src' } else { '-Isrc' }
    $runner = "build/lab16/enginev$v.exe"
    & g++ @flags $inc tools/replay.cpp build/resources.o -o $runner @libs
    if ($LASTEXITCODE) { throw 'Replay build failed' }
    foreach ($base in 'build/lab16','build/lab16/rest') {
        & $runner "$base/mouse.csv" "$base/v$v.csv" "$base/v$v.bgra"
        if ($LASTEXITCODE) { throw 'Replay failed' }
    }
    & g++ @flags $inc tools/actions.cpp build/resources.o -o "build/lab16/actions$v.exe" @libs
    if ($LASTEXITCODE) { throw 'Action build failed' }
    & ".\build\lab16\actions$v.exe" "build/lab16/actions$v.csv" "build/lab16/actions$v.bgra"
    if ($LASTEXITCODE) { throw 'Action replay failed' }
    & g++ -std=c++17 -O3 -ffast-math -static -s $inc tools/heading-trace.cpp -o "build/lab16/heading$v.exe"
    if ($LASTEXITCODE) { throw 'Trace build failed' }
    & ".\build\lab16\heading$v.exe" | Set-Content -Encoding ascii "build/lab16/heading$v.csv"
}
python tools/shape-film.py --measure
```

输出文件位于 `build/lab16`。只检查静帧时，可将最后一条命令的参数改为 `--draft`。更换网页版本后，若画面超过当前固定视野，脚本会报告对应片段，需要重新确认裁切范围。
