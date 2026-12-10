# kefoPico

A small, lightweight Nintendo DS game launcher, forked from
[Pico Launcher](https://github.com/LNH-team/pico-launcher).

- App-bar filter, library and about sheets; Library shows the most played game and opens Screenshots; Y opens a ROM manager
- Favorites, completed marks and launch tracking
- Save slots using next-to-ROM saves, mirrored under `/_pico/custom/saves`
- Random launch, screenshots, per-folder music and DSi/DS Lite brightness
- Themes, covers, cheats and file associations from Pico Launcher

## Build

Requires Docker. From the repository root:

```sh
./build.sh
```

Output: `build/Pico_Launcher.zip`, containing `LAUNCHER.nds`.

## Install

Copy `LAUNCHER.nds` to the SD card root as `_picoboot.nds`, keeping your
existing `_pico` folder.

## Docs

- [User guide](docs/USER.md) — changes from stock Pico Launcher
- [Technical reference](docs/TECH.md) — formats, themes and build
- [Fork notes](docs/FORK.md) — what differs from Pico Launcher Enhanced

## License

Zlib, see `LICENSE`. Third-party licenses sit next to their sources and in
`builder/LICENSE.txt`.
