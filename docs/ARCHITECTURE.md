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
- The GUI preview stores the optional startup editor preference in MapGui34, ignoring old MapTools32 settings. It extracts the supplied unchanged PoeRedux executable to a temporary directory and opens its GUI only if no game process is detected. It does not invoke patch commands or claim success on editor exit. Steam launch requires confirmation after the startup editor closes. Runtime operation has not been verified.

The packer writes a ZIP payload followed by an `APMAP001` footer and 64-bit little-endian ZIP length. The frontend validates bounds and extracts via Windows system tar. Temporary files are cleaned after editor exit, best effort. A crash may leave files. The main executable path and controller architecture remain unchanged.

The v0.35 GUI preview creates all Map Tools widgets as Win32 child controls of the F10 panel and logs control initialization failures. Selecting a failed tab now displays an explicit warning.

The v0.36 preview reads Steam registry roots and VDF library paths, checks common C:/D: locations and displays an existing bundle index. It does not alter PoeRedux JSON or automatically apply patches. First-open state is persisted in the AutoPotion INI. Game-exit monitoring no longer depends on editor status; owned editor windows receive WM_CLOSE and the runtime is cleaned after normal exit. If the editor does not exit within the grace period, it is left intact to avoid interrupting disk operations.

In v0.37, a consented close request transitions the lifecycle into an editor-maintenance session. A normal WM_CLOSE is sent only to known Steam game process windows. Process absence must persist for one second before the editor starts. During maintenance, ordinary game-exit shutdown and flask output are suspended. After editor exit and detection of a relaunched game, normal lifecycle monitoring is rearmed. F11 remains available.
