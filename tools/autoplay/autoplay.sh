#!/bin/bash
# DEV-ONLY: watchable auto-play of the whole game. The real game is started with `--autoplay script` and plays the script in its own window.
# Run it from YOUR OWN terminal.
#   bash tools/autoplay/autoplay.sh            all stages, waits for Enter between them
#   bash tools/autoplay/autoplay.sh 2          only stage 2 (Act 2)      stages: 0 intro+menu, 1-4 acts, 5 extras
#   bash tools/autoplay/autoplay.sh showcase      the ~5 minute SHOWCASE for a video (human-like cursor): 10 second countdown (start your recording), then the game plays at once
#   bash tools/autoplay/autoplay.sh fast 1     same but as fast as possible (no waiting, for checking)
#   SLOW=3 bash tools/autoplay/autoplay.sh 1   slower still (default SLOW=1: a quick human pace, about 2 moves per second)
# Progress lives in ~/VaultHeistAutoplay (your real savegame is not touched). Add "reset" as the first word to start from zero.
cd "$(dirname "$0")/../.." || exit 1
REPO="$PWD"; WORK="$HOME/VaultHeistAutoplay"
MODE=live; [ "$1" = "fast" ] && { MODE=fast; shift; }
FACTOR=${SLOW:-1}; [ "$MODE" = "fast" ] && FACTOR=1
if [ "$1" = "reset" ]; then rm -f "$WORK/savegame.txt" "$WORK/leaderboard.txt"; shift; fi
mkdir -p "$WORK/shots" "$WORK/scripts"; ln -sfn "$REPO/assets" "$WORK/assets"; ln -sfn "$REPO/levels" "$WORK/levels"
AUDIO=""; ls "$HOME/SFML/lib" 2>/dev/null | grep -q sfml-audio && AUDIO="-DVH_AUDIO -lsfml-audio"
echo "Building the game with the auto-player..."
clang++ -std=c++17 -O1 -Wno-deprecated-declarations $AUDIO -Isrc -I "$HOME/SFML/include" src/model/*.cpp src/game/*.cpp src/gui/*.cpp src/main.cpp \
  -L "$HOME/SFML/lib" -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,"$HOME/SFML/lib" -o "$WORK/VaultHeistAuto" || { echo "BUILD FAILED"; exit 1; }
if [ "$1" = "calibrate" ]; then
  printf 'live\nwait 90\nwindowinfo\nwait 30\nquit\n' > "$WORK/scripts/calibrate.txt"
  echo "Opening the game window for 3 seconds to measure where it sits on your screen..."
  ( cd "$WORK" && ./VaultHeistAuto --autoplay scripts/calibrate.txt 2>&1 | grep -E "window\]" )
  exit 0
fi
if [ "$1" = "showcase" ]; then
  python3 tools/autoplay/gen_showcase.py "$WORK" live 0 || exit 1
  rm -f "$WORK/leaderboard.txt"
  echo; echo "=== SHOWCASE (about 5 minutes). Start the screen recording now. The game opens after the countdown and plays at once. Ctrl+C stops it. ==="
  for i in 10 9 8 7 6 5 4 3 2 1; do printf "%s " "$i"; sleep 1; done; echo
  echo "Playing... (a line like [mark] MENU appears at every part, so you can see it is moving)"
  ( cd "$WORK" && ./VaultHeistAuto --autoplay scripts/showcase.txt 2>&1 | grep -vE "AL lib|keyboard without" )
  echo "Showcase finished."
  exit 0
fi
# No argument = EVERYTHING in one run, non-stop: stages 0-5 back to back in a single game window (no Enter needed).
# "bash tools/autoplay/autoplay.sh 2" runs only that stage; PAUSE=1 adds an Enter prompt between stages (only when stages are listed).
if [ -z "$*" ]; then
  NAME=$(python3 tools/autoplay/gen_stage.py all "$MODE" "$WORK" "$FACTOR") || exit 1
  echo; echo "=== Full run (stages 0-5, non-stop, $MODE). Ctrl+C stops it. ==="
  ( cd "$WORK" && ./VaultHeistAuto --autoplay "scripts/$NAME.txt" 2>&1 | grep -vE "AL lib|keyboard without" )
  echo "Finished. Screenshots are in $WORK/shots"
  exit 0
fi
STAGES="$*"
NAMES=("Intro, menu, cheat list, settings" "Act 1 - The Blueprint Wing" "Act 2 - The Sorted Wing" "Act 3 - The Architect's Wing" "Act 4 - The Heap Fortress" "Extras: shop, sandbox, report, cheats, endless")
for S in $STAGES; do
  python3 tools/autoplay/gen_stage.py "$S" "$MODE" "$WORK" "$FACTOR" || exit 1
  echo; echo "=== Stage $S: ${NAMES[$S]} ($MODE) ==="
  ( cd "$WORK" && ./VaultHeistAuto --autoplay "scripts/stage$S.txt" 2>&1 | grep -vE "AL lib|keyboard without" )
  echo "Stage $S finished. Screenshots are in $WORK/shots"
  if [ -n "$PAUSE" ] && [ "$S" != "$(echo $STAGES | awk '{print $NF}')" ]; then read -r -p "Press Enter for the next stage (Ctrl+C to stop) " _; fi
done
