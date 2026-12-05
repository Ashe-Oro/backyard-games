# Backyard Cornhole Wii and Kinhank 0.1.13

The release starts at `a6a80c0`, the merged Wii and Kinhank 0.1.12 build.

## Peak acceleration and power

The December 3 Wii SD image contains the previously analyzed 0.1.8 and 0.1.9 sessions. There is one real throw with a 4.808 g peak. The analysis reconstructed 100% for Normal and had no fresh set of soft, comfortable, and hard throws to fit. The new values are starting estimates based on the Bowling analysis, the prior anchors, and centered host landings.

Each cell shows peak g / controller power. Values run from 0.1.12 to 0.1.13.

| Type | Floor | Soft | Medium | Top |
| --- | --- | --- | --- | --- |
| Slider | 1.25 / .381 → 1.25 / .381 | 2.00 / .461 → 2.00 / .461 | 2.70 / .605 → 2.70 / .605 | 3.60 / .683 → 5.885 / .980 |
| Normal | 1.25 / .476 → 1.25 / .459 | 1.70 / .556 → 1.70 / .539 | 2.40 / .699 → 2.40 / .699 | 3.30 / .758 → 5.350 / .980 |
| Kobe | 1.25 / .546 → 1.25 / .459 | 1.50 / .626 → 1.50 / .539 | 2.20 / .732 → 2.20 / .732 | 3.10 / .760 → 4.459 / .980 |

The effort above the 1.25 g floor uses the requested 1.30 : 1.15 : 0.90 ratio. I chose a 5.35 g Normal top so the historical 4.808 g peak maps to 95% for Normal, 87% for Slider, and 100% for Kobe. The soft anchors are 47%, 55%, and 55%, and the medium anchors are 62%, 71%, and 75%. The cap of .98 preserves all three medium controller powers. Releases below 1.20 g keep the bag. Each minimum stays .08 below its soft power, and the quarter-slope knee saturates at the top anchor. The clipped contribution is still limited to 1.2 times the factory top, giving 7.062 g, 6.420 g, and 5.350 g. SET POWER retains the factory 2.40 g Normal medium anchor and the existing save version and migration.

## Dec 5 swing-trace check (0.1.12 session)

The `bowling-grip-0.1.12` traces arrived after the anchors were chosen. They cover 90.97 s and 11,899 rows with no rejects. Every row is from Remote 1, consistent with the silent fallback to one shared Wiimote fixed in 0.1.13.

Two completed throws give a sanity check on the top end. The first ends within 2 s and only its tail is captured, with a peak of at least 5.38 g. The second runs through GRIP, BACKSWING, TURN, FORWARD, PAST BOTTOM, and DONE. It peaks at 5.976 g about 34 ms before B-up at 8.93 s (X −0.81, Y +4.88, Z +3.35 g, radial 5.83 g). Y hits the sensor's +4.88 g ceiling on both throws, so the logged peaks are lower bounds. Logged total acceleration tops out around 6 g.

Both peaks map to 100% for Normal (5.350 g top) and Kobe (4.459 g top). Slider reads about 94% at 5.38 g and 100% at 5.976 g. Ashe's hardest swings can reach 100%, while an ordinary firm swing around 3–4 g lands near 80–90%. Slider's 5.885 g top is already close to the measurable ceiling, so the anchors stayed as shipped.

## Range

Contact is the first deck/hole or grass contact in calm, centered Practice at 240 Hz. Contact and rest distances are measured from release. The Board spans approximately 7.78–8.98 m. Each cell shows contact / rest, in metres, from 0.1.12 to 0.1.13.

| Arc / surface | 60% | 70% | 80% | 90% | 100% |
| --- | --- | --- | --- | --- | --- |
| Slider / SLICK | 7.944/8.308 → 8.500/8.684 | 8.253/8.527 → 8.757/8.771 | 8.566/8.770 → 8.833/8.887 | 8.884/8.915 → 8.880/8.912 | 9.793/10.045 → 10.269/10.534 |
| Slider / STICKY | 7.944/8.494 → 8.500/8.770 | 8.253/8.646 → 8.757/8.771 | 8.566/8.770 → 8.833/8.898 | 8.884/8.915 → 8.880/8.911 | 9.793/10.045 → 10.269/10.534 |
| Normal / SLICK | 7.565/7.692 → 8.101/8.351 | 7.847/8.119 → 8.547/8.671 | 8.190/8.415 → 8.817/8.772 | 8.541/8.667 → 8.891/8.922 | 8.898/8.929 → 10.260/10.440 |
| Normal / STICKY | 7.565/7.692 → 8.101/8.276 | 7.847/8.028 → 8.547/8.639 | 8.190/8.349 → 8.817/8.772 | 8.541/8.634 → 8.891/8.922 | 8.898/8.929 → 10.260/10.440 |
| Kobe / SLICK | 7.033/7.088 → 8.329/8.343 | 7.419/7.478 → 8.684/8.770 | 7.809/7.822 → 8.811/8.772 | 8.442/8.456 → 8.876/8.891 | 8.876/8.891 → 9.989/10.070 |
| Kobe / STICKY | 7.002/7.057 → 8.289/8.298 | 7.404/7.462 → 8.661/8.671 | 7.787/7.795 → 8.821/8.772 | 8.414/8.423 → 8.920/8.930 | 8.920/8.930 → 9.989/10.070 |

