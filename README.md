# PoE2 AutoPotion

**Experimental development snapshot: v0.36-gui-preview (private test build)**

A native Windows utility for Path of Exile 2 that monitors visible life and mana orbs and sends configurable flask inputs. It supports keyboard/mouse and Xbox-compatible controllers, with a compact transparent status overlay, a unified control panel with settings and diagnostic logs.

> **Experimental project.** Automated gameplay may violate Grinding Gear Games' [Terms of Use](https://www.pathofexile.com/legal/terms-of-use-and-privacy-policy) and lead to account sanctions. This project is not affiliated with or endorsed by Grinding Gear Games. Use at your own risk. It is not an anti-cheat bypass and does not guarantee account safety.

## Features

- Automatic HUD recognition and screen-relative orb sampling for keyboard/mouse and controller layouts.
- Configurable life and mana thresholds and independent cooldowns, saved locally.
- Native keyboard input and an optional virtual Xbox 360 controller bridge.
- Transparent, click-through overlay with automatic status reporting and clock-plate anchoring in keyboard mode.
- Automatic game launch, foreground-only potion monitoring, and shutdown after the game closes.
- F10 toggles one control panel with Logs, Settings and Map Tools tabs; the last selected tab is retained during the session.
- Automatic keyboard/controller selection; no manual fallback or pause hotkeys.
- Bundled PoeRedux 1.2.3 graphical editor accessible from F10 Map Tools; manual patch application in its own window.
- Automatic alignment refinement after five successful Windows-side flask submissions, at most once every 60 seconds.

## Technology stack

| Component | Technology |
| --- | --- |
| Language / target | C11, Windows x64 (PE32+) |
| Screen capture | Win32 GDI, BitBlt, 32-bit DIB |
| HUD detection | Scaled geometry, rim confidence, colour/neutral contrast and liquid-level sampling |
| Keyboard | Win32 SendInput (top-row scan codes) |
| Controller | XInput 1.4, ViGEmClient, ViGEmBus |
| Controller bridge | Separate helper process, shared memory, atomic state, physical report forwarding |
| UI | Win32 windows, GDI drawing, layered colour-key transparency |
| Configuration | INI file in LOCALAPPDATA |
| Launcher | ShellExecute, Steam URI |
| Build | LLVM Clang, Windows SDK and x64 C++ build tools |

## How it works

```mermaid
flowchart TD
    G[PoE2 visible HUD] --> C[GDI screen capture]
    C --> H[HUD recognition and orb geometry]
    H --> P[Estimate life and mana percentages]
    P --> T[Threshold, cooldown and rearm checks]
    T --> K[Keyboard input 1 or 2]
    T --> B[Controller helper]
    X[Physical XInput controller] --> B
    B --> V[ViGEm virtual Xbox controller]
    P --> O[Transparent overlay and logs]
    B --> O
    K --> G
    V --> G
```

The detector samples the visible liquid within the orb instead of reading game memory. The main process identifies the HUD, validates orb rims and estimates the vertical liquid boundary. It checks three consecutive low samples before requesting a flask. A separate helper forwards physical controller reports and merges the requested X/Y pulse with existing buttons, sticks and triggers. The helper can verify Windows-side button delivery; it cannot directly prove the game consumed a flask.

In controller mode, the status indicator uses observed resource recovery without a matching physical flask press as evidence of a likely response. Passive regeneration can still cause false positives. The project does not read flask charges or internal game statistics.

## Automatic calibration

Initial HUD recognition and reacquisition remain automatic. After five successful Windows-side flask input submissions (not confirmed game consumption), and no sooner than 60 seconds after the previous check or startup, the detector waits for both orbs to be confidently visible and at least 80% full and above their rearm levels. It defers while a controller response is being observed. It searches small offsets (up to four reference-resolution pixels along either axis) around the nominal orb positions, compares rim confidence and liquid estimates, and adopts a candidate only after three consecutive consistent frames. Otherwise the current alignment is retained. Calibration does not rearm flasks, reset cooldowns, or clear controller verification. No manual recalibration hotkey is needed. This is bounded geometric refinement, not machine learning or a guarantee of improved accuracy.

## Default flask settings

