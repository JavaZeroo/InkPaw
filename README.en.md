# InkPaw

A tiny desktop pet for Windows 10 and 11 (x64). It follows your cursor, pats the spot you click, and steps out of the way when you type.

[**Download InkPaw.exe**](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe) · [v1.15.0 notes and SHA-256](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.15.0) · [简体中文](README.md)

![An orange tabby drags the pointer, doubles back for two quick taps, then sits down](docs/media/inkpaw.gif)

InkPaw runs offline as a single portable executable. The interface is in Simplified Chinese. A fresh install starts with the black cat and your regular Windows pointer.

| Drag slowly | Make room for text | React to shortcuts |
| :---: | :---: | :---: |
| ![A brown puppy holds the pointer with its front paws and walks with its hind legs](docs/media/dragging.gif) | ![The black cat walks out of a text field](docs/media/typing.gif) | ![The tabby copies a note, pastes it twice and saves it](docs/media/shortcuts.gif) |

## Getting started

1. Pick [InkPaw.exe](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe) for all nine pets and four sound effects, or [InkPaw-Original.exe](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw-Original.exe) for eight pets without Luo Xiaohei or pet sounds. The [portable ZIP](https://github.com/JavaZeroo/InkPaw/releases/download/v1.15.0/InkPaw-1.15.0-win64.zip) includes the nine-pet version and instructions in Chinese.
2. Double-click the EXE. If an older version is running, confirm the switch to close it cleanly. Choose a pet under **外观**. Press <kbd>F1</kbd> in settings to try a dot or paw print before applying it to your desktop.
3. Closing settings leaves the pet running. Press <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> to pause or resume. Right-click the tray icon to restore the Windows pointer (**恢复系统指针**) or quit (**退出墨爪**).

Both executables are unsigned. Run `Get-FileHash .\InkPaw.exe -Algorithm SHA256` in PowerShell, substituting your filename, and compare it with [SHA256SUMS.txt](https://github.com/JavaZeroo/InkPaw/releases/download/v1.15.0/SHA256SUMS.txt).

## What's new in 1.15.0

Watch the two hind paws as the cat pulls the cursor down the screen. The rings mark the supporting paws. Each dot below the cat records a landing. In the 1.14 preview on the left, two adjacent dots of the same color mean the same paw landed twice. On the right, the colors alternate.

[![Identical drag at full speed and quarter speed. The 1.14 preview has three repeat landings and 1.15 has none.](docs/media/pull-compare.gif)](https://github.com/JavaZeroo/InkPaw/releases/download/v1.15.0/InkPaw-1.15.0-compare.mp4)

[Full comparison at 60 fps](https://github.com/JavaZeroo/InkPaw/releases/download/v1.15.0/InkPaw-1.15.0-compare.mp4) · [Replay results](docs/validation-1.15.md) · [Recreate the demos](docs/development.md#复现首页动画)

The second half shows what happens when you click immediately after crossing between displays. The pet uses the scale of the display where you pressed the button throughout that gesture. Its body changes size gradually. In 168 simulated crossings, the animation classified clicks and drags correctly in both directions.

Upgrading from 1.13 also brings double-tap reactions, a softer fade as the pet leaves a text field, individual shortcut toggles, and three work modes. Try **精细操作** for precision work or **演示** to hide the pet while presenting.

## Settings and privacy

The personal edition keeps preferences in `%LOCALAPPDATA%\InkPaw\settings.ini` and saves a `.pre-1.15` backup before migrating older settings. The original edition imports compatible preferences once, then uses `settings-original.ini` in the same directory.

InkPaw checks enabled shortcut keys, text field bounds and output volume changes locally. It does not read the clipboard or the text you type. In settings, press F1 to preview an optional local report with the version, display scale, refresh rate and recent frame timings. Nothing is uploaded automatically.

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

Use `.\build.ps1 -Stage -Test` to build a separate copy and run the tests. Add `-Original` for the eight-pet edition. See the [build and distribution notes](docs/distribution.md) for reproducible builds. The optional [showcase generator](tools/showcase.py) uses Python 3, FFmpeg and synthetic inputs to render these demos with the desktop engine.

## License

The original source code and development documentation use the [MIT license](LICENSE). Third-party character designs, including Luo Xiaohei, belong to their respective owners. See the [notice](NOTICE.md). This independent project was inspired by [Cat Cursor](https://cat-cursor-xi.vercel.app/).