At 85–90% all three arcs land and stay on the back deck on both surfaces. The medium anchors reach the hole on both sides. At 100% Slider hits grass 1.29 m past the rear edge, Normal 1.28 m, and Kobe 1.01 m. Slider already reached grass at the old maximum, 0.81 m past the edge. The human mapping now holds the deck window until 90% for all three arcs. It preserves the Slider and Normal launch mapping through their medium anchors and Kobe's original soft and medium trajectories via its calibrated remap. A smooth curve joins these to the back-deck point and then increases launch speed for the last 10% of the meter. The rollout cap still uses the original launch units and acts on deck contact. The launch solver, win windows, CPU, and pinned oracle retain their original physics.

## Wiimote assignment and live power

The original `input_start_match` sampled `connected[1]` once and silently assigned both players to channel 0 if channel 1 was unavailable at match start. The Wii adapter also probed only WPAD channels 0 and 1, so DolphinBar slots 3 and 4 were invisible. The Kinhank config already specified Real Wiimotes for the first two slots.

The adapter now probes all four channels. Player 1 keeps their connected Wiimote or takes the first connected channel. Player 2 uses the first connected channel other than Player 1's. The assignments route turns, menus, and ready/confirm prompts, and the player slot supplies HAND settings and calibration. A two-player start with only one Wiimote offers **Connect second Wiimote**, with **1+2** to connect and Back to cancel, or **Play 2 players with one Wiimote**. If another Wiimote connects during shared play, it takes Player 2's next turn and the game shows a short notice.

Losing an assigned Wiimote pauses the match and cancels any swing without consuming the bag. The recovery prompt identifies the player, and their Wiimote can return on another channel while the other player's assignment is preserved. They can also choose to share the remaining Wiimote. The game retains scores and round state and requires fresh button input before the next throw.

The arrow treated controller power as a fraction of 1.0, so a Normal throw at the previous .76 cap could draw roughly three quarters of the track. The game also sent the arc-adjusted launch power to the renderer. The arrow, its color, the LAST SHOT bar, and the live diagnostics now take their fraction from the same controller power. Numeric labels round that fraction to the nearest percent. At 100% the arrow reaches `ARROW_MAX_PX`.

## Verification

- `make -C wii host-test -j2` passed 24 input tests, 14 throw-trace groups, 21 WPAD adapter tests, 938 physics checks, 3,946 game checks, and 209,137 party checks. The generated constants, pinned oracle and no-IR check passed. The tests cover the power anchors and clip caps, launch slope and continuity, placement on both surfaces, arrow geometry and displayed power, all four WPAD channels, explicit shared play, late joining, recovery on the same or a different channel, stale input suppression, player-specific curl, menus and calibration.
- The release used devkitPPC r51 and libogc 3.2.1 from the previously extracted `devkitpro/devkitppc:20261102` image and WIT 3.05a r8638. The packaged `main.dol` matches `boot.dol`. Both release and payload checksum lists passed, including the manifests inside the release ZIPs, and all three ZIP integrity checks passed.
- `kinhank/dist-0.1.13/BackyardCornhole-BYCEAO.iso` has SHA-256 `f3bc1d1f1734f76b223543366a95b16f1fdd41b9820cef7a4d300a8869489e70`. The Kinhank ZIP is `kinhank/dist-0.1.13/BackyardCornhole-Kinhank-v0.1.13.zip` with SHA-256 `34b382c61fcc7d373137402c72886127c85784f1c3a689bb9a21dc4d4b0ef66f`.
- Dolphin 2609a under Xvfb/OpenGL replayed a synthetic 5.07 g Kobe swing on the rebuilt ISO. Screenshots in `/workspace/agent-logs/wii-0113/` show the live 100% arrow, the 100% LAST SHOT card with the bag past the Board, the two-player Wiimote choice, the **1+2** connection instructions and Blue controlling the game from Wiimote slot 3. The two-Wiimote Dolphin movie supplied button controls. Host WPAD replay verifies two-player motion routing. Physical Kinhank motion and pairing remain unverified.
