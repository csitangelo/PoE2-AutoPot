# PoE2 AutoPotion

A lightweight Windows utility for **Path of Exile 2** with automatic life and mana flasks, controller support and an optional visual editor. One downloadable EXE.

## Quick start

1. Download `PoE2-AutoPotion.exe` from [Releases](https://github.com/csitangelo/PoE2-AutoPot/releases).
2. Run it to launch PoE2 through Steam. The optional visual editor may open during first-time setup.
3. Press **F10** to change settings or view logs.

**Requirements:** Windows 10/11 (64-bit). Borderless windowed mode recommended. Controller users need an XInput-compatible controller and [ViGEmBus](https://github.com/nefarius/ViGEmBus).

## Features

- **Auto flasks:** Monitors visible life and mana orbs with adjustable thresholds and cooldowns.
- **Controller support:** Keyboard/mouse and Xbox-compatible controllers with automatic HUD detection.
- **Auto calibration:** Periodically refines orb alignment without manual input.
- **Status overlay:** Shows monitoring and controller status without blocking clicks.
- **Smart launcher:** Launches PoE2, pauses monitoring when the game loses focus and exits when the game closes normally.

## Flask settings

| Flask | Default trigger | Cooldown | Keyboard | Xbox |
| --- | ---: | ---: | --- | --- |
| Life | 60% | 0 ms | 1 | X |
| Mana | 33% | 1500 ms | 2 | Y |

Both flasks must recover above their rearm thresholds before triggering again. Settings are saved automatically when you select **Save**.

## Control panel

| Hotkey | Function |
| --- | --- |
| F10 | Open / close control panel |
| F11 | Exit AutoPotion |

- **Logs:** Live monitoring and diagnostics.
- **Settings:** Life and mana thresholds and cooldowns.
- **Map Tools:** Access the bundled PoeRedux editor.

## Map Tools (optional)

Includes the PoeRedux 1.2.3 graphical editor for optional game-file changes, such as camera zoom, minimap reveal and visual effects.

Open **F10 > Map Tools** to access the editor. AutoPotion detects Steam installation paths, including common C: and D: locations. The detected index path can be copied into the editor if needed.

If PoE2 is running, AutoPotion offers to close it gracefully and stays open while the editor is in use. After the editor closes, it offers to relaunch the game through Steam. Changes are managed in PoeRedux's own interface, not directly through F10.

## How it works

AutoPotion uses screen capture and colour analysis to estimate visible resource levels, rather than reading game memory. It sends keyboard or virtual-controller inputs when the configured thresholds are reached. It cannot directly confirm that the game consumed a flask.

**Tech stack:** C11, Win32, GDI, XInput, ViGEmClient / ViGEmBus and LLVM Clang. The optional editor uses PoeRedux (.NET).

## Project links

[Changelog](CHANGELOG.md) | [Build instructions](docs/BUILD.md) | [Architecture](docs/ARCHITECTURE.md) | [Third-party dependencies](THIRD_PARTY.md)

> **Experimental software.** Automated inputs and game-file modifications may violate [Grinding Gear Games' terms](https://www.pathofexile.com/legal/terms-of-use-and-privacy-policy) and risk account sanctions or file corruption. Windows runtime and map compatibility are not fully verified. Do not redistribute bundled binaries until their redistribution permissions are verified.
