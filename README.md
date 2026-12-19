# Backyard Games

One repo, four deployment targets, plus shared cornhole rules data.
The current test target is **Kinhank** (Dolphin on the Kinhank). See [TARGETS.md](TARGETS.md).

| Folder | What | Ships to | Changelog | Tags |
|---|---|---|---|---|
| [`web/`](web/) | Buildless static site: home page + five Three.js yard games (phones and desktops) | Vercel project `backyard-games` → https://playbackyardgames.vercel.app/ | [web/CHANGELOG.md](web/CHANGELOG.md) | as they are today (`web-vX.Y.Z` when cut) |
| [`arcade/`](arcade/) | Backyard Cornhole Arcade: Electron, trackball + buttons. The build uses `arcade/cabinet-snapshots/1.0.8/resources-app/` | The Batocera arcade cabinet (Ports) | [arcade/CHANGELOG.md](arcade/CHANGELOG.md) | `arcade-vX.Y.Z` |
| [`wii/`](wii/) | Native Wii homebrew port of cornhole (libogc/devkitPPC), 0.1.13 playable | Original Wii via Homebrew Channel zip and ISO (480p/480i) | [wii/CHANGELOG.md](wii/CHANGELOG.md) | `wii-vX.Y.Z` |
| [`kinhank/`](kinhank/) | Same Wii ISO plus Dolphin GameSettings at 3× (about 1080p) | Kinhank X5 Pro, installed by Retro over ADB | [kinhank/CHANGELOG.md](kinhank/CHANGELOG.md) | `kinhank-vX.Y.Z` |
| [`shared/`](shared/) | Cornhole rules data (geometry, physics constants, scoring, wind) + drift check. Data only | Not shipped; checked against web and arcade | — | — |
| [`docs/`](docs/) | Wii port spec, plan, repo layout, Wiimote mapping | — | — | — |

Root files: [TARGETS.md](TARGETS.md), `vercel.json` (`"outputDirectory": "web"` + CSP header), `.vercelignore`, and
[`CHANGELOG.md`](CHANGELOG.md) (an index; tags `v1.0.0`–`v1.0.8` are legacy arcade release names).

## Build and test

Every command runs from the repo root.

```bash
# web: serve locally (no build step)
python3 -m http.server 8000 --directory web
# web: the manifest runner serves web/ itself and runs web/tests/MANIFEST (28 modern checks must pass,
# 2 older Beer Pong failures are reported separately). Install playwright-core first.
npm ci --prefix arcade --ignore-scripts
node web/tests/run-manifest.mjs
node web/tests/run-manifest.mjs --only cornhole_reach_check.cjs  # mouse and touch
node web/tests/cornhole_game_check.mjs  # offline game logic with the same shots

# arcade: tooling, current cabinet gameplay, verified offline site and pinned reference
(cd arcade && npm ci && npm test && npm run build:site)
(cd arcade/cabinet-snapshots/1.0.3 && node --test tests/*.test.mjs)

# shared: drift check requires the parsers and commit a07afaa in the clone
npm ci --prefix shared/cornhole
node --test shared/cornhole/tests/*.test.mjs

# wii (original hardware artifacts)
make -C wii host-test
make -C wii release

# kinhank (current test target): same ISO plus 3x GameSettings
make -C kinhank ISO=../wii/dist/BackyardCornhole-BYCEAO.iso
```

The [arcade release checks](arcade/README.md) compare the staged site with the 1.0.8 source
and replay three speed traces. Keep the 1.0.3 snapshot intact for the Wii oracle.
Verify the extracted package and retain a rollback copy before a cabinet update.
