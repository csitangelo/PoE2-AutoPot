# PoE2 AutoPotion

A native Windows utility for Path of Exile 2 that monitors visible life and mana orbs and sends configurable flask inputs. It supports keyboard/mouse and Xbox-compatible controllers, with a compact transparent status overlay, a settings window, and diagnostic logs.

> **Experimental project.** Automated gameplay may violate Grinding Gear Games' [Terms of Use](https://www.pathofexile.com/legal/terms-of-use-and-privacy-policy) and lead to account sanctions. This project is not affiliated with or endorsed by Grinding Gear Games. Use at your own risk. It is not an anti-cheat bypass and does not guarantee account safety.

## Features

- Automatic HUD recognition and screen-relative orb sampling for keyboard/mouse and controller layouts.
- Configurable life and mana thresholds and independent cooldowns, saved locally.
- Native keyboard input and an optional virtual Xbox 360 controller bridge.
- Transparent, click-through overlay with automatic status reporting and clock-plate anchoring in keyboard mode.
- Automatic game launch, foreground-only potion monitoring, and shutdown after the game closes.
- F10 diagnostics with auto-scroll toggle and controller connection information.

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
| Launcher | ShellExecute, Steam URI or selected standalone executable |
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

## Default flask settings

| Resource | Threshold | Timed cooldown | Rearm | Keyboard | Xbox |
| --- | ---: | ---: | ---: | --- | --- |
| Life | 60% | 0 ms | 66% | 1 | X |
| Mana | 33% | 1500 ms | 39% | 2 | Y |

Zero cooldown does not disable recovery-based rearming: the flask must recover above the rearm level for three samples before another low episode can trigger it. F9 supports thresholds from 1 to 99 percent and cooldowns from 0 to 60000 ms.

## Requirements and setup

- Windows 10/11 x64; borderless windowed gameplay recommended.
- For controller mode only: an XInput-compatible controller and the installed [ViGEmBus driver](https://github.com/nefarius/ViGEmBus). ViGEmBus is retired and may have compatibility limitations.
- A locally built `PoE2-AutoPotion.exe` (see [build notes](docs/BUILD.md)). The native x64 ViGEmClient library must be supplied at build time. It is embedded and temporarily extracted by the helper at runtime. Visual C++ runtime requirements depend on the selected DLL.

Launch the EXE and select Steam or the standalone game on first use. Settings are saved in `%LOCALAPPDATA%\PoE2-AutoPotion.ini`. The app recognises the HUD automatically when PoE2 is foreground. The controller helper starts after the controller HUD is recognised. If both physical and virtual devices are visible, the game may need to be assigned the virtual controller. ViGEmBus alone does not hide physical devices; this source does not install or configure HidHide. If duplicate inputs occur or controller routing fails, stop the utility and restore normal controller settings.

## Hotkeys

| Key | Action |
| --- | --- |
| F6 | Recalibrate and rearm |
| F7 | Toggle keyboard-only flask output |
| F8 | Pause/resume monitoring |
| F9 | Flask settings |
| F10 | Open/hide diagnostic logs |
| F11 | Exit utility |

Normal verification is automatic; F5 is no longer required. Monitoring pauses when the game loses focus or settings are open. The diagnostic window may remain visible while the game is foreground. Auto-exit is armed once the game is observed and triggers after the process has been absent for five seconds.

## Repository layout and release status

```text
src/PoE2-AutoPotion.c    Native source snapshot, based on v0.28
prepare-client.py       Generate local embedded ViGEmClient include
docs/BUILD.md           Windows build instructions
docs/ARCHITECTURE.md    Design notes and limitations
THIRD_PARTY.md          Dependency provenance and distribution notes
```

This repository package contains the v0.28 source, with the embedded third-party byte array replaced by a generated include. It does **not** contain the original v0.29 executable, its unavailable matching source, or the external GGPX editor and decompression DLL embedded in that private build. The v0.29 build opened an external visual editor manually; automatic minimap reveal and 1.3x zoom were not completed or validated. These are not features of this public source snapshot.

The source was compiled to a Windows x64 object in the preparation environment using a placeholder include solely for syntax validation. The final Windows link and runtime behaviour of this repository build are not verified. No Windows executable is included in this package. See [third-party notes](THIRD_PARTY.md) before distribution.
