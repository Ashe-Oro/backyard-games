# Backyard Games — Web

This folder is the website Vercel serves. Paths and commands in this file are relative to `web/`.
For the other builds (arcade cabinet, Wii) see the [repository README](../README.md).

Backyard Games has a buildless home page at `/` and five static Three.js games:

- Backyard Cornhole: `/cornhole/` (served from `cornhole/index.html`).
- Backyard Beer Pong: `/beer-pong/` — Solo Practice, vs CPU, same-screen 2 Player, and the eight-rival Cup Circuit tournament.
- Ladder Golf: `/ladder-golf/` — three rungs, three bolas, exact 21; optional bonus.
- Washers: `/washers/` — box-and-cup rules, three washers, exact 21.
- Lawn Darts: `/lawn-darts/` — Handly Cup scoring, two darts, first to 21+.

All five support practice and same-screen two-player games. New games also have CPU matches, first-visit rules, pause and practice clear. Shared new-game rendering and controls are in `yard-games/engine.js`; independently tested scoring is in `yard-games/rules.mjs`. Source rule links appear in each new game’s How to Play dialog.

Cornhole and Beer Pong use distance-based throws. To play, grab the bag or ball, drag sideways to position it, pull down for power and diagonally to aim, then release. Return to the starting point to cancel. All five games share a power-colored arrow and faint full-power reference (`yard-games/power-arrow.js`): blue through green/yellow/orange to red. Arrow length scales with power, and release retains the same color and length. Cornhole reflects its calibrated physical throw power. Cornhole retains PUSH / NORMAL / KOBE throw heights and bag surfaces.
Beer Pong uses one throw per turn. Every mode allows one table bounce; a second bounce ends the shot. Every sink removes exactly one cup. CPU opponents mix arc and bounce shots. Swatting is disabled for both players via `beer-pong/features.mjs` (`FEATURES.swatting=false`), including hands, targets, cues and input. Each player gets one optional re-rack before throwing at 6, 4, 3 or 2 target cups. Practice refills restore the rack and re-rack allowance.

## Deployment

The GitHub repository is connected to the existing Vercel project `backyard-games`
in the `ashe-oros-projects` team.

- Production: https://playbackyardgames.vercel.app/
- Every push or merge to `main` automatically creates a production deployment.
- Vercel automatically assigns the production domains after a successful deployment.
- Other branches receive preview deployments through the Vercel Git integration.
- No separate build or dependency installation is needed for the static game.
- Vercel serves only this `web/` folder: the root `vercel.json` sets `"outputDirectory": "web"`, and the root `.vercelignore` excludes `arcade`, `wii`, `shared`, `docs`, `web/tests` and test screenshots.

Manage the connection in Vercel's **Settings → Git** and production branch tracking
in **Settings → Environments → Production**. Deployment status appears on GitHub
commits and in the Vercel dashboard.

This integration deploys the game; browser regression tests currently run locally
and are not an automated release gate.

## Tests

`tests/MANIFEST` classifies every file in `tests/`: **modern** checks must pass, **known-fail** checks are
accepted pre-existing failures (they already fail at `a07afaa`), **legacy** Python suites are not run, and
**tool** files are helpers. From anywhere in the repo:

```bash
npm ci --prefix arcade                                  # provides playwright-core
node web/tests/run-manifest.mjs                         # serves web/ itself, runs modern + known-fail
node web/tests/run-manifest.mjs --only cornhole_reach_check.cjs  # browser shots
node web/tests/cornhole_game_check.mjs                  # offline, from a full checkout
node web/tests/run-manifest.mjs --list                  # show the classification
```

