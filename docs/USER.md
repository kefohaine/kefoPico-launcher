# Using kefoPico

kefoPico is based on [Pico Launcher](https://github.com/LNH-team/pico-launcher).
Only what it adds or changes is listed here; everything else works as in the
[original usage guide](https://github.com/LNH-team/pico-launcher/blob/develop/docs/Usage.md).

## App bar and controls

The app bar is **Back · Filter · About**. About opens **Settings** and
**Cheats**, each in its own sheet. The Back arrow is hidden at the drive root,
and the launcher's own `_pico/` folder and `_picoboot.nds` are not listed there.

| Input | Action |
|---|---|
| A | Open the selected item or game. |
| B | Close the open sheet; in the browser, go up a folder (not at the drive root). |
| X | Toggle the selected game's favorite mark. |
| Y | Open the selected game's actions sheet. |
| Arrows | Navigate the menu. |
| L / R | Leap by alphabetic initial in name-sorted folders. |
| START | Save a screenshot of both screens. |
| SELECT | Pick a random game, show it, then launch it a second later. |

## Filter

The **Filter** sheet has **Favorites**, **Completed**, **Played** and **New**
toggles, each **On** or **Off**. On shows only games matching that filter (hides
everything else); Off ignores it. With several On, a game is shown when it
matches any one of them. Played means the game has been launched at least
once; New means it never has. Filters apply per folder and take effect
immediately.

## About

**About** shows credits and the build, then opens **Settings** and **Cheats**
in separate sheets. Cheats is the codes sheet for the game selected in the
browser.

## Settings

**Settings** has **Language**, **Keybinds**, **Display** and **Appearance**
rows. Language follows the console by default; A cycles it through **System**,
English, Français, Deutsch, Italiano and Español. The choice is applied when you
leave the sheet, and the launcher restarts only if it differs from the current
one. Keybinds is the controls table, scrolled with up/down, and its title row
says how many items are showing. Display holds Layout, Sorting and Light;
Appearance opens the theme selector, previewing the selected theme on the top
screen; choosing one restarts the launcher.

A Japanese, Chinese or Korean console falls back to English, since the bundled
fonts cannot draw those interfaces.

In addition to the stock layout and sort choices:

- **Light** (DS Lite/DSi): four or five levels, read live at startup, never
  stored.
- **Recently played** sorting, newest first, unplayed last.

## Favorites, tracking and stats

Marks belong to the ROM file name: moving keeps them, renaming starts over. The
browser draws the same markers as the top screen on each game's cell: a red
heart for favorites, a green check for completed, a gold star for the
most-launched game.

**Y** on a game opens its actions sheet: the game title, its maker code from the
.nds, and **Favorite** / **Complete** buttons, each shown On or Off. The .nds
header carries no publisher name, so the maker code is the closest the card
offers.

Launches record a count and date unless `launchTracking` is `false`; turning it
off keeps existing records.

## Saves

Saves live in `/_pico/custom/saves`, mirroring the game folder:
`/Games/nds/Some Game.nds` → `/_pico/custom/saves/Games/nds/Some Game.sav`.
There is one save per game.

A save that already sits next to its ROM is imported into the manager the first
time its folder is listed, or before launch if the folder was never opened, so
existing saves are used instead of starting fresh.

The next-to-ROM copies are backups. At startup and before a launch the launcher
mirrors the manager save next to the ROM; if a save is missing from
`/_pico/custom/saves`, its local copy is deleted at the next sync. Games start from the
manager file, so the manager is authoritative.

Pressing A on a DS game starts it on its `.sav`. There is no saves manager.

## Random, screenshots, music, DSi-only

- **Random:** SELECT picks a game from the current folder after filters,
  scrolls the browser to it, and starts it one second later. The controls
  are ignored while that second runs.
- **Screenshots:** press START; writes `shotNNN_bot.bmp` and `shotNNN_top.bmp`
  to `/_pico/custom/screenshots`, except while the theme selector is open.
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
| `uiLanguage` | `system` (default), `english`, `french`, `german`, `italian` or `spanish`. |

Files opened through `fileAssociations` count as games for marks and the
library. If stock Pico Launcher rewrites `settings.json`, these keys return to
their defaults; `stats.json` is kept.

## Data

kefoPico-only files live under `/_pico/custom/`: favorites, completed marks,
launch records in `stats.json`, plus `screenshots/`.
The save manager is `/_pico/custom/saves/`. See the [technical reference](TECH.md#game-data).
