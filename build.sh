#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")"

git submodule update --init

# Intermediates from the old top-level layout.
rm -rf build/arm7 build/arm9 build/arm7.elf build/arm7.map build/arm9.elf build/arm9.map

# Build with the toolchain version the project targets.
docker run --rm -v "$PWD":/work -w /work skylyrac/blocksds:slim-v1.16.0 make -f build-system/Makefile

# Package the release: LAUNCHER.nds, plus _pico/ when the tree has one.
# Object files live in build/cache/, next to it.
rm -rf build/Pico_Launcher build/Pico_Launcher.zip
mkdir build/Pico_Launcher
cp build/cache/LAUNCHER.nds build/Pico_Launcher/
if [ -d _pico ]; then cp -r _pico build/Pico_Launcher/; fi
(cd build/Pico_Launcher && zip -r ../Pico_Launcher.zip .)
rm -rf build/Pico_Launcher

echo "Built build/Pico_Launcher.zip"
