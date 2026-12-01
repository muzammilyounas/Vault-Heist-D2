#!/bin/bash
# DEV-ONLY: builds the game WITH the test driver (-DVH_DEV) and plays a script in the real window (see src/gui/DevScript.h for the commands).
#   bash tools/dev/run_script.sh tools/dev/scripts/smoke.txt
# Work folder (own savegame, screenshots in $WORK/shots):  WORK=/some/folder bash tools/dev/run_script.sh script.txt     default: /tmp/VaultHeistDev
# The normal game (./run.sh) is built WITHOUT -DVH_DEV and contains none of this.
cd "$(dirname "$0")/../.." || exit 1
REPO="$PWD"; WORK="${WORK:-/tmp/VaultHeistDev}"
SCRIPT="$(cd "$(dirname "$1")" && pwd)/$(basename "$1")"
mkdir -p "$WORK/shots"; ln -sfn "$REPO/assets" "$WORK/assets"; ln -sfn "$REPO/levels" "$WORK/levels"
[ "$RESET" != "0" ] && rm -f "$WORK/savegame.txt"
AUDIO=""; ls "$HOME/SFML/lib" 2>/dev/null | grep -q sfml-audio && AUDIO="-DVH_AUDIO -lsfml-audio"
clang++ -std=c++17 -O1 -Wno-deprecated-declarations -DVH_DEV $AUDIO src/model/*.cpp src/game/*.cpp src/gui/*.cpp src/main.cpp \
  -I "$HOME/SFML/include" -L "$HOME/SFML/lib" -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,"$HOME/SFML/lib" -o "$WORK/VaultHeistDev" || { echo "BUILD FAILED"; exit 1; }
cd "$WORK" && ./VaultHeistDev --script "$SCRIPT"
