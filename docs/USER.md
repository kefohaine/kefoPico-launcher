# Using kefoPico

kefoPico is based on [Pico Launcher](https://github.com/LNH-team/pico-launcher).
This page lists only what kefoPico adds or changes. Everything else — browsing,
the display modes, themes, covers, cheats, file associations and the basic
controls — works as in the
[original usage guide](https://github.com/LNH-team/pico-launcher/blob/develop/docs/Usage.md).

## App bar

The original app bar has Back and the gear. kefoPico's app bar is:

**Back · Filters · Library · Preferences (gear) · Info**

The gear still opens the display and sort settings, now inside Preferences. The
other three buttons are new.

## Changed controls

| Input | Action |
|---|---|
| X (short press) | Toggle favorite for the highlighted game. |
| X (hold about half a second) | Toggle completed. |
| A on a DS game with extra saves | Open the save picker instead of starting the game. |
| SELECT + A | Launch a random game from the current folder. |
| START (hold about half a second) | Save a screenshot of both screens. |
| L / R | In a folder sorted by name, jump to the previous or next initial. They still page long lists and the cheats panel. |

## Filters (new)

The **Filters** sheet is a list:

- **Favorites** — All or Only.
- **Completed** — All, Hidden (leaves completed games out) or Only.
- **Played** — All, Hidden (leaves played games out) or Only.
- **New save** — only for a DS game. Names the free save slot it would use and
  starts the game on it. Faded when all nine slots are taken.

The three filters combine (for example Favorites Only with Completed Only keeps
only games that are both) and apply per folder, with folders always staying
visible. They are applied when the sheet closes with B or a tap outside it.

## Library (new)

**Library** shows four figures — games **in storage** on the whole SD card,
played, favorites and completed — over a scrollable list of every game found
from the card root, subfolders included. Each row shows the game's name with a
heart when it is a favorite, a check when it is completed and a clock when it
has been played.

## Info (new)

The **Info** sheet shows the upstream credits, kefoPico's version and commit,
the repository the build came from, the kefoPico icon and a cheat sheet of the
controls that have no button of their own. Up and down scroll it; B closes it.

## Preferences additions

Preferences keeps the original layout and sorting choices, and adds:

- **Light** (DS Lite and DSi only): four backlight levels on a DS Lite, five on
  a DSi. The level is read from the console each time kefoPico starts, and
  picking one applies it immediately; kefoPico does not store it in
  `settings.json` (a DSi keeps it as its own system brightness). The row is not
  shown on other consoles.
- **Recently played** sorting, which orders games from the most recently played
  to the oldest, with never-played games at the end. Folders stay first and are
  sorted by name.
- **Hide empty folders**: hides folders with nothing playable inside, including
  folders that only contain other empty folders. Folders starting with `_` are
  always kept.

## Favorites and completed marks (new)

Press X on a highlighted game to mark it as a favorite; press X again to unmark
it. Hold X for about half a second to mark it completed, and hold again to
unmark. A heart and/or a green check show on the top screen. A gold star marks
the most launched game.

These marks belong to the ROM **file**: moving it to another folder keeps them,
renaming it starts over, and a second copy of the same game is marked
separately. See [Data storage](#data-storage).

## Launch tracking (new)

Every launch records the launch count and the last-played date for that ROM
file, unless `"launchTracking": false` is set in `settings.json`. The library
sheet and the most-launched star use those records. Turning tracking off stops
new records; what was recorded before stays visible. Favorites and completed
marks keep working.

## Save slots (new)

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

## Random game (new)

Hold SELECT and press A to launch a random game from the folder you are viewing.
With a filter on, it picks among the games the filter leaves. SELECT alone does
nothing, so the DSi brightness shortcut (SELECT + volume) stays free.

## Screenshots (new)

Hold START for about half a second to save both screens to `/_pico/screenshots`
as BMP files. Each press writes `shotNNN_bot.bmp` and `shotNNN_top.bmp` that
share a number. A message confirms the write when it finishes, or says it could
not save. The shortcut works in the browser and in every panel over it; it does
not work in the theme selector. The screen flashes while the picture is taken.

## Jumping by initial (changed)

In a folder sorted by name, R moves to the first game of the next initial, and L
moves to the top of the current initial and then to the previous one. The letter
you land on shows briefly at the bottom of the touch screen. Folders and games
are stepped separately, since folders are always listed first. L and R keep
paging in the cheats list.

## Automatic theme previews (new)

A theme without `preview.bin` still gets a preview in the theme selector: a
custom theme uses its `topbg.bin`, and if neither file exists kefoPico paints a
preview from the theme's primary color, lighter or darker according to
`darkTheme`. Nothing is written to the SD card, and `icon.bmp` is not
generated.

## Per-folder music (new)

Place a `bgm.bcstm` file directly inside a folder to give it its own background
music. It uses the DSP-ADPCM `.bcstm` format and supports looping. The music
starts when you enter the folder and switches back to the theme music when you
leave. Subfolders do not inherit it.

## DSi-only games on a DS (new)

On a DS or DS Lite, a game made for the DSi only cannot run. kefoPico checks the
game header when you press A and, if the game is DSi-only, stays where it is and
shows `Needs a DSi or 3DS`. DSiWare counts as DSi-only; homebrew is left alone.
On a DSi or 3DS nothing changes.

## Settings added

The stock keys still apply. kefoPico adds or extends:

| Key | Meaning |
|---|---|
| `romBrowserSortMode` | Now also accepts `RecentlyPlayed`. |
| `romBrowserHideEmptyFolders` | Hide folders with nothing playable inside. |
| `saveLocation` | `rom` keeps DS saves next to the game; `saves` puts them in a `saves` folder inside the game's folder, the TWiLight Menu++ layout. Applies to DS games only. |
| `launchTracking` | `false` stops recording launch counts and last-played dates. |

A file opened through `fileAssociations` now also counts as a game: it can be
marked favorite/completed and is listed in the library.

If you use the original Pico Launcher for a while, it rewrites `settings.json`
with only the keys it knows, so these new keys return to their defaults when you
come back. `gamedata.json` is kept. When using `"saveLocation": "saves"`, set it
again before launching a game.

### Saves folder

With `"saveLocation": "saves"`, the first launch of a DS game moves a save still
next to it into the game's `saves/` folder (moved, not copied). If the folder
already has a save for that game, that one is used and the one next to the game
is left alone. Switching back to `rom` does not move saves back. While `saves` is
on, folders named `saves` are hidden from the browser.

## Data storage (new)

Favorites, completed marks, launch counts, last-played dates and save slots are
stored in `/_pico/gamedata.json`, one entry per ROM file named after that file.
The format, its limits and the rules for external tools are in the
[technical reference](TECH.md#game-data).
