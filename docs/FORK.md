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

- kefoPico **Beta**, hosted at
  [kefohaine/kefoPico-launcher](https://github.com/kefohaine/kefoPico-launcher);
  the About sheet uses the kefoPico icon.
- Live brightness: five levels on DSi, four on DS Lite.
- A generated Appearance preview when a theme has no `topbg.bin`.
- Interface language follows the console's firmware setting by default, with a
  Language row in Settings (English, French, German, Italian, Spanish).

## Changed

- App bar is Back, Filter and About; Settings and Cheats open from About as
  sheets, with an Accessibility sheet (Keybinds, Audio Feedback, Language)
  inside Settings. Recently played is a sort mode. Filter has On/Off toggles for
  Favorites, Completed and New, showing the union when several are on.
- Save handling is back to the stock Pico Launcher behavior, with one exception:
  the Save sheet's Temporary slot uses `/_pico/temporary.sav` and deletes it at
  boot. `settings.json` no longer reads or writes `saveLocation`.
- `gamedata.json` is now `stats.json`.
- `stats.json` drops `playSeconds`, `playMinutes`, `gameLanguage` and the
  `session*` keys; `exitCombo` is no longer read from settings.
- The About sheet names kefoPico and kefohaine.
