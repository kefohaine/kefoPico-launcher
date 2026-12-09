# Using kefoPico

This page covers the controls, the sheets and the settings. Data formats, theme
files and customization are in the [technical reference](TECH.md).

## Browsing

When kefoPico starts you are in the file browser. Browse the SD card to launch
homebrew and games.

| Input | Action |
|---|---|
| D-pad | Move the selector |
| A | Open a folder, launch a game, or confirm in a sheet |
| B | Go to the parent folder, or close a panel |
| L / R | Jump to the previous or next initial in a folder sorted by name; page in lists |
| Y | Open the cheats panel for the highlighted game |
| X (short press) | Toggle favorite for the highlighted game |
| X (hold ~half a second) | Toggle completed for the highlighted game |
| A on a DS game with extra saves | Pick the save to start |
| SELECT + A | Launch a random game from the current folder |
| START (hold ~half a second) | Save a screenshot of both screens |
| Filters button (app bar, funnel) | Open the filters sheet |
| Library button (app bar) | Open the library sheet |
| Gear button (app bar) | Open preferences |
| Info button (app bar) | Open the about sheet |

Touch input is also supported. The back arrow on the top left of the bottom
screen goes up to the parent folder.

## App bar and sheets

The app bar has back and four buttons: **Filters**, **Library**, **Preferences**
and **Info**.

The **Filters** sheet is a list:

- **Favorites** — All or Only.
- **Completed** — All, Hidden (leaves completed games out) or Only.
- **Played** — All, Hidden (leaves played games out) or Only.
- **New save** — only for a DS game. Names the free save slot it would use and
  starts the game on it. Faded when all nine slots are taken.

The three filters combine (for example Favorites Only with Completed Only keeps
only games that are both) and apply per folder, folders always staying visible.
They are applied when the sheet closes with B or a tap outside it.

**Library** shows four figures — games **in storage** on the whole SD card,
played, favorites and completed — over a scrollable list of every game found
from the card root, subfolders included. Each row shows the game's name with a
heart when it is a favorite, a check when it is completed and a clock when it
has been played.

**Preferences** holds the layout, the sorting mode and the brightness row. The
sorting mode can also be **Recently played**, which orders the games in the
folder from the most recently played to the oldest, with never-played games at
the end; folders stay first and are sorted by name.

The **Info** sheet has the upstream credits, kefoPico's version and commit, the
repository the build came from, and a cheat sheet of the controls that have no
button of their own. Up and down scroll it; B closes it.

## Favorites and completed games

Press X on a highlighted game to mark it as a favorite; press X again to unmark
it. Hold X for about half a second to mark it completed, and hold again to
unmark. A heart and/or a green check show on the top screen. A gold star marks
the most launched game.

