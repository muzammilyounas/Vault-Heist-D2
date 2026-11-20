#!/bin/bash
# Build and start Vault Heist on macOS (SFML 2.6 in ~/SFML).
cd "$(dirname "$0")" || exit 1
echo "Building Vault Heist..."
clang++ -std=c++17 -O2 -Wno-deprecated-declarations src/model/*.cpp src/game/*.cpp src/gui/*.cpp src/main.cpp \
  -I "$HOME/SFML/include" -L "$HOME/SFML/lib" \
  -lsfml-graphics -lsfml-window -lsfml-system \
  -Wl,-rpath,"$HOME/SFML/lib" -o VaultHeist || { echo "BUILD FAILED - copy the errors above to Claude"; exit 1; }
echo "Starting game..."
./VaultHeist
