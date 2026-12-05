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

## Remote 2 and live power

The Wii adapter already probes, registers, and reads WPAD channels 0 and 1 independently. At match start, the input layer sampled `connected[1]` once. If the second Remote was still handshaking, it assigned both slots to channel 0 for the match. Late channel 1 reports were still polled, but the active-channel filter discarded their play actions. When both channels were already registered, the baseline could use Remote 2. The game now starts with slot 1 on channel 0 and slot 2 on channel 1, waits for the assigned Remote when needed, and asks before sharing Remote 1. Shared menu actions and ready/confirm prompts accept either Remote. A focused HAND or calibration row uses its player's assigned Remote when connected. The active slot's profile controls curl. The Kinhank config already specifies Real Wii Remotes for both channels.

The arrow treated controller power as a fraction of 1.0, so a Normal throw at the previous .76 cap could draw roughly three quarters of the track. The game also sent the arc-adjusted launch power to the renderer. The arrow, its color, the LAST SHOT bar, and the live diagnostics now take their fraction from the same controller power. Numeric labels round that fraction to the nearest percent. At 100% the arrow reaches `ARROW_MAX_PX`.

## Verification

- `make -C wii host-test -j2` passed 21 input tests, 14 throw-trace groups, 16 WPAD adapter tests, 938 physics checks, 3,895 game checks, and 209,137 party checks. The generated constants, pinned oracle and no-IR check passed. The new checks cover the anchors and clip caps, launch slope and continuity, both surfaces' placements, Remote 1/2 turn isolation and curl, shared menus and calibration, reconnecting and explicitly reassigning, and arrow geometry and the displayed and recorded powers.
- The release used devkitPPC r51 and libogc 3.2.1 from the previously extracted `devkitpro/devkitppc:20261102` image and WIT 3.05a r8638. The packaged `main.dol` matches `boot.dol`. Both release and payload checksum lists passed, including the manifests inside the release ZIPs, and all three ZIP integrity checks passed.
- `kinhank/dist-0.1.13/BackyardCornhole-BYCEAO.iso` has SHA-256 `14afec045bb64d23d5344077ccc2aa74430008f49fa9e047d5e75656b58f9c71`. The Kinhank ZIP is `kinhank/dist-0.1.13/BackyardCornhole-Kinhank-v0.1.13.zip`.
- Dolphin 2609a under Xvfb/OpenGL replayed a synthetic 5.07 g Kobe swing on the release ISO. The screenshots in `/workspace/agent-logs/wii-0113/` show the live 100% arrow at full height, the 100% LAST SHOT card with the bag past the Board, and Remote 2 in control on Blue's turn. The dual-Remote movie confirmed button routing. It supplied button-only reports, so the host WPAD adapter replay supplies the dual-Remote throw coverage. Physical Kinhank motion and pairing remain unverified.
