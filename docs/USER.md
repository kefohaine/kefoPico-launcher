# Using kefoPico

kefoPico is based on [Pico Launcher](https://github.com/LNH-team/pico-launcher).
Only what it adds or changes is listed here; everything else works as in the
[original usage guide](https://github.com/LNH-team/pico-launcher/blob/develop/docs/Usage.md).

## App bar and controls

The app bar is **Back · Filter · Library · About**. Preferences and Keybinds are
opened from About, each in its own sheet. The Back arrow is hidden at the drive
root.

| Input | Action |
|---|---|
| A | Open the selected item or game. |
| B | Close the open sheet; in the browser, go up a folder (not at the drive root). |
| Y | Manage the selected ROM: name, marks, statistics and saves. |
| Arrows | Navigate the menu. |
| L / R | Leap by alphabetic initial in name-sorted folders. |
| START | Save a screenshot of both screens. |
| SELECT | Launch a random game from the current folder. |

X and Y are reserved for upcoming shortcuts.

## Filter

The **Filter** sheet has **Favorites**, **Completed** and **Unplayed** toggles,
each **On** or **Off**. On shows only games matching that filter (hides
everything else); Off ignores it. With several On, a game is shown when it
matches any one of them. Unplayed means the game has never been launched.
Filters apply per folder and take effect immediately.

## Library

**Library** shows totals — total, played, favorites and completed — over the
most played game and two actions:

- The **most played game** button shows the game title and `played Nx`, with a
  gold frame and star. A or a tap launches it, exactly as its row would in the
  browser.
- **Saves** opens the highlighted game's slot manager: pick the slot that
  should be active. It becomes `<name>.sav`; the other saves get `.off`.
- **Screenshots** opens a raw viewer process: a plain list of the file names
  under `/_pico/custom/screenshots`, the selected image on the top screen, and
  a back button. No sorting, pairing or favorites.

**Y** opens the ROM Manager for the highlighted game: its title and file name,
Favorite and Completed toggles, last played date, play count, and its saves.

## About

**About** shows credits and the build, then opens **Preferences** and
**Keybinds** in separate sheets. Keybinds is the controls table, scrolled with
up/down; its title row says how many items are showing.

## Preferences

**Preferences** has **Language**, **Appearance**, **Display** and **Cheats**
rows. Language follows the console by default; opening it lists **System**,
English, Français, Deutsch, Italiano and Español, and choosing one saves it and
restarts the launcher. Appearance opens the theme selector, previewing the
selected theme on the top screen; choosing one restarts the launcher. Display
holds Layout, Sorting and Light; Cheats opens the cheats sheet for the game
selected in the browser.

A Japanese, Chinese or Korean console falls back to English, since the bundled
fonts cannot draw those interfaces.

In addition to the stock layout and sort choices:

- **Light** (DS Lite/DSi): four or five levels, read live at startup, never
  stored.
- **Recently played** sorting, newest first, unplayed last.

## Favorites, tracking and tags

Marks belong to the ROM file name: moving keeps them, renaming starts over. A
gold star marks the most-launched game. Launches record a count and date unless
`launchTracking` is `false`; turning it off keeps existing records.

## Saves

Saves live in `/_pico/custom/saves`, mirroring the game folder:
`/Games/nds/Some Game.nds` → `/_pico/custom/saves/Games/nds/Some Game.sav`, with
`.sav1` to `.sav7` for extra slots.

A save that already sits next to its ROM is imported into the manager the first
time its folder is listed, or before launch if the folder was never opened, so
existing saves are used instead of starting fresh.

The next-to-ROM copies are backups. At startup and before a launch the launcher
mirrors the manager save next to the ROM; if a save is missing from
`/_pico/custom/saves`, its local copy is deleted at the next sync. Games start from the
manager file, so the manager is authoritative.

Pressing A on a DS game starts it on its active `.sav`. In the saves manager
(ROM Manager → Saves, or Library → Saves for the highlighted game), choose a
slot to make it the active `.sav`; the game's other saves get `.off`. Choosing
an empty slot turns them all off so the next launch starts a fresh save.

## Random, screenshots, music, DSi-only

- **Random:** SELECT + A picks from the current folder after filters; SELECT
  alone does nothing.
- **Screenshots:** press START; writes `shotNNN_bot.bmp` and `shotNNN_top.bmp`
  to `/_pico/custom/screenshots`, except while the theme selector is open. Browse them
  from **Library → Screenshots** or the raw viewer process: the top screen shows
  the selected image.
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
their defaults; `tags.json` is kept.

## Data

kefoPico-only files live under `/_pico/custom/`: favorites, completed marks,
launch records and save-slot metadata in `tags.json`, plus `screenshots/`.
The save manager is `/_pico/custom/saves/`. See the [technical reference](TECH.md#game-data).
