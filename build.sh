#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

git submodule update --init

# Build with the toolchain version CI uses.
docker run --rm -v "$PWD":/work -w /work skylyrac/blocksds:slim-v1.16.0 make

# Package the same layout CI releases: LAUNCHER.nds and _pico/ at the root.
rm -rf Pico_Launcher Pico_Launcher.zip
mkdir Pico_Launcher
cp -r _pico LAUNCHER.nds Pico_Launcher/
(cd Pico_Launcher && zip -r ../Pico_Launcher.zip .)
rm -rf Pico_Launcher

echo "Built LAUNCHER.nds and Pico_Launcher.zip"
