# Contributing

Thanks for your interest! kefoPico welcomes bug reports, feature ideas and pull requests.

## Before writing code

- **Bugs**: open an issue with what you did, what you expected, what happened, and your console model (DS / DS Lite / DSi). A photo of the screen helps.
- **Features**: open an issue first so we can talk about the design before you invest time. Small quality-of-life features in the spirit of the existing ones are the best fit.

## Building

See [Building from source](README.md#building-from-source). The build must finish
without new warnings.

## Pull requests

- One change per PR, each from its own branch. A PR that bundles several features, or is too big to review in one sitting, is asked to be split before it is reviewed. Small PRs get reviewed fast.
- **Test on real hardware** before opening the PR and say in the description which console model you tested on. Emulators do not model the DSpico, the SD timing, or the power management hardware.
- Match the style of the surrounding code (4-space indent, braces on their own line, member fields prefixed `_`). Comments explain *why*, not *what*.
- Update the docs your change touches: [docs/USER.md](docs/USER.md) for user-facing behavior, [docs/TECH.md](docs/TECH.md) for formats and internals. Leave the version number and the release history in [docs/FORK.md](docs/FORK.md) alone; they are written when a release is made.
- Don't commit build artifacts; everything the build writes goes to the ignored `build/` folder.

## Things to know about this codebase

- The ARM9 does everything (UI, filesystem, decoding); the ARM7 is a minimal servant (touch, SD sectors, RTC, power chip). Keep it that way, and keep all ARM7 SPI access on its main thread: the bus is shared with the touch screen.
- `gamedata.json` is read by external tools ([PicoDex](https://github.com/rasalopa/picodex)). Changing its format needs a matching change there; unknown keys are dropped on save, so additions must be coordinated.
- Launching a game is a cold restart: no launcher state survives except what is written to the SD card.
- `docs/USER.md` and `docs/TECH.md` document user behavior and formats in detail. `docs/FORK.md` lists what differs from Pico Launcher Enhanced.

## License

By contributing you agree that your code is released under the same license as the project (see [LICENSE.txt](LICENSE.txt)).