The runner header documents each input: served root (`--root`), base URL (`--base-url`/`BASE_URL`),
browser (`--chrome`/`CHROME_PATH`, else system Chrome/Chromium, else Playwright's Chromium), `NODE_PATH`,
working directory (the served root) and artifact directory (`--artifacts`/`SHOTS`, with `results.json`).

## Shared scenery

All five games use `yard-games/backyard.js` for a deterministic voxel backyard: oak/birch trees, fences, plants, lanterns and party props. Static blocks are instanced by material. Scenery stays separate from camera, collision and scoring logic. Cornhole retains its board and bag art, animated dog and wind pennant. Shared grain textures and equipment details tie the lawn games together; target dimensions and scoring geometry are unchanged.

## Adding a game

Keep each game in its own directory, such as `cornhole/` or `beer-pong/`, with a menu link back to `/`. Add an `article.game-card` to the home page’s `.game-grid` in `index.html`, a 720 × 400 scene image in `assets/`, and a direct Play link. The responsive grid wraps automatically as games are added. `home.css` styles the shared home page independently of the games.

The primary Vercel address is https://playbackyardgames.vercel.app/. The previous backyard-cornhole.vercel.app address remains attached for existing links.

## Beer Pong opponent profiles and feature switches

Swatting code is parked behind the disabled release switch in `beer-pong/features.mjs`; changing that switch requires a deployment. `beer-pong/opponents.mjs` couples shooting accuracy and swat ability in overall opponent profiles (`rookie`, `regular`, `ace`, `boss`). `startMatch('cpu', profileId)` is ready for tournament opponents; the current vs-CPU match uses `regular`. There is no separate swat settings screen. Tune attention, reaction delay/jitter, hand speed, tracking interval, prediction, aim error and reach in those profiles. Attention gates noticing a bounce; a miss or hit is then determined by the fixed-step hand/ball geometry. `beer-pong/glove.js` renders the floating white glove at that same simulated position. CPU opponents mix arcs and physically planned bounce shots; bounce frequency belongs to the same overall opponent profile. There are no separate bounce/swat difficulty settings.

Original bounce reference (this game awards one cup per sink): [BPONG sections 4.2–4.3](https://bpong.com/wsobp/official-rules-of-the-world-series-of-beer-pong/). This game retains its existing one-shot turns and one optional re-rack house rules.

### Beer Pong tournament

The Cup Circuit has eight named rivals across four circuits, with increasingly accurate CPU throws and distinct pixel portraits. Wins unlock the next rival and save locally; losses allow rematches. Reloading restarts the pending match. A completed circuit awards the champion trophy, and New Tournament resets progress. If browser storage is blocked, the tournament remains playable for the current session.

Tournament rules match casual CPU play: ten cups, one bounce allowed, one cup per sink, no swatting, and one re-rack per player. Solo practice, casual CPU and pass-and-play remain separate modes.

Tournament checks: `node tests/beer_pong_tournament_check.mjs` and `BASE_URL=http://127.0.0.1:8013 NODE_PATH=/opt/homebrew/lib/node_modules/agent-browser/node_modules node tests/beer_pong_tournament_ui_check.cjs` against a local server.

Tournament tuning lives in `beer-pong/tournament.mjs`: each rival has shooting accuracy/spread and a `rimBounce` restitution value for their target cups. Pete opens with broad aim errors and very soft rims; rim bounce rises from 0.05 to the standard 0.30 by the final rival. Player-owned cups and non-tournament cup physics keep their standard response. Cup artwork/opening size, one-bounce/one-cup scoring and no-swat rules are unchanged.

### Cornhole challenge

Grab the bag and pull down. The first 12 CSS pixels are a cancel zone. From there power increases linearly, reaching full power at 90% of the space to the bottom of the screen or 400 more pixels, whichever comes first. Speed and hold time do not affect power. Return to the cancel zone before release to keep your bag. The camera stays fixed. A straight pull from either side stays in that lane.

In calm Practice, check a Board finish, hole and overshoot for each height and surface. For a Push with Slick, place a blocker first using Normal and Sticky. The blocker slows the sliding bag. The browser check reports the three measured power percentages per combination. It covers portrait and landscape phones and desktop sizes up to 2560 × 1440.

Round totals show both teams’ settled points before cancellation. If Blue knocks Red’s board bag into the hole and stays on the board, the change is Red +2 and Blue +1. With no other scoring bags, Red wins the round 3–1 and adds two match points.

Pause to adjust or mute sound effects. Browser audio starts on interaction. Reduced motion suppresses throw trails, gusts and celebration particles. Keyboard users can activate menu buttons with Enter or Space. Pinch zoom remains available.

Matches share one crosswind for both players throughout a round. The next round switches its direction and chooses a fresh strength. Casual matches use 6–10 mph; tournament circuits progress through 4–6, 6–9, 9–12 and 12–15 mph. The existing wind arrow and pennant show the conditions. Practice remains calm. No aim sway, new controls, board-size changes or scoring changes.

Cornhole wind also drives faint world-space gust streaks (`cornhole/wind-streaks.js`). Density, length, speed and opacity scale with strength; calm weather and reduced-motion preferences hide them, and pausing freezes them. A separate seed and one draw call keep the effect independent of gameplay.

Cornhole coaching rules live in `cornhole/coach.mjs`: a card appears after one calm second, steps aside after 20, shows at most three times per visit, and returns after three failed presses. A completed throw is stored in `backyard-cornhole-throw-learned`. Check with `tests/cornhole_coach_check.mjs` and `tests/cornhole_hud_check.cjs`.

Cornhole mobile bag choices start collapsed as a compact bottom-left button. Expanded choices open below the score area, with 44px targets; Pause provides menu access. Mobile starts compact and remembers its own choice separately from desktop. Game document entry assets use root-relative paths so clean and trailing-slash routes both load. Check with `tests/game_route_check.cjs` and `tests/cornhole_mobile_options_check.cjs`.

Shot-strength feedback uses only the colored arrow in every game. Post-throw strength/direction coaching boxes are removed; scoring and round messages remain.

Gameplay has no persistent drag/pull/release/cancel text prompts. Colored arrows and grab/pull visuals provide the cues; optional help and rules remain available.

### Shared game UI

All five games load `/yard-games/ui.css` after their local styles. It owns the
teal/cream/gold palette, pixel typography, mode tiles, HUD controls, focus states,
and modal actions. Keep game-specific layout and scene art in the game's own
files; add shared UI changes here so the games stay consistent. Mode choices use
cream tiles; primary actions use gold; secondary actions use teal. Touch controls
are at least 44px high. Help is optional from the menu or pause screen in every
game; play never waits for an instruction screen.