These marks belong to the ROM **file**: moving it to another folder keeps them,
renaming it starts over, and a second copy of the same game is marked
separately. See [Data storage](#data-storage).

## Jumping by initial

In a folder sorted by name, R moves to the first game of the next initial, and L
moves to the top of the current initial and then to the previous one. The letter
you land on shows briefly at the bottom of the touch screen. Folders and games
are stepped separately, since folders are always listed first. L and R keep
paging in the cheats list.

## Random game

Hold SELECT and press A to launch a random game from the folder you are viewing.
With a filter on, it picks among the games the filter leaves. SELECT alone does
nothing, so the DSi brightness shortcut (SELECT + volume) stays free.

## Screenshots

Hold START for about half a second to save both screens to `/_pico/screenshots`
as BMP files. Each press writes `shotNNN_bot.bmp` and `shotNNN_top.bmp` that
share a number. A message confirms the write when it finishes, or says it could
not save. The shortcut works in the browser and in every panel over it; it does
not work in the theme selector. The screen flashes while the picture is taken.

## Launch tracking

Every launch records the launch count and the last-played date for that ROM
file, unless `"launchTracking": false` is set in `settings.json`. The recently
library sheet and the most-launched star use those records.
Turning tracking off stops new records; what was recorded before stays visible.
Favorites and completed marks keep working.

## Save slots

A DS game can have up to nine extra saves, `<game name>.sav1` to
`<game name>.sav9`, the names TWiLight Menu++ gives them. Pressing A on a game
that has any opens a sheet:

- **Main save** (`<game name>.sav`) is always listed.
- Each extra save is listed with the day and month it was last started, and the
  name PicoDex gave it, when it has one.
- **+ New save** appears while one of the nine names is free and uses the lowest
  free one.

A or a tap starts the game on that save; B closes the sheet. The sheet opens on
the save the game was started on last time. SELECT + A opens it too when the
random pick has extra saves. A game without extra saves starts right away; use
**New save** in the filters sheet to give it its first one.

When a save path would be too long, the launcher refuses with `Name too long for
Save N` or `Folder path too long` rather than starting on the wrong save.

## Per-folder music

Place a `bgm.bcstm` file directly inside a folder to give it its own background
music. It uses the DSP-ADPCM `.bcstm` format and supports looping. The music
starts when you enter the folder and switches back to the theme music when you
leave. Subfolders do not inherit it.

## Preferences

The gear button opens the preferences sheet:

- Display mode and sort order.
- **Light** (DS Lite and DSi only): four backlight levels on a DS Lite, five on
  a DSi. The level is read from the console each time kefoPico starts, and
  picking one applies it immediately; kefoPico does not store it in
  `settings.json` (a DSi keeps it as its own system brightness). The row is not
  shown on other consoles.
- Hide empty folders: hides folders with nothing playable inside, including
  folders that only contain other empty folders. Folders starting with `_` are
  always kept.

## DSi-only games on a DS

On a DS or DS Lite, a game made for the DSi only cannot run. kefoPico checks the
game header when you press A and, if the game is DSi-only, stays where it is and
shows `Needs a DSi or 3DS`. DSiWare counts as DSi-only; homebrew is left alone.
On a DSi or 3DS nothing changes.

## Cheats

kefoPico reads cheats from `/_pico/usrcheat.dat`. Highlight a game and press Y to
open the panel. D-pad up/down scrolls, L and R page, A toggles a cheat or opens a
category, B goes up or closes at the root, Y closes, and X turns every cheat off.
The list wraps around at both ends.

## File associations

Files with other extensions can be opened by a DS application. Add them to
`settings.json`:

```json
"fileAssociations": {
  "gba": { "appPath": "/myGbaApp.nds" },
  "xyz": { "appPath": "/path/to/xyz/app.nds" }
}
```

The file path is passed via argv. A file opened through a file association
counts as a game: it can be marked favorite/completed, picked at random and
counted in the library. Supported emulator runs keep their own save
location. These extensions are never games: `txt`, `bmp`, `png`, `jpg`, `jpeg`,
`gif`, `dpg`, `avi`, `mp3`, `ogg`, `wav`, `mod`, `xm`, `mid` and `nsf`.

## Settings

Settings live in `/_pico/settings.json` and can be edited with any text editor.

If you use the official Pico Launcher for a while, it rewrites `settings.json`
with only the keys it knows, so `romBrowserHideEmptyFolders`, `saveLocation` and
`launchTracking` return to their defaults when you come back. Favorites and
stats in `gamedata.json` are kept. If you use
`"saveLocation": "saves"`, set it again before launching a game.

| Key | Meaning |
|---|---|
| `language` | Display language. Only `english` is supported. |
| `romBrowserLayout` | Display mode. Also set in preferences. |
| `romBrowserSortMode` | `NameAscending`, `NameDescending` or `RecentlyPlayed`. |
| `romBrowserHideEmptyFolders` | Hide folders with nothing playable inside. |
| `saveLocation` | `rom` keeps DS saves next to the game; `saves` puts them in a `saves` folder inside the game's folder, the TWiLight Menu++ layout. Applies to DS games only. |
| `launchTracking` | `false` stops recording launch counts and last-played dates. |
| `theme` | Folder name of the theme to use. |
| `lastUsedFilePath` | Last launched file, used to select it on the next boot. Managed by the launcher. |
| `fileAssociations` | See above. |

### Saves folder

With `"saveLocation": "saves"`, the first launch of a DS game moves a save still
next to it into the game's `saves/` folder (moved, not copied). If the folder
already has a save for that game, that one is used and the one next to the game
is left alone. Switching back to `rom` does not move saves back. While `saves` is
on, folders named `saves` are hidden from the browser.

## Data storage

Favorites, completed marks, launch counts, last-played dates and save slots are
stored in `/_pico/gamedata.json`, one entry per ROM file named after that file. The format, its limits and the rules for external tools
are in the [technical reference](TECH.md#game-data).
