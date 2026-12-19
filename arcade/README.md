Backyard Cornhole Arcade — 1.0.8
================================================

Offline Cornhole for one shared trackball. Practice, two players, or the
standard eight-rival tournament. The Batocera cabinet uses the native Linux
build under Ports. The website and its saves are separate.

PLAY
----
Wait for the glow around the bag. Roll forward to throw. Speed sets power.
Roll left or right of straight ahead to aim. A straight roll stays parallel
to the center line from your chosen stance. Sideways rolls leave it in place.
An optional back-left windup (A) hooks the landing right. Back-right (C)
hooks left. Straight back or no windup gives zero spin. Slick slides farther
than Sticky. A short arrow shows a soft roll and a filled guide shows full
power. The arrow holds for two seconds after release, then fades.

| P1 button | Index | In play | In menus |
|---|---:|---|---|
| Top 1 | 0 | Cycle Slider / Normal / Kobe | Confirm |
| Top 2 | 1 | Cycle Slick / Sticky | Back / menu |
| Top 3 | 2 | Reset bag | No action |
| Top 4 | 6 | Clear board in Practice | No action |
| Bottom 1 | 3 | Move left 0.05 m | Confirm |
| Bottom 2 | 4 | Move right 0.05 m | Back / menu |
| Bottom 3 | 5 | Reset bag | No action |
| Bottom 4 | 7 | Tuck or show KEYS | Tuck or show KEYS |

Buttons 8 and 9 pause during play. In menus, 8 goes back and 9 confirms.
Each press acts once. Setup bindings override defaults except CLEAR and KEYS.
Placement stops at ±0.45 m. RESET centers the ready bag and clears windup.
CLEAR keeps Practice statistics. KEYS remembers your choice.
The live board view and match and round scores stay visible in play.

Keyboard fallback uses H for height, F for surface, R for reset, Enter to
select, Escape to pause and F2 for setup. Alt+F4 exits.

CALIBRATION AND CONDITIONS
--------------------------
CABINET SETUP offers FULL POWER and CALIBRATE TRACKBALL. Let the ball stop,
roll forward firmly, then stop. A reference roll sets 70% power to leave
headroom for harder throws. Calibration returns to setup without spending a
bag. Escape cancels. Both the title and pause menu support calibration.
The peak speed window is 80 ms. Factory full power is 6,048 counts per second.
Stroke length (default 400 counts) limits release distance. Saved bindings
and sensitivity survive upgrades. Old factory speeds migrate to the new
default. A roll started too early needs a quiet interval before a new throw.

Two-player wind defaults to calm. Setup changes apply next round. Practice
changes apply between throws. Tournament wind follows the circuit. In MUSIC,
cycle EFFECTS down to 0% to mute gameplay cues independently of music.

NATIVE BATOCERA PACKAGE
----------------------
Back up the existing package and metadata. Stage and verify the Linux ZIP
outside the ROM collection before replacing its files while Cornhole is closed.
Runtime: /userdata/system/backyard-games/BackyardCornhole-linux
Ports launcher: /userdata/roms/ports/BackyardCornhole.sh
Log: /userdata/system/logs/cornhole-native.log
Music: /userdata/music/backyard-cornhole (or choose a local folder in Music).
The runtime uses a private bundled libcups; it does not replace system libraries.

The launcher releases only Cornhole's stranded virtual exit keys before handing
back to Batocera. Batocera-Support contains the separately reviewed gameStop
hook for /userdata/system/scripts/90-release-virtual-hotkeys.sh. It releases
hotkeygen's virtual keys at game exit, never physical keys or input mappings.
Keep the existing installed hook when updating Cornhole. Backups and successful
Cornhole/Sega exit tests were preserved in the cabinet's es-diagnosis cache.

The obsolete Windows/Wine package is not the cabinet's supported launcher.
Prepare a recoverable backup outside scanned ROM folders before removing it.
Do not remove other Windows games or Wine prefixes. Artwork and metadata are
prepared in media/; their installation and Favorites verification remain pending.

DEVELOPMENT AND QA
------------------
From arcade/ run npm ci, npm test, then npm run build:linux.
For an offline site only, run node build.mjs --site. For a local Mac smoke
package, run node build.mjs --mac. Browser and Electron checks in tests/
accept CHROME_PATH, ELECTRON_PATH, BASE_URL and SHOT_DIR where applicable.

The release source is cabinet-snapshots/1.0.8/resources-app. Site and app
builds stage its renderer and vendor files plus web/cornhole/sfx.mjs. Desktop
packages also use that release's Electron bridge. Builders check version,
staged file equality and three speed traces. The 1.0.3 physics reference
remains pinned separately. Vercel excludes the arcade tree.

Before deployment, keep a working rollback copy outside scanned ROM folders.
Extract the archive and run the following from arcade/ against the extracted
resources/app/dist/site, substituting its actual path.

    node --input-type=module -e "import {verifySite} from './release.mjs'; await verifySite(process.argv[1])" /path/to/resources/app/dist/site

Confirm v1.0.8 on screen, saved bindings and calibration, both calibration
entry paths, one throw per ready glow, button placement, spin, arrow and
CLEAR. Toggle wind in flight and verify the change waits until the next
round. Test music and effects together and muted, then exit and relaunch.
Retain the app profile for saves and settings. A local build does not
establish the installed cabinet version.
