# Using kefoPico

kefoPico is based on [Pico Launcher](https://github.com/LNH-team/pico-launcher).
Only what it adds or changes is listed here; everything else works as in the
[original usage guide](https://github.com/LNH-team/pico-launcher/blob/develop/docs/Usage.md).

## App bar and controls

The app bar is **Back · Filters · Library · Preferences · Info**. The gear still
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

The **Filters** sheet has Favorites (All/Only), Completed and Played (All,
Hidden, Only), plus **New save** for a DS game. Filters combine, apply per
folder, and take effect when the sheet closes.

## Library

**Library** shows games in storage, played, favorites and completed, over a
scrollable list of every game from the card root, subfolders included. Rows
carry heart, check and clock badges.

## Info

**Info** shows credits, the kefoPico version and build, the source repository,
the icon and a controls cheat sheet. Up/down scrolls it; B closes it.

## Preferences

In addition to the stock layout and sort choices:

- **Light** (DS Lite/DSi): four or five levels, read live at startup, never
  stored.
- **Recently played** sorting, newest first, unplayed last.
- **Hide empty folders**, including folders containing only empty folders.

## Favorites, tracking and stats

Marks belong to the ROM file name: moving keeps them, renaming starts over. A
gold star marks the most-launched game. Launches record a count and date unless
`launchTracking` is `false`; turning it off keeps existing records.

## Saves

All DS saves live under `/_pico/custom/saves`, mirroring the game folder:
`/Games/nds/Some Game.nds` → `/_pico/custom/saves/Games/nds/Some Game.sav`, with `.sav1` to
`.sav9` for extra slots. Games with the same name in different folders keep
separate saves.

The copy next to the ROM is a mirror. At startup and before each launch,
`/_pico/custom/saves` overwrites it. If a save is deleted from `/_pico/custom/saves`, its mirror is
removed at the next startup. Only files in `/_pico/custom/saves` are read; the copies
outside it are mirrors. During a game the launcher is not running, so in-game
writes reach the mirror at the next startup/launch.

Pressing A on a DS game with extra saves opens the picker; **New save** uses
the lowest free slot. The picker opens on the last used slot. If the path is too
long or `/_pico/custom/saves` cannot be used, the launch is refused (`Name too long for Save
N`, `Folder path too long`, `Couldn't use saves`).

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
| `romBrowserHideEmptyFolders` | Hide folders with nothing playable. |
| `launchTracking` | `false` stops launch counts and dates. |

Files opened through `fileAssociations` count as games for marks and the
library. If stock Pico Launcher rewrites `settings.json`, these keys return to
their defaults; `gamedata.json` is kept.

## Data

kefoPico-only files live under `/_pico/custom/`: favorites, completed marks,
launch records and save-slot metadata in `gamedata.json`, plus `saves/` and
`screenshots/`. See the [technical reference](TECH.md#game-data).
