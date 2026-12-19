# Wiimote input integration

`swing.c` and `input.c` are C11 with libm and no platform dependencies; `input_wpad.c` includes libogc's `<wiiuse/wpad.h>`. The game build links those three files. Never add `tests/fake/` to that build's include path.

## Game hooks

Keep `Input` and `InputWpad` alive for the whole application, preferably static rather than on the small Wii thread stack:

```c
static Input input;
static InputWpad wpad;

/* In startup, after your callback/user object exists: */
input_init(&input, on_input_event, game);
int status = input_wpad_init(&wpad, &input, on_trace_row, trace_writer);
/* Check status; on_trace_row may be NULL. */

/* Once per frame, using your monotonic clock: */
input_wpad_poll(&wpad, ticks_to_millisecs(gettime()));
```

The adapter probes WPAD channels 0–3. It registers a persistent 64-report buffer for each connected channel and drains it once through the `WPAD_ReadPending` callback, which supplies the held buttons paired with each accelerometer sample. `WPAD_ScanPads` already drains that queue and returns the coalesced frame-level button state, so calling it separately would discard per-report motion and can hide an edge from a second drain. The adapter checks I/O errors, tracks the read-and-clear dropped-event count, and re-registers on reconnect. See the [libogc 3.2.1 WPAD implementation](https://github.com/devkitPro/libogc/blob/v3.2.1/wiiuse/wpad.c).

Player 1 keeps their connected Wiimote or uses the first connected channel. Player 2 uses the first connected channel other than Player 1's. The original 2 PLAYER start silently shared Player 1's Wiimote if channel 1 was unavailable and only probed channels 0 and 1. With one Wiimote, the game now offers **Connect second Wiimote** or **Play 2 players with one Wiimote**. Press **1+2** on the second Wiimote to connect. The match starts when it is detected, and Back returns to the menu. If it connects during shared play, the game shows a notice when the Wiimote takes over on Player 2's next turn.

Call `input_next_turn(slot)` with **zero-based** slot 0 or 1 when a new human bag becomes available, including consecutive practice throws. The detector is spent after a throw. Only the current player's assigned Wiimote can grip, throw, or steer. The game controls `INPUT_PLAY`, `INPUT_MENU` and `INPUT_DISABLED` through `input_set_context`. Disabled suppresses throw controls during flight and CPU turns and keeps HOME/help available. The caller still polls all four channels in every context.

`InputSink` receives synchronous events with zero-based slot/channel. `INPUT_THROW` includes normalized power, release aim in radians, signed landing-curl spin, peak acceleration in g, peak speed in m/s, release roll delta, clipping, release cause and release timestamp. Dispatch it once to the game's launch hook. Use the B-up timestamp for the release stance when a result arrives after the lobe crest. Height and surface events carry absolute values (0 SLIDER / 1 NORMAL / 2 KOBE, `ARC_KOBE`; 0 SLICK / 1 STICKY). The height picker is the only source of the arc: `SwingResult` has no pitch, so the remote's release pitch never reaches the throw. Step carries a clamped stance target; `input_stance(..., now)` supplies its 70 ms visual ease. RESET BAG re-centers the stance and discards windup; the game performs its own bag reset without consuming a throw. No event clears the practice board: CLEAR BOARD belongs to the game's pause menu.

The event callback should queue actions for the game to apply after `input_wpad_poll` returns. Avoid changing input context/player/calibration inside callbacks. Both assigned Wiimotes can navigate and confirm shared menus and round prompts. Menus use discrete confirm/back, D-pad navigation and minus/plus events (minus/plus exist only in menus). The adapter requests `WPAD_FMT_BTNS_ACC`, disables the optical idle threshold and never reads camera data. There is no cursor or optical calibration.

D-pad LEFT/RIGHT moves stance. UP/DOWN picks SLIDER, NORMAL or KOBE. Minus/plus do nothing in gameplay. Peak forward acceleration controls power and sideways motion controls aim. Aim uses the load-weighted mean of lateral X relative to radial load from the forward stroke alone. The same sideways motion aims in the same world direction for either hand. Curl uses release roll with a correction for lateral motion. LEFT HAND mirrors curl. B-up locks both controls.

The HUD uses `input_help_text` on widescreen and `input_help_compact` at 4:3 to keep both the held bag and arrow visible. Hold **1+2** for two seconds to toggle swing diagnostics. The overlay starts hidden.

Setup and pause expose a HAND row per player. Call `input_focus_hand(input, slot)` when that row has focus (menu context or paused). With two assigned Wiimotes, the player whose row is selected uses their assigned Wiimote to edit it. LEFT selects LEFT and RIGHT selects RIGHT. With one Wiimote, either profile can be set up with it. Call `input_blur_hand` when focus leaves the row. `INPUT_PROFILE_CHANGED` carries the selected slot and hand value. Queue saving of that slot's `profile` fields alongside SET POWER calibration. The adjustment cancels calibration and resets the detector. Load via `input_set_profile`. The input layer leaves file writes to the game.

While B is held, A/D-pad/2 are ignored (minus/plus always are, in play). Help toggles without cancelling. HOME sets pause and discards the gesture. A dropped Wiimote cancels any swing, keeps the bag and pauses the match with a numbered CONNECT WIIMOTE prompt. The number refers to the player slot. The first connected channel other than the other player's channel can fill the missing slot. In 2 PLAYER, **Play 2 players with one Wiimote** can use the remaining Wiimote for both players. An interrupted throw waits for a fresh B-up report before another B press can grip.

## Swing phases and power

The adapter passes through raw libogc `gforce`. The remote reads +1 g upward at rest. **+X** points to the remote's left, **+Y** toward its expansion port, and **+Z** out of the button face. Upright tip-up reads **(0, −1, 0)**. Flat at the TV with buttons up reads **(0, 0, +1)**. Static tip elevation is `atan2(−Y, hypot(X, Z))`. The pitch display trusts it after 30 ms within 0.10 g of 1 g.

B-down grips immediately, including while moving. The opening turn waits for B-up if B was held or its state was unknown on entering play. A press held during bag flight or a turn change can grip when a later turn opens.

| Phase | Transition |
| --- | --- |
| READY → GRIP | B-down grips the bag and records the address vector. |
| GRIP → BACKSWING | Load changes by more than 0.25 g for 20 ms or swing-plane load opens a lobe at 1.20 g. |
| BACKSWING → TURN | The back-pass lobe lasts at least 90 ms, reaches 1.30 g, then drops by at least 0.15 g or 15% of its excess, whichever is larger. The detector learns a radial axis from the top of this lobe. |
| TURN → FORWARD | Swing-plane load rises at least 0.15 g from its minimum for two reports without a backward pull. The radial load at that minimum must be below 2.20 g to rule out a clipped backswing peak. Only this stroke can set throw power. |
| FORWARD → PAST BOTTOM | The forward **radial** lobe crests. Its weighted center estimates when the remote passed the bottom. |
| FORWARD → RESOLVE | B-up before the crest waits up to 160 ms for confirmation. The bottom estimate has 10 ms of release tolerance, reduced to zero when the grip rotates more than 120° and directions across the back-lobe top span more than 15°. |
| PAST BOTTOM / RESOLVE → DONE | Eligible B-up emits one throw with the original B-up timestamp. The release window closes after 600 ms or a follow-through turnaround, detected from a radial dip below 1.20 g and a reversal. |

The learned plane axis is `n = (ny, nz)`. At the bottom it is near +Z for a tip-forward grip and near +Y for an in-line grip. Its perpendicular gives signed tangential load. The address vector determines the forward sign when it has a usable tangential projection. The turnaround drive supplies the sign when that projection is ambiguous. For a free swing, gravity and pendulum acceleration cancel along the tangent. Positive tangential load shows forward drive. The release gate uses the radial crest to distinguish forward drive before the bottom from a valid release.

Power uses the maximum total acceleration, `sqrt(X*X + Y*Y + Z*Z)`, on the forward stroke in the 100 ms ending at B-up. The measured peak must reach **1.20 g**. A qualifying peak through **1.25 g** gets minimum power. Each type interpolates linearly between its factory anchors. The curve has a quarter-slope knee above the top anchor and clamps to the shared **0.98** cap at that anchor.

| Type | Floor g / power | Soft g / power | Medium g / power | 100% g / power |
| --- | ---: | ---: | ---: | ---: |
| Slider | 1.25 / 0.381 | 2.00 / 0.461 | 2.70 / 0.605 | 5.885 / 0.980 |
| Normal | 1.25 / 0.459 | 1.70 / 0.539 | 2.40 / 0.699 | 5.350 / 0.980 |
| Kobe | 1.25 / 0.459 | 1.50 / 0.539 | 2.20 / 0.732 | 4.459 / 0.980 |

A sample near the rail can trigger a fit to the unclipped lobe shoulders. The fitted contribution tops out at 1.2 times the hard anchor for the selected type. Power uses the larger of that contribution and the measured peak. The default rail estimate is 3.55 g. `input_wpad_set_rails` accepts measured raw rails per remote. Its raw defaults span 0–1023 counts with a two-count margin. The 40 ms radial-excess speed remains a diagnostic.

The upper-right **LAST SHOT** card shows the controller power of the most recent throw. It stays up through scoring and the next aim phase until another bag launches. The combined arrow, bar fill, and live overlay share the controller fraction `clamp(power / 0.98, 0, 1)`. The numeric labels round 100 times that fraction. Human launch power maps this meter to physical speed by arc. In calm, centered tests, soft anchors at 47–55% land on the front of the Board, medium anchors at 62–75% reach the hole, 85–90% lands on the back deck, and 100% lands 1.01–1.29 m past the back edge.

Every rejected release returns to READY and keeps the bag. In play, `INPUT_SWING_REJECTED` carries the reason in `toss.reject` and triggers one correction on the normal HUD. `game_update` calls `input_expire` so a pending release can time out even without another report.

The diagnostics show **NO SWING**, **LET GO ON BACKSWING**, **LET GO BEFORE BOTTOM**, **FORWARD TOO WEAK**, **LET GO TOO LATE** or **REPORT GAP**. Reports spaced more than 25 ms apart and up to 100 ms apart can be bridged with interpolated acceleration. Longer gaps break continuity. A gap over 250 ms discards an active stroke. Invalid accelerometer reports can still carry button edges. Duplicate or backward timestamps are advanced and history overflow drops the oldest report.

## SET POWER and saves

Profiles belong to player slots and store an effort multiplier (0.35–2.0), spin strength (0–1), and handedness. Load validated saved fields with `input_set_profile` and serialize them field by field in the game's save layer. Save version 5 keeps the previous field layout and stores the effort multiplier in the former speed-reference field. Older factory settings migrate to 1.0. Older custom references migrate as the reference divided by 2.45 m/s, bounded to the new range.

Enter a play context and call `input_begin_calibration` for the active slot. SET POWER displays `TOSS COMFORTABLY X3`. It takes the median peak from three classifier-valid, unclipped throws as the Normal medium anchor, subject to the profile bounds. The resulting multiplier scales each type's soft, medium and hard offsets from the shared 1.25 g floor. The set retries if any peak differs from the median by more than 30% of the median's offset above that floor. A clipped toss or report loss also emits `INPUT_CAL_RETRY` (`TRY AGAIN`) and discards the set. A cancelled release keeps calibration progress. `INPUT_CAL_MORE` reports progress. `INPUT_CAL_DONE` updates the active slot profile (`POWER SET!`). Calibration tosses leave the bag available. Save on DONE. Slot changes cancel setup. `input_cancel_calibration` exits explicitly.

## Trace hooks and timing limits

`InputWpadTraceSink` receives each drained report (0.1.3 never rejects a batch): drain time, event index, **estimated** time, raw `WPADData` (axes, extension, err/data flags), normalized sample (including clipping), active player slot and detector state. Borrowed pointers expire when the callback returns. The slot is the current thrower's slot; inactive-channel rows are acquisition diagnostics, not gestures belonging to that slot. Copy rows into your lab recorder; avoid file I/O while draining.

`WPADData` carries no timestamps. The adapter spaces each batch across the elapsed interval ending at drain time, at most 25 ms apart (after a stall the batch ends at drain time and the detector sees the hole). The first batch uses nominal 10 ms spacing. The adapter counts dropped reports and empty polls. It feeds reports in order and retains the next available B edge. The detector handles gaps using the estimated timestamps. Check the estimated times and counters when comparing a hardware trace to a host replay.

The live **1+2** overlay shows current and last-throw peak acceleration in g and swing speed in m/s. It shows the selected type's calibrated medium anchor in g. Live preview and last-throw controller power are percentages of the 0.98 cap. The overlay also shows accelerometer X/Y/Z, pitch with STATIC/MOVING, phase and B, reject reason, signed tangent and radial load, lateral load, fitted peak in g, arm estimate, bottom timing, reject counts, report rate and learned axis/sign source.

With the overlay up and B released, **A** opens the calibration page. Close the overlay with **1+2** to restore **A** for SURFACE. Use **left/right** to select a pose, **A** to capture a 300 ms average and **2** to return to live diagnostics. The capture starts after the A-press report and requires readings within 0.10 g of 1 g. Capture tip up, flat at the TV, roll right 90° with the right side down, tip down, and tip-up leaned 30° toward the TV. The page shows the vector, magnitude, signed dominant axis and whether the reading matches within 0.15 g. In the 30° pose, negative Z means the face points toward the TV and positive Z means it points toward the player. A flat turn to the right leaves gravity on +Z. A right roll moves it onto +X.

The Wii frontend records active-remote CSV reports during play and SET POWER, including with the debug overlay closed. The overlay also records reports while using menus. Each app run starts its trace with a session header. The frontend buffers reports in RAM and flushes only in READY or DONE. The active file at `sd:/apps/backyardcornhole/data/swing-trace.csv` rotates at 1 MiB and keeps one previous file, `swing-trace.1.csv`. Without writable SD it sends `BYC-SWING` rows to OSReport. The rows include report and drain times, raw counts and signed g, report validity, clipping, phase, radial and tangential load, excess, B and reject reason. A full RAM buffer skips new reports and logs their count.

## Host verification

Run from the repo root:

```sh
make -C wii host-test
# Or, without make/devkitPPC:
sh wii/tests/run-input-tests.sh
```

The host suites exercise physical shoulder-pivot traces with noisy, quantized samples, native 100 Hz input and 60 Hz batched polling. They cover static seeds, both grips and rolls, release timing and rejects, power isolation, clipping, held-B transitions and report gaps. Input, game and WPAD tests cover all four channels, shared play, a second Wiimote joining, disconnect recovery, stale reports and player-specific curl. The game tests also check picker preview, launch power, first-touch distances and save migration. Physical Wiimote and DolphinBar testing remains pending.

API references checked against upstream [wpad.h](https://github.com/devkitPro/libogc/blob/master/gc/wiiuse/wpad.h), [wpad.c](https://github.com/devkitPro/libogc/blob/master/wiiuse/wpad.c) and [wiiuse.h](https://github.com/devkitPro/libogc/blob/master/gc/wiiuse/wiiuse.h). The toolchain branch must compile against its actual pinned libogc release.
