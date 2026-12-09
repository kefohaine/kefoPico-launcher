# Using kefoPico

kefoPico is based on [Pico Launcher](https://github.com/LNH-team/pico-launcher).
Only what it adds or changes is listed here; everything else works as in the
[original usage guide](https://github.com/LNH-team/pico-launcher/blob/develop/docs/Usage.md).

## App bar and controls

The app bar is **Back · Filters · Library · Preferences · About**. The gear still
opens the display and sort settings, now inside Preferences.

| Input | Action |
|---|---|
| X (short) | Toggle favorite. |
| X (hold) | Toggle completed. |
| A on a DS game with extra saves | Open the save picker. |
| SELECT + A | Launch a random game from the current folder. |
| START (hold) | Save a screenshot of both screens. |
| L / R | In a name-sorted folder, jump by initial; still page lists and cheats. |

## Filters

The **Filters** sheet has **Mode** (Include/Exclude) and On/Off toggles for
Favorites, Completed and Played. Include keeps games with every tag that is On;
Exclude drops games with any tag that is On; Off tags are ignored. Filters
combine, apply per folder, and take effect when the sheet closes.

## Library

**Library** shows games in storage, played, favorites and completed, over a
scrollable list of every game from the card root, subfolders included.
`_picoboot.nds` is excluded. Rows show the game title and colored heart, check
and controller badges for the tags they have.

## About

**About** shows credits and the build, then opens **Keybinds** and **Saves**.
Keybinds is the controls table; Saves lists the files under `/_pico/saves`.
Both scroll with up/down; B returns to About.

## Preferences

In addition to the stock layout and sort choices:

- **Light** (DS Lite/DSi): four or five levels, read live at startup, never
  stored.
- **Recently played** sorting, newest first, unplayed last.

## Favorites, tracking and tags

Marks belong to the ROM file name: moving keeps them, renaming starts over. A
gold star marks the most-launched game. Launches record a count and date unless
`launchTracking` is `false`; turning it off keeps existing records.

## Saves

DS saves stay next to their ROM: `Some Game.sav`, with `.sav1` to `.sav9` for
extra slots. `/_pico/saves` mirrors the same relative path, e.g.
`/Games/nds/Some Game.sav` → `/_pico/saves/Games/nds/Some Game.sav`.

At startup the launcher syncs each mirrored save, and before a launch it syncs
the selected one. The newer copy wins; on a tie `/_pico/saves` wins. The game
always starts from the next-to-ROM file, so saves written during play reach
`/_pico/saves` at the next startup/launch.

Pressing A on a DS game with extra saves opens the picker; **New save** uses
the lowest free slot. The picker opens on the last used slot. A save path that
is too long is refused (`Name too long for Save N`, `Folder path too long`).

## Random, screenshots, music, DSi-only

- **Random:** SELECT + A picks from the current folder after filters; SELECT
  alone does nothing.
- **Screenshots:** hold START; writes `shotNNN_bot.bmp` and `shotNNN_top.bmp`
  to `/_pico/custom/screenshots`, except in the theme selector.
- **Per-folder music:** put `bgm.bcstm` directly in a folder; subfolders do not
  inherit it.
- **DSi-only games:** on DS/DS Lite the launch is refused with `Needs a DSi or
  3DS`; DSiWare counts as DSi-only.

## Settings added

| Key | Meaning |
|---|---|
| `romBrowserSortMode` | Also accepts `RecentlyPlayed`. |
| `romBrowserHideEmptyFolders` | Empty folders are hidden by default. |
| `launchTracking` | `false` stops launch counts and dates. |

Files opened through `fileAssociations` count as games for marks and the
library. If stock Pico Launcher rewrites `settings.json`, these keys return to
their defaults; `tags.json` is kept.

## Data

kefoPico-only files live under `/_pico/custom/`: favorites, completed marks,
launch records and save-slot metadata in `tags.json`, plus `screenshots/`.
The save manager is `/_pico/saves/`. See the [technical reference](TECH.md#game-data).
