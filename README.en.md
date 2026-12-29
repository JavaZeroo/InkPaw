# InkPaw

A tiny desktop pet for Windows 10 and 11 (x64). It follows your cursor, pats the spot you click, and steps out of the way when you type.

[**Download InkPaw.exe**](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe) · [Release notes and SHA-256](https://github.com/JavaZeroo/InkPaw/releases/latest) · [简体中文](README.md)

![A black cat chases the pointer, taps it, rolls over and sits down](docs/media/inkpaw.gif)

InkPaw runs offline as a single portable executable. The interface is in Simplified Chinese. A fresh install starts with Luo Xiaohei. Click the cat in the notification area and open **外观** to choose a different pet or keep the regular Windows pointer with **系统指针**.

| Tap from behind | Make room for text | React to shortcuts |
| :---: | :---: | :---: |
| ![A raised paw wraps around the flank to touch the pointer](docs/media/back-tap.gif) | ![The black cat walks out of a text field](docs/media/typing.gif) | ![The tabby reacts to copy, paste and save](docs/media/shortcuts.gif) |

## Getting started

- Double-click `InkPaw.exe` to launch it. To update, exit the old version from the tray first. Settings stay in `%LOCALAPPDATA%\InkPaw\settings.ini`.
- Press <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> to pause or resume. Right-click the tray icon for the same command or choose **退出墨爪** to quit.
- Under **偏好设置**, adjust follow speed, turn off scroll-wheel rolls or change the pause shortcut. Use **试玩场** to try dragging a ball of yarn.
- The executable is unsigned. Run `Get-FileHash .\InkPaw.exe -Algorithm SHA256` in PowerShell and compare the result with `SHA256SUMS.txt` from the matching release.

## How it works

InkPaw draws articulated pets on transparent, click-through Win32 windows. Stride timing comes from distance traveled, with the supporting paws anchored in screen coordinates. The pointer retains its own position while a pet catches up. The [side-by-side replay](https://github.com/JavaZeroo/InkPaw/releases/download/v1.12.1/InkPaw-1.12.1-back-tap.mp4) shows the rear-view changes at half speed.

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
