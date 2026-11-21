# Vault Heist: The Living Vault

A GUI puzzle-strategy game for learning data structures. You are a thief inside a vault whose
rooms form a tree, and every room you enter raises the alarm. Read traversals, search and edit
a BST, repair an AVL tree with rotations, and finally organise the treasure with a Max Heap and
Heap Sort.

* **Language:** C++17. **GUI:** SFML 2.5 / 2.6.
* All trees, the BST, AVL tree and Max Heap are implemented from scratch.
* **Course constraints (Nov 2026 clarifications) are followed:** no STL containers or algorithms (no `std::vector`,
  `std::list`, `std::map`, `std::stack`, `std::queue`, `<algorithm>`, smart pointers, `std::function`,
  `std::initializer_list`, `<chrono>`, string streams), **no enums**, **no global variables**.
  Used from the standard library: `std::string` (allowed), `<cmath>`, `<cstdlib>`, `<cstddef>`
  (`size_t`), file/console streams (`<fstream>`, `<iostream>`, for the save file, level files and error
  messages) and exceptions (`<stdexcept>`, for invalid input). `<ctime>` and `<cstdio>` appear only in the
  unit tests and benchmarks (the dev-only auto-player needs only `<fstream>` and `<iostream>`). SFML types are used only for the GUI (the SFML
  audio module is optional: without it the game is simply silent). Leaf height = 1 everywhere.
  The model and game layers contain no SFML code at all.
* `src/core/` holds our own replacements: `List<T>` (growable array), `Pair`, `Box<T>` (single-owner
  pointer), `IntMap` (hash table), `Rng` (random generator) and sorting / min / max helpers.
  Former enums are named `static constexpr int` constants inside structs (e.g. `EventType::ROTATE`).
* The data structures know nothing about the GUI. Every operation returns an **event log**,
  and the GUI plays it back as an animation.

---

## 1. Folder layout

```
VaultHeist/
├── src/
│   ├── core/       List<T>, Pair, Box<T>, IntMap, Rng, sort/min/max helpers  (replaces the STL)
│   ├── model/      BinaryTree, BST, AVLTree, MaxHeap, Validator, EventLog, Serializer   (no SFML)
│   ├── game/       Level logic for all 20 levels + Endless, ScoreSystem, LevelManager,
│   │               SaveManager, JSON reader                                          (no SFML)
│   ├── gui/        App (UIManager), screens, LayoutEngine, AnimationController, Renderer, widgets,
│   │               artwork drawn in code (Cartoon, Characters, Dungeon, Building, Patrol, LogoArt), Sound (SFML)
│   └── main.cpp
├── tests/          unit tests (model + game layer, no GUI)
├── bench/          Section 10 benchmarks (no GUI, no event recording)
├── levels/         act1.json ... act4.json  - level data (see docs/ADDING_LEVELS.md)
├── assets/         fonts (DejaVu + display fonts, OFL licences), kenney/ (CC0 textures), audio/ (music)
├── docs/           TEST_REPORT.md, ADDING_LEVELS.md, benchmarks/
└── CMakeLists.txt
```

---

## 2. Building and running

### Option A - CMake (Windows / Linux / macOS)

1. Install **SFML 2.6** (2.5 also works).
   * Windows: download the SFML 2.6.x package that matches your compiler from sfml-dev.org
     (for example *Visual C++ 17 (2022) 64-bit*) and unzip it to `C:\SFML-2.6.1`.
   * Ubuntu / Debian: `sudo apt install libsfml-dev`
   * macOS: `brew install sfml@2`
2. Configure and build:

```bash
cmake -S . -B build -DSFML_DIR=C:/SFML-2.6.1/lib/cmake/SFML     # omit -DSFML_DIR on Linux/macOS
cmake --build build --config Release
```

3. Run the game. The post-build step copies `assets/` and `levels/` next to the executable:

```bash
build/Release/VaultHeist.exe      # Windows (Visual Studio generator)
./build/VaultHeist                # Linux / macOS
```

   On Windows, also copy the SFML DLLs (`C:\SFML-2.6.1\bin\sfml-graphics-2.dll`,
   `sfml-window-2.dll`, `sfml-system-2.dll`) next to `VaultHeist.exe`. Sound is optional: if CMake finds
   the SFML *audio* module it is linked automatically (then also copy `sfml-audio-2.dll` and `openal32.dll`);
   if not, the game builds and runs silently.

