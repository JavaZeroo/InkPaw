# InkPaw

A tiny desktop pet for Windows 10 and 11 (x64). It follows your cursor, pats the spot you click, and steps out of the way when you type.

[**Download InkPaw.exe**](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe) · [v1.13.0 notes and SHA-256](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.13.0) · [简体中文](README.md)

![A black cat chases the pointer, taps it, rolls over and sits down to paste a note](docs/media/inkpaw.gif)

InkPaw runs offline as a single portable executable. The interface is in Simplified Chinese. A fresh install starts with Luo Xiaohei. Click the cat in the notification area and open **外观** to choose a different pet or keep the regular Windows pointer with **系统指针**.

| Tap from behind | Make room for text | React to shortcuts |
| :---: | :---: | :---: |
| ![A black cat lifts its left forepaw and taps the pointer inside its silhouette](docs/media/back-tap.gif) | ![The black cat walks out of a text field](docs/media/typing.gif) | ![The tabby copies a note, pastes it twice and saves it](docs/media/shortcuts.gif) |

## Getting started

- Double-click `InkPaw.exe` to launch it, or extract the [portable ZIP with instructions](https://github.com/JavaZeroo/InkPaw/releases/download/v1.13.0/InkPaw-1.13.0-win64.zip). To update, exit the old version from the tray first. Settings stay in `%LOCALAPPDATA%\InkPaw\settings.ini`.
- Press <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> to pause or resume. Right-click the tray icon for the same command or choose **退出墨爪** to quit.
- Under **偏好设置**, adjust follow speed, turn off scroll-wheel rolls or change the pause shortcut. Use **试玩场** to try dragging a ball of yarn.
- The executable is unsigned. Run `Get-FileHash .\InkPaw.exe -Algorithm SHA256` in PowerShell and compare the result with `SHA256SUMS.txt` from the matching release.

## What's new in 1.13.0

Both cats follow the same mouse movements at half speed. Watch the one on the right keep its heading when the pointer stops. In the second clip, watch its left paw land on the gold dot as it finishes the step.

[![Version 1.12.2 on the left turns around and later misses the tap. Version 1.13.0 on the right keeps its heading and taps the dot.](docs/media/continuity.gif)](https://github.com/JavaZeroo/InkPaw/releases/download/v1.13.0/InkPaw-1.13.0-compare.mp4)

[Download the full comparison at 60 fps](https://github.com/JavaZeroo/InkPaw/releases/download/v1.13.0/InkPaw-1.13.0-compare.mp4) · [Recreate the animations](docs/development.md#复现首页动画)

The full video also shows the pet moving between displays at 100% and 150% scaling. Its size changes gradually once its body crosses the boundary. In the last scene, copy a note and paste it twice. The cat carries the same note into the first paste and makes a quicker gesture on the second.

## How it works

InkPaw draws articulated pets on transparent Win32 windows. Stride timing comes from distance traveled, with the supporting paws anchored in screen coordinates. The pointer retains its own position while a pet catches up.

When the cat faces away, the pointer sits inside its silhouette. The cat can cover icons or extend past the edge of the screen. Clicks pass through to the application underneath.

![Nine pets including cats, dogs, a hamster and a rabbit](docs/media/pets.png)

The app uses mouse movement, key states and focused control bounds. It does not read the clipboard or the text in the input field, and it does not save keystrokes. Custom editors that do not expose their bounds may limit text avoidance. When the system arrow is temporarily hidden, a second process helps restore it if the main process exits or becomes unresponsive.

## Build and test

Install x86_64 MinGW-w64 with UCRT and make sure `g++` and `windres` are on your PATH. From the repository root in PowerShell, run

```powershell
.\build.ps1
.\release\InkPaw.exe
```

Use `.\build.ps1 -Stage -Test` to build a separate copy and run the tests. The optional [showcase generator](tools/showcase.py) uses Python 3, FFmpeg and synthetic inputs to render these demos with the desktop engine.

## License

The original source code and development documentation use the [MIT license](LICENSE). Third-party character designs, including Luo Xiaohei, belong to their respective owners. See the [notice](NOTICE.md). This independent project was inspired by [Cat Cursor](https://cat-cursor-xi.vercel.app/).
