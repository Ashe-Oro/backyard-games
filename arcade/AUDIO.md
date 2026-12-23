# Arcade audio direction

Keep the sound bed quiet and local: scattered birds, soft breeze/leaves, distant
conversation, occasional cup clinks and keg pours. Avoid intelligible repeated
speech. Duck ambience/music for bag impacts and hole celebrations when effects
are integrated. Keep each layer separately adjustable; do not fill every second.

## Sources checked, 2026-11-06

- Kenney Impact Sounds: https://kenney.nl/assets/impact-sounds — CC0; 130 files.
  Audition grass footsteps, gentle wood hits and light metal/cup-like taps.
  Official licensing: https://kenney.nl/support . Keep the included license.
- Freesound: https://freesound.org/help/faq/ — licenses vary per recording.
  Search for garden birds, backyard crowd walla, beer pouring and glass clinks.
  Prefer CC0; save the original sound page, creator and license with each file.
  Candidate: Magnesus, "Forest birds - ambient seamless loop" (CC0),
  https://freesound.org/people/Magnesus/sounds/723913/ .
  Candidate: YouMightLikeThis, park birds/leaves/conversation (CC0),
  https://freesound.org/people/YouMightLikeThis/sounds/798750/ .
  These need listening/editing before integration. No recordings are bundled.
  Rejected garden recording 410310: its current page is CC BY-NC, despite
  third-party credits calling it CC0; do not rely on those outside credits.
- Incompetech: https://incompetech.com/music/royalty-free/licenses/ — possible
  source for a later curated soundtrack; check the selected track's terms and
  include required credit, or obtain its appropriate paid license. No music
  from this catalog is bundled.

Music direction: relaxed instrumental acoustic funk, light blues or easygoing
lo-fi, without vocals, hard drops or constant arcade jingles. A small rotating
set should feel like a cookout radio, not a competitive countdown.

## Gameplay effects in the 1.0.8 builder

The offline site includes the procedural Web Audio cues from
`web/cornhole/sfx.mjs`. A throw, grass landing, board landing, bag contact,
hole drop and round result each have a distinct cue. In MUSIC, press EFFECTS
to step down to 0% and again to restore full volume. Music volume and
playback settings remain independent. A bare snapshot without this staged
module or a host without Web Audio runs silently for gameplay effects.

## Local playlist implemented

Pause menu → MUSIC. Choose a folder, or put files in the default location and
select REFRESH. Default on Batocera: `/userdata/music/backyard-cornhole`.
Windows/macOS default: `Backyard Cornhole` inside the user's Music folder.
Supported: MP3, OGG, WAV, M4A. Top-level files play in natural filename order
(e.g. `01 - …`, `02 - …`) and loop through the list. PLAY/PAUSE, NEXT TRACK and
volume use the existing menu navigation/buttons. Folder and volume persist.
Playback is offline; users supply their own tracks. No commercial songs ship.
Files over 100 MB are skipped; unreadable/unplayable tracks are skipped, with a
bounded stop if none can play. File changes require REFRESH.

Sound effects/ambience above are a researched shortlist, not shipped recordings.
Audio playback still needs a cabinet listening test; automated decoding is not
an assessment of music taste, loudness balance or speaker quality.