If CMake cannot find SFML, it still builds `vault_tests` and `vault_bench`, so the data
structures can be tested on any machine.

### Option C - macOS without Homebrew or CMake (what our team uses)

1. Download **SFML 2.6.1 → macOS → Clang 64-bit** (Intel) or **Clang ARM64** (Apple Silicon),
   unzip it, rename the folder to `SFML` and put it in your home folder.
2. `sudo cp -R ~/SFML/extlibs/* /Library/Frameworks/` and `xattr -dr com.apple.quarantine ~/SFML`
3. In the project folder: `chmod +x run.sh && ./run.sh` (builds with clang++ and starts the game).

### Option B - Visual Studio project without CMake

1. Create an empty C++ console project and add every `.cpp` from `src/model`, `src/game`,
   (and the headers in `src/core`)
   `src/gui` and `src/main.cpp`.
2. Project Properties → C/C++ → Language: **ISO C++17**. C/C++ → Command Line: add `/utf-8`.
3. C/C++ → General → Additional Include Directories: `C:\SFML-2.6.1\include`
4. Linker → General → Additional Library Directories: `C:\SFML-2.6.1\lib`
5. Linker → Input: `sfml-graphics.lib;sfml-window.lib;sfml-system.lib`
   (use the `-d` versions, e.g. `sfml-graphics-d.lib`, for Debug builds).
6. Copy the SFML DLLs next to the `.exe`. Run from the project folder, or copy `assets/` and
   `levels/` next to the `.exe`. The game searches `.`, `..`, `../..` and `../../..` for them.

### Running the tests and benchmarks

```bash
build/vault_tests docs/TEST_REPORT_generated.md   # 61 tests, 25,533 assertions
build/vault_bench docs/benchmarks                 # writes benchmark_results.md + CSV files
```

Build in **Release** before benchmarking.

---

## 3. Game controls

| Input | Action |
|---|---|
| Left-click a room | select it, answer a traversal question, step into it (BST levels) |
| Left-click an array cell (Act 4) | select it; click a parent/child pair to swap them |
| Drag a room onto its **parent** | rotate it up (manual AVL rotations, Act 3 and Endless) |
| Drag a value token onto a room | reconstruction level 1.2 |
| Click a dashed `+` slot | place the new key (BST insert, level 2.2) |
| Hover a room | tooltip: key, height, balance factor, size, depth |
| Mouse wheel / trackpad scroll | zoom in and out (works in both directions at any zoom level) |
| Right-drag, or drag the empty background | pan |
| **Space** | play / pause the animation |
| **Left / Right** | step backwards / forwards through events |
| **Z** | undo (the alarm is *not* refunded) |
| **H** | hint (caps that level at 2 stars) |
| **F** | fit the whole graph to the screen (Levels and Sandbox). The graph also re-fits by itself whenever it changes, so it never leaves the picture |
| **Enter** | submit a typed number (heights / diameter) |
| **Esc** | back to the map / menu (skips the intro) |
| **F1** / **Tab** / **~** | cheat-code list |
| **F2** | sound on / off |

Toolbar buttons: Undo, Replay (re-runs the last event log), Reset, Hint, Fit, Play/Pause,
step `<` `>`, an animation-speed slider, and a **scrubber bar** that seeks through the
events of the last action.

### Alarm, stars and score
* Every room entered or comparison made costs 1 alarm step. Capacity = `ceil(1.5 × optimal) + 2`;
  the optimal step count is computed by the model, never typed in by hand.
* 3 stars: steps ≤ optimal and no penalties. 2 stars: steps ≤ 1.25 × optimal and at most 1
  penalty. 1 star: completed. 0 stars: the alarm filled up.
* Penalties: wrong traversal click +1 alarm; wrong rotation or prediction +2 alarm and −50 points;
  an invalid heap swap or extraction +1 alarm; a hint caps the level at 2 stars.
