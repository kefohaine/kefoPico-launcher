# Fork notes

kefoPico is based on Pico Launcher Enhanced v1.12.0 by rasalopa, itself a fork
of Pico Launcher by the LNH team. This page lists only the differences.

## Removed

### Pico Loader Enhanced features

All features that required
[Pico Loader Enhanced](https://github.com/rasalopa/pico-loader):

- **In-game exit** — the key combo (`exitCombo`) and the code that returned to
  the launcher from inside a DS game.
- **Play time** — frame counting, `playSeconds`/`playMinutes`, total and
  per-game play time, and the session records in `gamedata.json`.
- **Per-game language** — the **Language** menu entry, `gameLanguage`, and the
  Pico Loader API v4 header field. The launcher uses API v3.

### Game deletion

The **Delete game** menu entry, its confirmation sheet, the ROM/save/slot
deletion code and the game-data cleanup.

### Theme deletion

The trash button in the theme selector, its confirmation sheet, the folder
deleter and the delete rules.

### Bundled themes

The sample `_pico/themes` folders are removed: kefoPico ships no bundled custom
theme.

### Branding and assets

- The Enhanced name and rasalopa's avatar are removed from the about sheet and
  from the screenshots.
- Icons and screenshots for the removed features are deleted.

## Added

- The project is renamed **kefoPico**, versioned **1.0.0**, and hosted as
  [kefohaine/kefoPico-launcher](https://github.com/kefohaine/kefoPico-launcher).
- The Info sheet uses the kefoPico icon from `Documents/icon.bmp`.
- The theme selector paints a preview for themes that have neither
  `preview.bin` nor a custom `topbg.bin`, using the theme's primary color.
- Brightness on a DSi: five levels through its MCU. The DS Lite keeps its four
  levels; those are the only two consoles with a brightness row.
- Documentation is organized as [README](../README.md), [USER](USER.md),
  [TECH](TECH.md) and this page.

## Changed

- The app bar replaces the menu: Filters (Favorites, Completed, Played and New
  save), Library, Preferences and Info. The recently played panel is now a
  sorting mode; New save moved into the filters sheet. The library lists every
  game on the card, with favorite, completed and played badges.
- `gamedata.json` no longer writes `playSeconds`, `playMinutes`, `gameLanguage`
  or the `session*` root keys.
- `settings.json` no longer reads or writes `exitCombo`.
- The about sheet names kefoPico and kefohaine instead of Enhanced and rasalopa.

## Release history

### 1.0.0

First kefoPico release, based on Pico Launcher Enhanced v1.12.0.

- Added the kefoPico app bar, library, filters and preferences.
- Fixed a white screen at boot caused by the library scan pulling in the C++
  runtime's exception-pool initializer before the launcher's heap exists.