| Resource | Threshold | Timed cooldown | Rearm | Keyboard | Xbox |
| --- | ---: | ---: | ---: | --- | --- |
| Life | 60% | 0 ms | 66% | 1 | X |
| Mana | 33% | 1500 ms | 39% | 2 | Y |

Zero cooldown does not disable recovery-based rearming: the flask must recover above the rearm level for three samples before another low episode can trigger it. The Settings tab (F10) supports thresholds from 1 to 99 percent and cooldowns from 0 to 60000 ms.

## Requirements and setup

- Windows 10/11 x64; borderless windowed gameplay recommended.
- For controller mode only: an XInput-compatible controller and the installed [ViGEmBus driver](https://github.com/nefarius/ViGEmBus). ViGEmBus is retired and may have compatibility limitations.
- A locally built `PoE2-AutoPotion.exe` (see [build notes](docs/BUILD.md)). The native x64 ViGEmClient library must be supplied at build time. It is embedded and temporarily extracted by the helper at runtime. Visual C++ runtime requirements depend on the selected DLL.

Launch the EXE. On first launch, the private GUI preview opens PoeRedux before starting the Steam game. Disable the pre-launch editor option in F10 if desired. Settings are saved in `%LOCALAPPDATA%\PoE2-AutoPotion.ini`. The app recognises the HUD automatically when PoE2 is foreground. The controller helper starts after the controller HUD is recognised. If both physical and virtual devices are visible, the game may need to be assigned the virtual controller. ViGEmBus alone does not hide physical devices; this source does not install or configure HidHide. If duplicate inputs occur or controller routing fails, stop the utility and restore normal controller settings.

## Hotkeys

| Key | Action |
| --- | --- |
| F10 | Open/close the control panel from any tab |
| F11 | Exit utility |

Verification, calibration and keyboard/controller selection are automatic. F5 through F9 have no assigned functions. If controller routing is unavailable, controller flask input is withheld instead of falling back to keyboard. Monitoring pauses when the game loses focus, not just because the control panel is visible. Save settings to apply immediately; Cancel discards edits. The same panel can remain visible while PoE2 is foreground. Exit the utility before using menus or chat if the HUD remains visible. Auto-exit is armed once the game is observed and triggers after the process has been absent for five seconds.

## Map Tools (optional)

Version 0.35 fixes missing child-window styles that prevented Map Tools controls from initializing. A failed initialization now reports a Win32 error in Logs and shows a warning when the tab is selected.

The private v0.36 GUI preview embeds the user-supplied `PoeRedux-v1.2.3-win-x64.exe` unchanged. On first setup only, if the game is closed and there is no existing PoeRedux settings file, it offers the bundled editor. The first-open flag persists; subsequent starts launch Steam without opening the editor. Existing settings and a previous opt-out skip first setup. Its own GUI provides patch settings and Apply/Restore. Close the editor before confirming Steam launch. F10 > Map Tools detects the Steam bundle index from the Steam registry, libraryfolders.vdf and common C:/D: folders (including D:\Games). Copy the detected path into PoeRedux Browse if required; the third-party settings are not rewritten. Open the editor manually when the game is closed. Closing PoE2 or pressing F11 exits AutoPotion and requests closure of its own editor instance; an unresponsive editor is not forcibly terminated to avoid interrupting a game-file write. This is a single-file launcher, not direct F10 patch integration. No automated patch commands or game asset writes are implemented in the native frontend. Do not layer patches over existing Assistant modifications. Use Steam verification to restore the original installation if needed. Runtime behavior and compatibility have not been tested. Do not publish the private EXE until all embedded dependency redistribution rights are verified.

## Repository layout and release status

- `src/PoE2-AutoPotion.c`, `src/singlefile.h`: native GUI preview and payload extraction.
- `pack-gui.py`: package the exact supplied PoeRedux binary; binary not included in the source ZIP.
- `prepare-client.py`: prepare local ViGEmClient include.
- `CHANGELOG.md`, `docs/BUILD.md`, `docs/ARCHITECTURE.md`, `THIRD_PARTY.md`: documentation.

The native frontend cross-compiled and linked; the embedded payload matches the supplied binary byte-for-byte. Windows runtime and game tests remain pending. This branch removes the previous unbuilt adapter and CI workflow; earlier snapshots retain that development path.
