#!/bin/bash
# Compile le plugin Audio Unit, le signe pour ce Mac et l'installe pour Logic :  plugin/build.sh
set -euo pipefail
cd "$(dirname "$0")"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j "$(( $(sysctl -n hw.ncpu) - 2 ))"
AU="build/SeekerGP5_artefacts/Release/AU/Seeker GP5.component"
DEST="$HOME/Library/Audio/Plug-Ins/Components/Seeker GP5.component"
codesign --force --sign - "$AU"
rm -rf "$DEST"                                   # seulement notre plugin, pour ne rien garder d'une ancienne version
ditto "$AU" "$DEST"
codesign --verify --strict "$DEST"
echo "Installé : $DEST (redémarrer Logic s'il est ouvert)"
