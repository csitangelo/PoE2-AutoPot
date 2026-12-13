# Changelog

## v0.31
- F10 is now the only control-panel shortcut; toggles the window on any tab and reopens the last selected tab.
- Removed F7 keyboard fallback, F8 manual pause and F9 direct settings shortcut.
- Retained automatic input mode selection, foreground gating and bounded calibration. Controller mode fails closed if the bridge is not ready.
- Added Map Tools tab to launch a separately installed editor using a saved local path. No third-party editor bundled; automatic reveal and 1.3x zoom remain unimplemented.
- Windows x64 cross-compilation and linking succeeded. Nine existing calibration assertions passed; live Windows/game UI and editor launch not tested.

## v0.30
- Removed the F6 manual recalibration hotkey.
- Added bounded automatic alignment checks after five Windows-accepted flask submissions, no more than once per minute, with three-frame validation and high-resource gating.
- Unified Logs and Flask Settings in one topmost control panel. F9 opens Settings; F10 opens Logs or hides the panel.
- Kept life at 60% / 0 ms and mana at 33% / 1500 ms by default; existing saved settings are retained.
- Kept keyboard and controller input paths and recovery-based rearming.
- Based on v0.28 public source; the private v0.29 external visual editor is not included.
- Windows x64 compilation/link passed; nine calibration predicate assertions passed. Live Windows/game testing pending.

## v0.28
- Configurable life and mana thresholds and cooldowns; persisted INI settings.
- Default life 60% with no timed cooldown; mana 33% with 1500 ms cooldown.
- Automatic HUD detection, controller verification, and game lifecycle management.

## v0.29 (private, not in public source)
- Experimental external visual-editor integration; automatic minimap/zoom changes not completed. Excluded from v0.30.
