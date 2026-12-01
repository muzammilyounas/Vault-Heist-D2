#!/bin/bash
# DEV-ONLY: plays the recording showcase (tools/dev/scripts/showcase/showcase_full.txt) in ONE window, in real time (60 fps).
#   bash tools/dev/run_showcase.sh
# WORK (default /tmp/VaultHeistShowcase) holds the savegame, the dev build and the log (showcase.log).  The save is deleted first: the run
# always starts as a brand-new player.
# COUNTDOWN=10  seconds counted down (printed) before the window opens, so the screen recording can be started   (0 = start at once)
# SCRIPT=showcase_clip.txt   play the short clip (about 3.5 min) instead of showcase_full.txt (about 14 min)
# NOBUILD=1     skip compiling when $WORK/VaultHeistDev already exists
# FPS0=1        run unthrottled to CHECK the script quickly (about 3 minutes, not for recording)
cd "$(dirname "$0")/../.." || exit 1
REPO="$PWD"; WORK="${WORK:-/tmp/VaultHeistShowcase}"
mkdir -p "$WORK/shots"; ln -sfn "$REPO/assets" "$WORK/assets"; ln -sfn "$REPO/levels" "$WORK/levels"
if [ "$NOBUILD" != "1" ] || [ ! -x "$WORK/VaultHeistDev" ]; then
  AUDIO=""; ls "$HOME/SFML/lib" 2>/dev/null | grep -q sfml-audio && AUDIO="-DVH_AUDIO -lsfml-audio"
  clang++ -std=c++17 -O1 -Wno-deprecated-declarations -DVH_DEV $AUDIO src/model/*.cpp src/game/*.cpp src/gui/*.cpp src/main.cpp \
    -I "$HOME/SFML/include" -L "$HOME/SFML/lib" -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,"$HOME/SFML/lib" -o "$WORK/VaultHeistDev" || { echo "BUILD FAILED"; exit 1; }
fi
rm -f "$WORK/savegame.txt"
SRC="$REPO/tools/dev/scripts/showcase/${SCRIPT:-showcase_full.txt}"; [ -f "$SRC" ] || { echo "no such script: $SRC"; exit 1; }
S="$SRC"
if [ "$FPS0" = "1" ]; then S="$WORK/current.txt"; sed 's/^fps 60$/fps 0/' "$SRC" > "$S"; fi
CD="${COUNTDOWN:-10}"
while [ "$CD" -gt 0 ]; do echo "starting in $CD ... (start the screen recording now)"; sleep 1; CD=$((CD - 1)); done
echo "##### playing (one window, real time)"; START=$(date +%s)
# every log line gets the seconds since the window opened in front of it (for caption timecodes)
T0=$SECONDS
( cd "$WORK" && ./VaultHeistDev --script "$S" 2>&1 | while IFS= read -r L; do echo "[$((SECONDS - T0))s] $L"; done ) > "$WORK/showcase.log" 2>&1; 
echo "##### took $(( $(date +%s) - START )) s"
grep -E "\[dev\] (no button|no district|no street|unknown|could not|no mission)" "$WORK/showcase.log" && echo "SOME CLICKS WENT NOWHERE (lines above)"
grep -q "=== SHOWCASE DONE" "$WORK/showcase.log" && echo "reached the end: OK" || { echo "DID NOT REACH THE END (the window was closed early or the game stopped)"; exit 1; }
