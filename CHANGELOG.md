# Changelog

## v0.37-gui-preview (private test build)

- Offer a graceful Steam game close when opening PoeRedux during gameplay. No force termination.
- Suspend normal game-exit shutdown during an intentional editor session; wait for confirmed game-process absence before opening the editor.
- Offer Steam relaunch after the editor closes; normal auto-exit resumes when the game is detected again.
- Keep the existing first-open preference and single-file packaging.
- Native Windows runtime and game compatibility remain untested.

## v0.36-gui-preview (private test build)

- Detect Steam index via registered Steam roots, libraryfolders.vdf and common C:/D: paths, including D:\Games. Show and copy the validated path; no third-party settings writes.
- Open PoeRedux automatically only during first setup; preserve the flag across launches and respect existing settings/previous opt-out.
- Remove the editor-open condition that blocked game-exit shutdown. F11 also works with the editor open. Request normal closure of the owned editor process and clean its temporary files after exit. Avoid force-killing an editor that may be writing files.
- Native Windows runtime testing remains pending.

## v0.35-gui-preview (private test build)

- Corrected missing WS_CHILD style on all Map Tools controls, which could prevent tab initialization.
- Added Windows error-code logging for failed Map Tools control creation and a visible warning on tab selection.
- Preserved the existing bundled PoeRedux GUI and private single-file distribution; direct F10 patching remains unimplemented.
- Windows runtime verification is pending.

## v0.34-gui-preview (private test build)

- Bundled the supplied PoeRedux 1.2.3 GUI unchanged in one AutoPotion EXE.
- Replaced nonfunctional F10 patch toggles with explicit editor launch and Steam launch controls.
- Added persistent optional pre-launch editor preference (enabled initially) and explicit Steam launch confirmation after editor exit.
- Removed inactive source adapter and its CI workflow from this branch; direct F10 patching remains unimplemented.
- Cross-compiled and linked the native frontend; verified the extracted payload matches the supplied input. Windows and game testing remain pending. Redistribution rights not verified.

## v0.33-singlefile-preview (unreleased)

- Added single-file release packaging and automatic extraction of the existing PoeRedux backend into a fresh temporary directory.
- Retained original frontend executable path for controller helper and HidHide configuration.
- Added cleanup on backend completion and extraction/launch failure. Missing or failed embedded backend blocks automatic game launch if Map Tools is enabled.
- Native Windows x64 frontend compiled and linked. Mock package structure tested; compiled real backend unavailable here. No functional release or live Windows/game test.

## v0.32-preview (unreleased)

- Added experimental Steam index selection and pre-launch backend invocation in F10 Map Tools.
- Added saved minimap reveal, camera zoom and optional Delirium fog preferences.
- Added a source-level PoeRedux backend adapter, isolated backup location, index-hash journal and guard against existing Assistant edits.
- Blocks automatic game launch if the configured backend fails or is missing.
- Native source object compiled; backend build and live game compatibility are unverified. No EXE release.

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

### v0.32-preview CI build option (unreleased)
- Added manually triggered Windows GitHub Actions compilation of the existing pinned PoeRedux backend.
- Retained existing native frontend; no new executable, game patch, or runtime verification in this update.
- Documented the relationship between public PoeSmoother forks and PoeRedux.
