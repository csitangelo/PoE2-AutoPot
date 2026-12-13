# Architecture notes

## Main process

- Detects the foreground game by window title and validates its client geometry.
- Captures the lower HUD area using desktop GDI capture and a 32-bit DIB; no game process memory access is needed for this detection path.
- Scores HUD layout edges across candidate scale values; checks orb rims and samples 13 points across horizontal rows to estimate liquid fill.
- Uses independent per-flask state machines with three low samples, a configurable cooldown, and a six-percentage-point rearm margin (capped at 100%).
- Counts successful Windows-side flask submissions (not game-confirmed uses); after five, waits at least 60 seconds between checks and for both orbs to be confidently visible, high and above their rearm thresholds. Searches offsets within four reference pixels, requires a rim score increase of at least seven points and high-resource estimates within four percentage points of the current reading for three consecutive frames. Only alignment changes; flask arming, cooldowns and verification persist.
- Renders a transparent non-activating overlay and attempts clock-plate detection with a scaled fallback. Maintains persistent settings and an in-memory bounded diagnostic log in one Win32 panel with three tab-style selectors (Logs, Settings, Map Tools). F10 toggles the panel on any tab; F11 exits. The game foreground state controls monitoring independently of panel visibility. Manual keyboard fallback and pause are removed; controller mode requires a ready bridge.

## Controller helper

The same executable can launch as a separate helper with shared-memory state. The bridge uses XInput to sample physical reports and ViGEmClient to update a virtual Xbox 360 target. Virtual button readback and diagnostic counters report delivery to Windows, not game acceptance. The physical and virtual controllers can both remain visible; no HidHide configuration is performed. Multiple physical candidates may require source selection by holding A.

## Limits

- Screen estimates can be wrong with unusual HUD scaling, effects, overlays, or occlusion. Confidence scores are heuristics, not calibrated probabilities.
- Observed resource recovery is not proof of flask consumption; regeneration, game state, charges, or damage may affect the result.
- The game may reject synthetic inputs, select the wrong controller, or detect duplicates. Windows readback does not resolve that ambiguity.
- The code matches game executable prefixes for lifecycle checks; another PoE process may delay automatic exit.
- This source does not implement minimap reveal, zoom changes, Delirium fog removal, or automated game-file modification. Map Tools only launches a user-selected external executable using ShellExecuteW, with the executable folder as the working directory. Its path is saved in the MapTools INI section. No editor or decompression library is bundled.
- Runtime operation of the packaged source snapshot has not been verified on Windows. Automated gameplay carries an account sanction risk.
