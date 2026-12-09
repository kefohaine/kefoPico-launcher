# Fork notes

kefoPico is based on Pico Launcher Enhanced v1.12.0 by rasalopa, itself a fork
of [Pico Launcher](https://github.com/LNH-team/pico-launcher). Only differences
are listed.

## Removed

- **Pico Loader Enhanced extras:** in-game exit (`exitCombo`), play time
  (`playSeconds`/`playMinutes`, sessions) and per-game language. kefoPico uses
  Pico Loader API v3.
- **Delete game** and **delete theme**, with their confirmation sheets and
  deletion code.
- The bundled `_pico/themes` sample themes.
- Enhanced/rasalopa branding and the unused assets for removed features.

## Added

- kefoPico **1.0.0**, hosted at
  [kefohaine/kefoPico-launcher](https://github.com/kefohaine/kefoPico-launcher);
  the Info sheet uses the kefoPico icon.
- Live brightness: five levels on DSi, four on DS Lite.
- A generated theme-selector preview when a theme has no `preview.bin` and no
  custom `topbg.bin`.

## Changed

- App bar is Back, Filters, Library, Preferences and Info. Recently played is a
  sort mode; New save lives in Filters; Library lists every game with badges.
- DS saves live under `/_pico/custom/saves` and are mirrored next to the
  ROMs. `settings.json` no longer reads or writes `saveLocation`, and saves
  outside `/_pico/custom/saves` are not imported.
- `gamedata.json` drops `playSeconds`, `playMinutes`, `gameLanguage` and the
  `session*` keys; `exitCombo` is no longer read from settings.
- The Info sheet names kefoPico and kefohaine.
