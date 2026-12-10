# Technical reference

This page documents the data formats, theme and customization files, tools and
build for kefoPico. For controls and settings, see [User guide](USER.md).

## Project layout

kefoPico is a Nintendo DS homebrew ROM built with
[BlocksDS](https://blocksds.skylyrac.net/) and
[libtwl](https://github.com/Gericom/libtwl).

- `src/arm9/source` — the launcher: UI, filesystem, decoding, game data.
- `src/arm7/source` — a minimal servant: touch, SD sectors, RTC, power chip.
- `src/common/` — shared IPC, logging and the Pico Loader header.
- `src/arm9/gfx` — sprites and the cartridge icon (`romIcon.png`).
- `src/arm9/fonts` — bitmap fonts compiled into the launcher.
- `_pico/` — the stock SD-card folder for themes, settings and loader files;
  kefoPico does not bundle it.
- `_pico/custom/` — kefoPico-only data: `tags.json` and `screenshots/`.
- `_pico/custom/saves/` — the authoritative save manager; next-to-ROM files are backups.
- `tools/` — desktop helper scripts.
- `builder/` — the Makefiles and newlib license, invoked by `build.sh`.
- `libs/` — the libtwl submodule.
- `build/` — generated output (`build/cache/` and the release zip).

The ARM9 does everything; the ARM7 only serves it. Launching a game is a cold
restart: no launcher state survives except what is written to the SD card.

Building:

```sh
./build.sh
```

The script builds with BlocksDS v1.16.x in the
`skylyrac/blocksds:slim-v1.16.0` image and writes `build/Pico_Launcher.zip`,
containing `LAUNCHER.nds`. Object files and other intermediates go to
`build/cache/`.

## Sheet layout

Bottom sheets share their vertical rhythm through `gui/views/SheetLayout.h`.
Content starts `sheet::Padding` (16 px) below the sheet's top edge, and each
block after it starts `sheet::Spacing` (8 px) below the previous block's bottom.
Nothing is anchored to the sheet's bottom edge: a taller title or an extra line
pushes the rest of the content down with it. The same header fixes the border
inset (`Border`, 16 px), content width (224 px), title/row/menu heights and the
16 px icon and 64x32 selector sizes, so sheets use one set of measurements.

## Library scan

The library scan walks from `/` through every folder on the current drive, on
the IO thread. A file counts as a game when the browser's own classifier says so
(NDS/GBA extensions and configured file associations), except `_picoboot.nds`,
which is the launcher itself. The scan keeps a plain buffer rather than
`std::vector`/`std::shared_ptr`: those pull in libstdc++'s exception-pool
initializer, which allocates before `heap_init()` and turns the boot into a
white screen. The scan runs once at boot; the Library sheet reuses it, showing
the four counts and the most played game button, and clicking that button
navigates to the game's folder and launches it. Badges come from each entry in
`tags.json`.

## Save files

DS saves live in `/_pico/custom/saves/`, mirroring the game folder:
`/Games/nds/Some Game.nds` uses `/_pico/custom/saves/Games/nds/Some Game.sav`, with
`.sav1` to `.sav7` for extra slots. Pico Loader gets that manager path in `savePath`.

`/_pico/custom/saves/.mirror` records the mirrored paths. At startup each manager
save is copied next to its ROM; before a launch the selected save is synced too. A
path in `.mirror` whose manager file is gone has its local backup deleted at the
next sync. The manager always wins.

A next-to-ROM save that has no manager copy yet is imported when its folder is
listed, or by the launch check if it was never listed. This is how saves from
another launcher are adopted on first use.

Each game has at most eight saves: slot 0 (`<name>.sav`) and slots 1 to 7
(`<name>.sav1` to `<name>.sav7`). The saves manager shows all eight; picking one
renames it to `<name>.sav` and appends `.off` to the game's other saves, so the
launch path is always slot 0. Picking an empty slot leaves every save `.off`, so
the game starts on a fresh save.

## Game data

kefoPico stores per-game data in `/_pico/custom/tags.json`. Regular users never need
to edit it; deleting it resets all favorites and library counts.

### Example

```json
{
  "games": {
    "Some Game.nds": {
      "gameCode": "ABCE",
      "favorite": true,
      "completed": true,
      "launchCount": 12,
      "lastPlayed": "2026-07-16 21:03",
      "path": "/Games/nds/Some Game.nds",
      "saveSlot": 2,
      "saves": {
        "0": { "lastPlayed": "2026-07-02 18:15" },
        "2": { "name": "Nuzlocke", "lastPlayed": "2026-07-16 21:03" }
      }
    },
    "tetris.gb": {
      "launchCount": 2,
      "lastPlayed": "2026-07-10 18:40",
      "path": "/Games/gb/tetris.gb"
    }
  }
}
```

### The `games` object

Each key is a file name (not a path). All keys inside an entry are optional; the
launcher omits any key holding its default value.

| Key | Type | Written when | Meaning |
|---|---|---|---|
| `gameCode` | string | non-empty | Internal game code from the NDS/GBA header. Metadata only: never used to identify an entry. Written when printable ASCII and not the `####` toolchain placeholder. |
| `favorite` | bool | `true` | Marked as favorite. Absent means not a favorite. |
| `completed` | bool | `true` | Marked as completed. Absent means not completed. |
| `launchCount` | number | > 0 | How many times the game was launched. |
| `lastPlayed` | string | non-empty | `"YYYY-MM-DD HH:MM"`, 24-hour clock. Lexicographic order equals chronological order. |
| `path` | string | non-empty | Full path at the last launch. Kept for tools; the library scans the card live instead of using it. |
| `saveSlot` | number | 1 to 7 | The save the game was started on last time, `<game name>.sav<N>`. Absent means slot 0, the regular save. Values above 7 are read as 0. |
| `saves` | object | a save has a name or a date | One member per save with either, keyed `"0"` (regular save) to `"7"` (`<game name>.sav7`). `name` is the name PicoDex gave the save. `lastPlayed` is when the game was last started on that save. |

An entry whose `favorite` and `completed` are both false, whose `launchCount` is
0 and that has no `saveSlot` and no `saves` is pruned on the next write.

### Identity

**An entry belongs to one ROM file, and the file name is its identity.**
Comparison is case-insensitive.

- Two copies of the same game keep separate entries.
- A ROM hack and its base game never share data, even with the same game code.
- `gameCode` is stored as information only; it is never used to look an entry up.
- Renaming a ROM outside the launcher starts it over; the old entry stays behind
  unused.
- Moving a ROM keeps its data, but its stored `path` still points at the old
  location until the game is launched or re-marked.

### Limits

A file name can be up to 255 bytes. A longer key is skipped on load and gone at
the next save. Other values are truncated (in bytes):

- entry key: 255 bytes
- `gameCode`: 8
- `lastPlayed`: 20
- `path`: 256

A save's `name` longer than 60 bytes, or its `lastPlayed` longer than 16, is
skipped. Years in `lastPlayed` are written as `20YY`.

### Rules for external tools

- **Unknown keys are not preserved.** The launcher rewrites the whole file and
  serializes only the keys above. Do not store tool-specific data here.
- The file is pretty-printed and replaced in full on every save; entry order is
  not meaningful.
- **Saves are atomic.** The launcher writes `/_pico/custom/tags.tmp` and renames it over
  `tags.json` once complete. On the next boot a leftover `.tmp` is
  deleted when the live file exists, and promoted to the live file when it does
  not. Do not delete it blindly.
- **If the file cannot be parsed, the launcher refuses to save for that session**
  rather than overwrite data it could not read. Fix or remove the file to start
  saving again.
- Duplicate `gameCode` values are fine; entry keys must be unique.
- Parsing uses a 96 KB memory budget, about 550 fully-populated entries.

## Themes

Themes live in subfolders of `/_pico/themes`. Each has a `theme.json`:

- **type** — `material` or `custom`.
- **name**, **description**, **author**.
- **primaryColor** — `r`, `g`, `b` in 0–255.
- **darkTheme** — `true` for a dark Material palette.

```json
{
  "type": "material",
  "name": "Theme name",
  "description": "Theme description.",
  "author": "Author Name",
  "primaryColor": { "r": 149, "g": 143, "b": 237 },
  "darkTheme": true
}
```

### Material type

A pure Material Design 3 theme colored by `primaryColor`; the cover flow uses a
Material-style carousel.

### Custom type

Custom themes add their own artwork. Required files:

| Files | Size | Format | Description |
|---|---|---|---|
| `bannerListCell.bin` / `bannerListCellPltt.bin` | 256x49 (209x49 used) | A3I5 / 32-color palette | Unselected banner-list item background |
| `bannerListCellSelected.bin` / `bannerListCellSelectedPltt.bin` | 256x49 (209x49 used) | A3I5 / 32-color palette | Selected banner-list item background |
| `bottombg.bin` | 256x192 | 15 bpp bitmap | Bottom screen background |
| `gridcell.bin` / `gridcellPltt.bin` | 64x48 (48x48 used) | A3I5 / 32-color palette | Unselected grid item background |
| `gridcellSelected.bin` / `gridcellSelectedPltt.bin` | 64x48 (48x48 used) | A3I5 / 32-color palette | Selected grid item background |
| `scrim.bin` / `scrimPltt.bin` | 8x42 | A5I3 / 8-color palette | Toolbar background |
| `topbg.bin` | 256x192 | 15 bpp bitmap | Top screen background |

These can be made with, for example,
[NitroPaint](https://github.com/Garhoogin/NitroPaint). The top background should
include a box for the selected item's banner text and icon.

Custom themes additionally support:

- `topIcon`, `topBannerTextLine0`–`2`, `topFileNameText`, `topCover`,
  `gridIcon`, `bannerListIcon`, `bannerListTextLine0`–`2` — positions, widths,
  text and blend colors.
- `topLaunchInfo` — where the star/heart/check markers go. Left out, they sit
  above `topIcon`; set `position` for a pill, or `hidden: true` to remove them.

Blend colors fake translucency and should approximate the background color.

### Background music

All themes support DSP-ADPCM `.bcstm` files in a `bgm` folder inside the theme
folder. Looping is supported; with several files one is chosen at random each
boot.

### Appearance icon and preview

- `icon.bmp` — 32×32, 4 bpp (16 colors), uncompressed BMP; the first palette
  color is transparent.
- `topbg.bin` — 256×192, 15 bpp bitmap used as the top-screen preview. When it
  is missing, a preview is generated from the theme's primary color directly in
  memory; no file is written.

The Appearance selector is its own process. It lists the themes on the bottom
screen and previews the selected one on the top screen. Choosing a theme saves
it and restarts the launcher, so the normal boot path reloads it. The selector
itself is always drawn as a Material theme using your theme's primary color and
dark setting, so the list stays readable.

### Night backgrounds

Custom themes can provide `topbg_night.bin` and/or `bottombg_night.bin` next to
the day versions (same 256×192, 15 bpp format). Between 20:00 and 6:59 the night
variants are used when present. The time is checked at startup.
`tools/make_night_bg.py` generates them.

## Customization

Icons, banners and covers follow one structure: NDS/GBA files by game code, user
files by filename, and folder-level overrides.

### Icons

32×32, 4 bpp (up to 16 colors), uncompressed `.bmp`; the first palette color is
transparent.

- `/_pico/icons/nds/<gamecode>.bmp` and `/_pico/icons/gba/<gamecode>.bmp`
- `/_pico/icons/user/<filename>.bmp` (e.g. `myGame.gba.bmp`)
- `icon.bmp` inside a folder

Priority: user icon > game-code icon > internal banner > theme default. Folder
icons are independent: `banner.bnr` > `icon.bmp` > theme default.

### Banners

Standard Nintendo DS(i) banner files, including animated DSi-style icons.

- `/_pico/banners/nds/<gamecode>.bnr` and `/_pico/banners/gba/<gamecode>.bnr`
- `/_pico/banners/user/<filename>.bnr`
- `banner.bnr` inside a folder (gives the folder a custom icon and displayed
  name)

Priority: user banner > game-code banner > built-in banner. Only the `.bnr`
extension is read; rename a `.bin` banner to `.bnr` to use it.

### Covers

8 bpp (up to 256 colors), uncompressed `.bmp`, 128×96; only the top-left 106×96
is visible, the rest is padding.

- `/_pico/covers/nds/<gamecode>.bmp` and `/_pico/covers/gba/<gamecode>.bmp`
- `/_pico/covers/user/<filename>.bmp`
- `cover.bmp` inside a folder

Priority: user cover > game-code cover > generic placeholder.

## Tools

`tools/` contains PC helper scripts. They need Python 3; all except
`make_night_bg.py` also need [Pillow](https://pypi.org/project/pillow/)
(`pip install pillow`). Run them from the repository root.

| Script | Purpose |
|---|---|
| `png2icon.py <in> [out]` | Build the cartridge banner icon (`GAME_ICON`), 32×32 with at most 15 colors plus alpha |
| `png2iconbmp.py <in> <out>` | Convert an image to a custom icon (32×32, 4 bpp BMP) |
| `img2cover.py <in> <out>` | Convert an image to a cover (128×96, 8 bpp BMP) |
| `fetch_covers_gba.py [SD] [--dry-run]` | Download missing GBA covers into `_pico/covers/gba/` |
| `fetch_covers.py <systems...> [--sd SD] [--dry-run]` | Download missing covers by file name into `_pico/covers/user/` |
| `make_banner.py --from-nds ROM "Title" out.bnr` | Build a folder `banner.bnr` from a ROM or image |
| `make_night_bg.py "<theme folder>"` | Generate a theme's night backgrounds |

## For AI agents

- Work on the **`debug`** branch. Do not commit feature work to `enhanced`.
- **Never push to `enhanced` without explicit manual approval** from the maintainer.
- When approved, push `enhanced` as **one squashed commit** containing the whole change — never the debug branch's individual commits or a merge commit.
- **Never run `./build.sh` without explicit manual approval.** It is the only build/compile path.
- Commit one feature at a time, and verify it by capturing the emulator window before moving on — an all-white frame is a failure, not a pass.
- Leave no debugger breakpoints, boot markers or temporary screenshot code behind.