* Score = `1000 − 10 × alarm − penalty points + bonus` (10 per unused alarm slot), floored at 0.

### Screens
Main Menu → Campaign Map (4 acts, 20 levels, stars, locks) → Briefing → Level → Result → Next.
The menu also has **Endless** (with *Continue Endless* when a run was saved), **Sandbox**
(every operation on Binary / BST / AVL / MaxHeap), **Leaderboard** and **Settings**
(animation speed, debug validator, reset progress).

### Look and feel: "underground vault" cartoon theme
All artwork is drawn at run time from SFML shapes (the only image files are a few CC0 Kenney textures used in
the story intro). Menu, map and result pages sit on an animated cut-away of the vault (torches, portals,
lasers, cameras). Every level page shows an animated building behind the tree: several floors with doors,
stairs and lifts, and a different patroller on each floor (policeman, guard, soldier, robot, scientist,
mummy, gangster). Act 1 is an office, Act 2 a night mansion, Act 3 a lab and Act 4 a fortress; level 5 of
each act is a finale. The background mirrors the game: patrollers hurry and flash "!" as the alarm rises,
everything stops and turns icy on TIMEFREEZE, cameras and lasers switch off on GHOSTMODE. In a level a
masked robber sneaks to each room the current event touches. Wrong moves shake the vault with a "CLANG!"
burst; a win gives coins and stars; getting caught shows a jail cell. The theme is purely visual: no game
rule or score depends on it.

### Extras (not required by the assignment)
* **Report view** (optional feature of the spec): Settings -> *Benchmark report*, or **F3** on the menu. Live charts of tree height versus n (BST and AVL, sorted and random input) and Heap Sort time versus n (four input kinds, with comparison and swap counts).
* **Inverse-event undo for the Max Heap** (model layer, `MaxHeap::undoEvents`): every heap operation can be undone exactly from its recorded events. The game's own Undo button still uses level snapshots, which the spec allows.
* **Story intro** (5 comic panels, typed captions, SKIP / Esc) shown once per launch before the first mode.
* **Cheat codes** (testing aid) typed on the keyboard: `OPENALL`, `GHOSTMODE`, `TIMEFREEZE`, `MASTERKEY`,
  `TREASUREEYE`. **F1**, **Tab** or **~** opens an animated list that explains each code. Any in-level cheat
  limits that level to 1 star and no best score.
* **Gem shop** (menu): spend stars / gems on a Master Key, thief outfits and torch colours.
* **Sound**: short synthesised effects plus background music (`assets/audio`). **F2** or the Settings button mutes.
* Dev pages on the main menu: **F9** typography, **F10** background gallery of all 20 levels, **F11** logo.

Credits: fonts under the SIL Open Font License (`assets/fonts/licenses`), textures from Kenney "Retro Textures
Fantasy" (CC0, `assets/kenney/License.txt`).

Winning the last missing campaign level shows a **Campaign complete!** button on the result
screen, which opens the finale: the robber makes his getaway down the street with a police
car behind him, coins rain down, and a board shows total stars and total best score. Once
the campaign is complete the map also has a **Watch ending** button to replay it.

---

## 4. Save files
Both files are written next to where the game runs.
* `savegame.txt`: stars, best score per level, settings, the current Endless tree and seed,
  and the Sandbox tree/heap. Trees are stored as preorder with `#` null markers
  (`50 30 # # 70 60 # # #`). Heaps are stored as `arraySize heapSize v0 v1 ...`. AVL heights
  and sizes are recomputed on load, and the validator checks the tree before play starts.
* `leaderboard.txt`: the top 10 Endless scores.

---

## 5. Architecture in one paragraph
`Model` (pure data structures) → `EventLog` (one list of events per operation, each with
undo data and a snapshot) → `AnimationController` (timing, easing, pause, step, speed,
scrubber) → `Renderer` (rooms, corridors, badges, highlights, array cells). Input goes to
the **Level** logic, which calls a model operation and gets a new event log back. Undo
restores deep-copied level snapshots; Replay re-runs the stored log. The level layer has no
SFML, so every level is auto-played in the unit tests to prove it can be completed with
3 stars, failed and retried.
