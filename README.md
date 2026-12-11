# kefoPico

A lightweight Nintendo DS game launcher, forked from
[Pico Launcher](https://github.com/LNH-team/pico-launcher).

- ROM browser with filters, sorting, covers and per-game stats
- Favorites, completed marks and launch tracking
- One save per game, mirrored to `/_pico/custom/saves`
- Random launch on SELECT
- Generated menu sounds, per-folder music, brightness control
- Themes, cheats and file associations

## Build

Requires Docker.

```sh
./build.sh
```

Output: `build/Pico_Launcher.zip` (contains `LAUNCHER.nds`).

## Install

Copy `LAUNCHER.nds` to the SD card root as `_picoboot.nds`, keeping the
existing `_pico` folder.

## Docs

- [User guide](docs/USER.md)
- [Technical reference](docs/TECH.md)
- [Save sync matrix](docs/SAVE_SYNC_MATRIX.html)
- [Fork notes](docs/FORK.md)

## License

Zlib. See `LICENSE` and `builder/LICENSE.txt`.
