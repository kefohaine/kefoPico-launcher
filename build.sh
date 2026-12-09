#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

git submodule update --init

# Build with the toolchain version the project targets.
docker run --rm -v "$PWD":/work -w /work skylyrac/blocksds:slim-v1.16.0 make

mkdir -p build
mv -f LAUNCHER.nds build/LAUNCHER.nds

# Package the release layout: LAUNCHER.nds and _pico/ at the archive root.
rm -rf build/Pico_Launcher build/Pico_Launcher.zip
mkdir build/Pico_Launcher
cp -r _pico build/LAUNCHER.nds build/Pico_Launcher/
(cd build/Pico_Launcher && zip -r ../Pico_Launcher.zip .)
rm -rf build/Pico_Launcher
rm -f build/LAUNCHER.nds

echo "Built build/Pico_Launcher.zip"
