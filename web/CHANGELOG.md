# Backyard Games Web — Changelog

All notable changes to the website (home page + five yard games, mobile and desktop browsers)
are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/),
and this project follows [Semantic Versioning](https://semver.org/).

Before `web-v1.0.0`, the site deployed continuously from `main`; see the merged pull requests for that history.

## [Unreleased]

### Added
- Cornhole coaches the first throw on the field, and again after three presses that throw nothing. It remembers a completed throw on the device.
- Cornhole shows a loading screen, and offers a retry when the game cannot download.

### Fixed
- Cornhole Practice no longer shows a score that never changes or a four-bag count that runs out.
- Tournament messages use the same names as the scoreboard instead of RED, BLUE and CPU.
- The button after a two-player match starts a rematch. Main menu has its own button.
- Cornhole pulls can reach full power on short screens. Returning within 12 pixels cancels the throw.
- Keyboard activation, pinch zoom and leftward wind labels work in Cornhole.
- Practice retires invisible bags while retaining statistics and points. Knock-in messages show the change to both round scores.
- Tournament cards show circuit wind, rival tips and an accurate final victory. Starting a new career requires confirmation.
- Line up left or right of center and throw straight: the bag flies straight and lands to that side of the hole.
- Straight throws no longer auto-aim at the hole.

### Changed
- Cornhole scores, round totals, turn and coaching sit on solid panels. Missed throws say what to change.
- Cornhole round results are a scorecard. The tournament ladder is grouped by circuit. Help explains scoring.
- Cornhole shows live round totals and adds adjustable sound effects for throws, contacts, holes and scoring.
- The site's files moved into `web/`, which Vercel now serves (`"outputDirectory": "web"`). Pages and URLs are unchanged.
