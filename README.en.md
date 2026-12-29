# InkPaw

A tiny desktop pet that follows your cursor, pats the spot you click and steps aside when you type.

[**Download InkPaw.exe**](https://github.com/JavaZeroo/InkPaw/releases/latest/download/InkPaw.exe) · [v1.16.0 release notes](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.16.0) · [简体中文](README.md)

![The mail carrier cat walks, drags the pointer, taps a click, then stamps and delivers a letter on copy and paste](docs/media/mail-carrier.gif)

**Windows 10 and 11 · x64 · Simplified Chinese interface**

This free public preview runs offline. One portable executable includes nine pets, four sound effects and the new mail carrier outfit.

## Try the mail carrier

1. Double-click `InkPaw.exe`. On first launch, the black cat follows your regular Windows pointer.
2. Under **外观** (Appearance), choose the black cat or orange tabby. Select **试穿邮差猫** to preview the outfit and **应用到桌面** to wear it. Return here to take it off with **取下装扮**.
3. In **日常** (Daily) mode, copy something with <kbd>Ctrl</kbd> + <kbd>C</kbd> and paste it with <kbd>Ctrl</kbd> + <kbd>V</kbd>. Watch the cat stamp a letter and deliver it. Keep shortcut animations on and reduced motion off for the full effect.

Closing settings leaves InkPaw in the system tray. Press <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> to pause or resume. Right-click the tray icon to restore the Windows pointer (**恢复系统指针**) or quit (**退出墨爪**).

**Verify your download.** The v1.16.0 executable is unsigned. In PowerShell, run `Get-FileHash .\InkPaw.exe -Algorithm SHA256` and compare the result with the SHA-256 for [v1.16.0](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.16.0) below.

```text
0cb2309d0160b4dfcf6d84d5299688202e0e2159ad9e4ee56fa864807db2ee1a
```

## A steadier first step

Watch the hind paws during the first second of a slow drag. Both versions follow the same pointer path. In 1.16.0, each landing sets the timing for the next step. The supporting paw stays anchored as the other paw swings forward.

![The same slow drag in 1.15.0 and 1.16.0, showing the hind paws as the pet takes hold](docs/media/pickup-compare.gif)

In the clip, A and B mark the hind paws. At one-third speed, watch the landing order change from **A A B B A** to **B A B**. Neither cat slipped on this path.

| Synthetic replay check | 1.15.0 | 1.16.0 |
| --- | ---: | ---: |
| Same hind paw landing twice in a row across 3,240 starts | 1,253 | 0 |
| Steps landing too early across those starts | 1,989 | 0 |
| Clicks animated as drags in 396 cases with movement after release | 396 | 0 |

Across 34,081 drag replays, no planted paw moved more than 0.0025 physical pixels from its landing point or between consecutive grounded frames. The tests reused some paths. Physical monitors with mixed scaling, real Chinese input methods and eight-hour sessions still need testing.

[Replay results and test limits](docs/validation-1.16.md) · [Recreate the demos](docs/development.md#复现首页动画) · [Roadmap](https://github.com/JavaZeroo/InkPaw/issues/1)

## Set a mode for each app

Open **偏好设置 → 应用规则与辅助功能** (Preferences → App rules and accessibility). Choose an open app or browse for its EXE. Try **精细操作** for a drawing app to keep the Windows pointer and mute pet sounds, or **收起宠物** to hide the pet in a video player. Select **添加或更新** to save.

InkPaw switches modes after the app stays in the foreground for about a quarter of a second. Apps with the same executable filename share a rule.

Use <kbd>Tab</kbd> and <kbd>Enter</kbd> to navigate settings. High contrast and reduced motion are available here too. Reduced motion keeps walking and paw taps. Launch at sign-in is off by default. If you enable it, turn it off before moving or deleting the executable.

![Nine pets including cats, dogs, a hamster and a rabbit](docs/media/pets.png)

## Pointer and privacy

When the cat faces away, it can cover the icon under your pointer. Clicks pass through to the app underneath. Press <kbd>F1</kbd> in settings to try a dot or paw print. If you hide the system arrow, a second process helps restore it if InkPaw exits unexpectedly or stops responding.

InkPaw checks shortcut keys and text field bounds locally. It never reads clipboard contents or typed text, and it does not save keystrokes. Text avoidance can be limited in editors that hide field bounds. Press <kbd>F1</kbd> to preview a local performance report before saving it. InkPaw uploads nothing automatically.

Preferences and app rules live in `%LOCALAPPDATA%\InkPaw\settings.ini`. InkPaw saves a `.pre-1.16` backup before migrating older settings.

## Build and test

Install x86_64 MinGW-w64 with UCRT and put `g++` and `windres` on your PATH. Run these commands in PowerShell from the repository root.

```powershell
.\build.ps1
.\release\InkPaw.exe
```

Run `.\build.ps1 -Stage -Test -Extended` to build and test a separate copy. See the [development guide](docs/development.md) and [distribution notes](docs/distribution.md) in Chinese.

## License

The [MIT license](LICENSE) covers original code and development documentation. Third-party character designs, including Luo Xiaohei, and trademarks remain with their owners. Commercial clearance for character artwork and sound effects is still under review. Check the [notice](NOTICE.md) before redistribution or commercial use.

InkPaw is an independent project inspired by [Cat Cursor](https://cat-cursor-xi.vercel.app/).
