# InkPaw

A tiny desktop pet that follows your cursor, pats the spot you click and steps aside when you type.

[**Download InkPaw.exe · v1.20.0**](https://github.com/JavaZeroo/InkPaw/releases/download/v1.20.0/InkPaw.exe) · [v1.20.0 release notes](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.20.0) · [简体中文](README.md)

![In 1.20 the black cat with a sea blue satchel chases the paw marker, comes to a stop, taps and runs back](docs/media/mail-carrier.gif)

**Windows 10 and 11 · x64 · Simplified Chinese interface**

InkPaw runs offline as a single Windows executable.

## Run, stop and tap in 1.20

Sweep the paw marker across your desktop, pause, click, then reverse. The banner uses the desktop follower and renderer with a fixed camera so you can watch each landing. InkPaw now accelerates contour drawing on AVX2-capable processors and keeps the generic path on other devices. The speed cap and gait are unchanged.

- **Leave the pet out of supported captures.** Under **偏好设置 → 应用规则与辅助功能**, enable **截图时排除桌面宠物**. This experimental option is off by default. It requests exclusion of the pet window on Windows 10 version 2004 and later. Preview the receiver's view first. In pet-only mode, restore the system pointer to show your click location. Use presentation mode to hide the pet if needed.
- **Check pointer recovery.** If Windows has yet to confirm recovery, choose **重试恢复指针** in the tray menu, the F1 guide or the accessibility dialog. A read-only settings warning no longer replaces the result.
- **Repair a moved startup shortcut.** If **旧路径启动** appears, choose **修复…** and confirm both paths, or clear the checkbox and confirm removal. InkPaw leaves unrecognized shortcuts alone.

**Large-pet benchmark.** At 416 physical pixels with a paw marker and a 120 Hz target, median per-run P95 frame work fell from 5.43 ms to 4.96 ms over four runs per version on the same Windows 11 PC. Submission intervals stayed about the same.

[1.20 motion, performance and compatibility results](docs/validation-1.20.md) · [Release notes](docs/releases/v1.20.0.md)

## Try on the satchel in 1.19

Open **外观 → 试穿邮差装扮**. Press <kbd>←</kbd> or <kbd>→</kbd> to see the same colors and animation on another pet. Preview the stamp and delivery, then apply the outfit or press <kbd>Esc</kbd> to discard it. Your desktop pet stays selected.

<p align="center">
  <img src="docs/media/try-on.gif" width="764" alt="All eight pets wearing a sea blue satchel in the native settings preview, walking, sorting mail, stamping and delivering a letter" />
</p>

- **See the active app rule.** Check the bottom left of settings or the tray menu. Temporarily change modes and switch back with the same button.
- **Pause when the display turns off.** Windows session notifications stop the pet and the settings preview. Waking the display preserves a manual pause. If you were holding a mouse button, InkPaw waits for its release before animating another press on that button.

[1.19 validation notes](docs/validation-1.19.md) · [1.19 release notes](docs/releases/v1.19.0.md)

<details>
<summary>Earlier updates to typing, monitor changes and pointer recovery</summary>

### Typing and display changes in 1.18

Near the bottom of the screen, InkPaw leaves room above a compact text field for input method candidates. Choosing a word keeps the pet out of the way. Clicking a nearby button can still trigger a paw tap. The layout uses geometry only.

When you disconnect a monitor, the pet smoothly adjusts to the remaining display, even at the screen edge. [Validation notes](docs/validation-1.18.md) cover 576 simulated candidate layouts and 768 simulated display removals.

![A cat steps aside for two selections in a simulated Chinese candidate panel](docs/media/typing.gif)

### Pointer recovery in 1.17.1

When you pause InkPaw or exit a custom cursor mode, InkPaw checks whether Windows accepted the restore request and retries on failure. If a warning remains, choose **恢复系统指针** from the tray menu or press **F1** in Settings and select the same button.

The gait and tap positions are unchanged. [New replay checks](docs/validation-1.17.1.md) measure paw movement throughout each ground contact. Across 1,944 chases and drags, one-pixel jitter after a sudden stop caused no unintended turns.

</details>

## Eight pets, one set of controls

![Eight built-in pets try on the original and sea blue satchels](docs/media/postmates.gif)

1. Open **外观** (Appearance). Pick any built-in pet and adjust its size or eye color.
2. Select **试穿邮差装扮** on the same page to preview the mail carrier outfit. Select **应用到桌面** to wear it, or **取下装扮** to remove it. Your pet keeps the outfit when you switch characters.
3. In **日常** (Daily) mode, use <kbd>Ctrl</kbd> + <kbd>C</kbd> to stamp a letter and <kbd>Ctrl</kbd> + <kbd>V</kbd> to deliver it. Keep shortcut animations on and reduced motion off to see both actions.
4. To try a different color, save the [sea blue palette](themes/sea.inkpaw) and choose **导入配色包** during the outfit preview. Select **应用并安装配色** to save, or go back to discard the change. The animation shows each pet in turn. One palette applies to all pets.

All eight pets and four sound effects are built in. Plugins are optional and off by default. Use `--plugin` to specify a trusted local native DLL. After confirmation, the plugin runs for that session only. See the [plugin guide](docs/plugins.md) in Chinese.

## Getting started

Double-click `InkPaw.exe`. On first launch, the black cat follows the standard Windows pointer. Press <kbd>F1</kbd> in settings to try a dot or a paw print.

Closing settings leaves InkPaw in the system tray. Press <kbd>Ctrl</kbd> + <kbd>Alt</kbd> + <kbd>P</kbd> to pause or resume. Right-click the tray icon to restore the Windows pointer (**恢复系统指针**) or quit (**退出墨爪**).

**Verify your download.** The EXE has no Windows publisher signature. You can [verify its build provenance](docs/signing.md) with GitHub CLI. In PowerShell, run `Get-FileHash .\InkPaw.exe -Algorithm SHA256` and compare the result with the SHA-256 for [v1.20.0](https://github.com/JavaZeroo/InkPaw/releases/tag/v1.20.0) below.

```text
10755091541b9d3f86025651c7c092049de1edef3a21a227a69b297fdefc9cdd
```

## Foot placement in 1.17.0

Version 1.17.0 smooths out rear steps during a drag and fixes early paw contact on side taps. The playground now catches short drags that happen between frames.

- In 6,912 clicks on the last movement report, the largest paw target error was 0.0000763 physical pixels.
- Across 39 replay reports, no planted paw exceeded the 0.0025 physical pixel limit.
- At 84 px and a 120 Hz target, an isolated desktop test submitted 72,000 frames in 10 minutes. The 95th percentile of frame work time was 1.28 ms.

[Validation and remaining tests](docs/roadmap-1.17.md) · [Test conditions](docs/performance-117.md)

<details>
<summary><strong>Earlier comparison of the first step in 1.15 and 1.16</strong></summary>


Watch the hind paws during the first second of a slow drag. Both versions follow the same pointer path. In 1.16.0, each landing sets the timing for the next step. The supporting paw stays anchored as the other paw swings forward.

![The same slow drag in 1.15.0 and 1.16.0, showing the hind paws as the pet takes hold](docs/media/pickup-compare.gif)

In the clip, A and B mark the hind paws. At one-third speed, watch the landing order change from **A A B B A** to **B A B**. Neither cat slipped on this path.

| Synthetic replay check | 1.15.0 | 1.16.0 |
| --- | ---: | ---: |
| Same hind paw landing twice in a row across 3,240 starts | 1,253 | 0 |
| Steps landing too early across those starts | 1,989 | 0 |
| Clicks animated as drags in 396 cases with movement after release | 396 | 0 |

Across 34,081 drag replays in v1.16.0, no planted paw moved more than 0.0025 physical pixels from its landing point or between consecutive grounded frames. The tests reused some paths. Physical monitors with mixed scaling, real Chinese input methods and eight-hour sessions still need testing.

[Replay results and test limits](docs/validation-1.16.md) · [Recreate the demos](docs/development.md#复现首页动画) · [Roadmap](https://github.com/JavaZeroo/InkPaw/issues/1)

</details>

## Set a mode for each app

Open **偏好设置 → 应用规则与辅助功能** (Preferences → App rules and accessibility). Choose an open app or browse for its EXE. Try **精细操作** for a drawing app to keep the Windows pointer and mute pet sounds, or **收起宠物** to hide the pet in a video player. Select **添加或更新** to save.

InkPaw switches modes after the app stays in the foreground for about a quarter of a second. Apps with the same executable filename share a rule. A temporary override ends when another app takes focus and passes the same delay.

Use <kbd>Tab</kbd> and <kbd>Enter</kbd> to navigate settings. High contrast and reduced motion are available here too. Reduced motion keeps walking and paw taps. Launch at sign-in is off by default. If you enable it, turn it off before moving or deleting the executable.

## Pointer and privacy

When the cat faces away, it can cover the icon under your pointer. Clicks pass through to the app underneath. Press <kbd>F1</kbd> in settings to try a dot or paw print. If you hide the system arrow, a second process helps restore it if InkPaw exits unexpectedly or stops responding.

With the default configuration, InkPaw checks shortcut keys and text field bounds locally. The built-in features do not read clipboard contents or typed text, or save keystrokes. Text avoidance can be limited in editors that hide field bounds. Press <kbd>F1</kbd> to preview a local performance report before saving it. InkPaw uploads nothing automatically.

Preferences and app rules live in `%LOCALAPPDATA%\InkPaw\settings.ini`. InkPaw backs up older settings before changing the file format.

[Troubleshooting](docs/support.md) · [Local data and privacy](docs/privacy.md) · [Public feedback](https://github.com/JavaZeroo/InkPaw/issues)

Please leave private paths, settings files and personal details out of public reports.

## Build and test

Install x86_64 MinGW-w64 with UCRT and put `g++` and `windres` on your PATH. Run these commands in PowerShell from the repository root.

```powershell
.\build.ps1
.\release\InkPaw.exe
```

Run `.\build.ps1 -Stage -Test -Extended` to build and test a separate copy. See the [development guide](docs/development.md) and [distribution notes](docs/distribution.md) in Chinese.

## License

The [MIT license](LICENSE) covers original code and development documentation. Commercial use of branding, character artwork, outfits, sounds and promotional materials is still under review. See the [notice](NOTICE.md) and [asset inventory](docs/distribution.md) for details.
