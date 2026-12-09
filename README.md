# kefoPico

A lightweight, minimalist game launcher for the Nintendo DS family, built from
[Pico Launcher](https://github.com/LNH-team/pico-launcher) by the LNH team and
[Pico Launcher Enhanced](https://github.com/rasalopa/pico-launcher-enhanced) by
rasalopa.

Repository: [kefohaine/kefoPico-launcher](https://github.com/kefohaine/kefoPico-launcher)

kefoPico keeps the parts that make the browser pleasant to use — app bar buttons
instead of hidden actions, favorites, recently played sorting and a library —
while staying small and running on the official Pico Loader. It is compatible with
stock SD cards and is a drop-in `_picoboot.nds` replacement.

## Features

Everything Pico Launcher offers (display modes, custom icons, banners and covers
for games *and* folders, themes, cheats, file associations; see the
[User guide](docs/USER.md) and [technical reference](docs/TECH.md)), plus:

- **App bar buttons** for filters, library, preferences and info
- **About sheet** with credits, the exact build and the controls cheat sheet
- **Jump by initial** with L and R
- **Random game launch** with SELECT + A
- **Favorites and completed marks**, with favorites, completed and played filters
- **Recently played sorting**
- **Library sheet** listing every game on the card, with badges
- **Per-game launch tracking**
- **Save slots** for DS games
- **Screenshots**
- **A saves folder**, shared with TWiLight Menu++
- **Brightness control** on DS Lite and DSi
- **Hide empty folders**
- **Cheats list that wraps and clears at once**
- **Game markers** on the top screen
- **Per-folder background music**
- **Time-of-day theme backgrounds**
- **Per-file game data**

## Installation

1. Download `Pico_Launcher.zip` from the [latest release](../../releases/latest).
2. Take `LAUNCHER.nds` out of it, rename it to `_picoboot.nds` and place it in
   the root of your SD card, replacing the existing one.

No other changes to your SD card are needed: themes, covers and the `_pico`
folder from a stock setup keep working as-is.

> [!NOTE]
> The official Pico Loader files (`aplist.bin`, `patchlist.bin`, `savelist.bin`,
> `picoLoader7.bin` and `picoLoader9.bin`) must be present in `/_pico`.

On another flashcart, such as an R4 or a DSTT, the steps are the same when the
card starts `_picoboot.nds` from the root, as the DSTT setup from
flashcarts.net does. Keep the Pico Loader files made for that card in `/_pico`.

## Building from source

The build is tested with [BlocksDS](https://blocksds.skylyrac.net/docs/setup/)
v1.16.x, the version CI uses. With it installed (WSL, MSYS2 or Linux):

```sh
git submodule update --init
make
```

Or build with Docker, without installing BlocksDS locally:

```sh
docker run --rm -v "$PWD":/work -w /work skylyrac/blocksds:slim-v1.16.0 make
```

The launcher is written to the repository root as `LAUNCHER.nds`.

## Documentation

- [User guide](docs/USER.md) — controls, sheets, settings and save locations
- [Technical reference](docs/TECH.md) — data formats, themes, customization,
  build and tools
- [Fork notes](docs/FORK.md) — what kefoPico changes from Pico Launcher Enhanced

## Contributing

Bug reports, ideas and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

Icons by [icons8](https://icons8.com/).

This project is licensed under the Zlib license. See `LICENSE.txt`. Additional
licenses may apply; see the `licenses/` directory.

## Credits

Pico Launcher, by the LNH team:

- [@Gericom](https://github.com/Gericom)
- [@XLuma](https://github.com/XLuma)
- [@Dartz150](https://github.com/Dartz150)
- [@lifehackerhansol](https://github.com/lifehackerhansol)

Pico Launcher Enhanced, by [@rasalopa](https://github.com/rasalopa), with
contributions from [@marlooonxdd](https://github.com/marlooonxdd),
[@BigBrainAFK](https://github.com/BigBrainAFK),
[@cgimenes](https://github.com/cgimenes) and
[@Smealm](https://github.com/Smealm), is the base kefoPico is built from.

kefoPico is maintained by [@kefohaine](https://github.com/kefohaine).
