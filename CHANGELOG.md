# Changelog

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
