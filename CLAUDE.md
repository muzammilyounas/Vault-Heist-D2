# Vault Heist: The Living Vault

C++17 + SFML 2.6 GUI puzzle game for a university Data Structures project (group of 2).
**Deadline: Sunday night 2026-11-22** (extended from 2026-11-20; exact time unconfirmed).

> `~/Downloads/AGENTS.md` (parent folder) belongs to an UNRELATED clothing-store project. Ignore it.

## Source of truth: read these before design or constraint questions
- `docs/assignment/ASSIGNMENT_SPEC.md`: the TA's full project specification (transcribed from the PDF).
- `docs/assignment/TA_FAQ.md`: the TA's rule clarifications. They override the spec.
- `docs/assignment/Vault_Heist_Project_Spec.pdf`: the original 12-page PDF, the authority over the transcription.
Never invent requirements. Separate documented facts from assumptions, and ask when unsure.

## Hard constraints (TA FAQ)
- NO STL containers or algorithms: no vector/list/map/stack/queue/set, `<algorithm>`, smart pointers,
  `std::function`, `std::initializer_list`, `<chrono>`, string streams. Use `src/core/`
  (`List<T>`, `Pair`, `Box<T>`, `IntMap`, `Rng`, `Algo.h`) instead.
- `std::string` is allowed. SFML types (`sf::Vector2f`, `sf::Text`, ...) are allowed, GUI code only.
- `<cmath>` and `<cstdlib>` are allowed. Also in use but NOT explicitly addressed by the TA:
  `<fstream>`, `<iostream>`, `<stdexcept>`, `<ctime>`, `<cstdio>`, `<climits>`, `std::to_string`/`std::stoi`.
  Do not add any new header without asking the user.
- NO `enum` and NO global variables (including function-local or class `static` data). Use
  `struct X { static constexpr int A = 0, B = 1; };`.
- Leaf height = 1 everywhere.
- Diameter is counted in edges.
- Trees, BST, AVL and Max Heap are implemented from scratch.

## Architecture
`Model -> EventLog -> AnimationController -> Renderer`; `Input -> Level logic -> model op -> new EventLog`.
- `src/core/`: STL replacements (header-only).
- `src/model/`: BinaryTree, BST, AVLTree, MaxHeap, Validator, EventLog, Serializer. **No SFML.**
- `src/game/`: Act1-4 level logic, LevelManager, ScoreSystem, SaveManager, Json. **No SFML.**
- `src/gui/`: App, screens, Renderer, LayoutEngine, AnimationController, Widgets, Cartoon (characters), Dungeon (underground-dungeon scenery: `Dungeon` components, `DungeonBackground` per level canvas, `DungeonCutaway` full-screen backdrop; styles Ordinary/Treasure/Trap/Portal/Vault by act), Theme (warm palette). The only SFML code. Screens can darken the backdrop via `backdropDim()`.
- `levels/act1..4.json` define levels (see `docs/ADDING_LEVELS.md`). Optimal steps are computed, never typed.
  Adding a campaign level means updating the expected count (20) in `tests/test_game.cpp`.
- `EventLog::enabled = false` disables recording (used by the benchmarks).

## Build, test, run (macOS; cmake is not installed on this machine)
- Game: `./run.sh` (clang++, SFML 2.6 in `~/SFML`).
- Tests (expect `55 passed, 0 failed, 12223 assertions`):
  `clang++ -std=c++17 -O1 -Isrc tests/*.cpp src/model/*.cpp src/game/*.cpp -o /tmp/vault_tests && /tmp/vault_tests`
  (add `-fsanitize=address,undefined` for the sanitizer run). Build outputs go outside the repo or in
  gitignored paths.
- Benchmarks (Release): `clang++ -std=c++17 -O2 -Isrc bench/benchmark.cpp src/model/*.cpp -o vault_bench && ./vault_bench docs/benchmarks`
  This rewrites `docs/benchmarks/*`; only do that deliberately.
- CMake targets (other machines): `vault_tests`, `vault_bench`, `VaultHeist`.
- Own code compiles clean under `-Wall -Wextra`. Any remaining deprecation warnings come from SFML's headers.

## GUI test driver (dev-only, `tools/gui_driver/driver.cpp`)
Plays the real GUI without OS permissions: feeds synthetic SFML events into `App`/`Screen`, mirrors
`App::run()`'s frame loop, saves PNG screenshots (read them with the Read tool) and measures frame time.
- Build (from repo root): `clang++ -std=c++17 -O1 -Wno-deprecated-declarations -Isrc -I ~/SFML/include tools/gui_driver/driver.cpp src/model/*.cpp src/game/*.cpp src/gui/{App,Widgets,LayoutEngine,AnimationController,Renderer,LevelScreen,Screens,SandboxScreen,Cartoon,Dungeon,UiKit}.cpp -L ~/SFML/lib -lsfml-graphics -lsfml-window -lsfml-system -Wl,-rpath,$HOME/SFML/lib -o <scratch>/driver`
- Run it from a SCRATCH folder containing symlinks `assets` and `levels` (so `savegame.txt` stays out of the
  repo and the user's real save is untouched): `cd <scratch>/run && <scratch>/driver script.txt`
- Script commands (UI pixel coords, window 1360x805): `wait N`, `click x y`, `rclick`, `drag x1 y1 x2 y2`,
  `rdrag`, `move x y`, `key Space|Left|Right|Escape|Enter|A..Z|0..9`, `text 200`, `wheel x y delta`,
  `shot file.png`, `screen` (prints current screen class), `fps N` (ms/frame), `size`, `quit`.
- To unlock every level, put `level 1.1 1 500` ... `level 4.5 1 500` (one per level) under a
  `VAULTHEIST_SAVE 1` header in the scratch `savegame.txt`.
- Known coordinates: menu buttons x=680, y=402 Campaign / 510 Sandbox; map cards x=190/515/840/1165 (acts 1-4),
  y=180/297/413/530/645 (levels 1-5); briefing "Start heist" (885,538); result "Retry" (565,688).
- Limits: the drag ghost and button-press highlight read the real OS mouse, so they are not reproduced.
  Generate scripts with python3 (this machine's shell indexes arrays from 1).

## Cheat codes (dev/testing aid)
Typing `OPENALL` (case-insensitive) on the main menu or the campaign map unlocks all 20 levels for the rest of the
session (`App::onTextEntered`, `App::unlocked`). It never wins a level, never writes to the save file, and shows a
"CHEAT USED" plaque. Other codes from the user's list (GHOSTMODE, TIMEFREEZE, MASTERKEY, TREASUREEYE) are NOT
implemented: they depend on doors/guards/hidden treasure that this game does not have.

## UI theme and references
- Warm underground-dungeon cartoon look (thick dark outlines, torch-lit brick). Original art only, drawn in code.
- `docs/ref_images/` holds the user's 11 reference screenshots (style cues only: HUD plaques, burst titles, round buttons,
  greyscale locked level tiles with padlock, hint board). Do not copy another game's characters, logo or art.
- UI pieces: `Dungeon.*` (scenery), `UiKit.*` (plaques, badges, burst title, round buttons, padlock, hint board, iris wipe),
  `Cartoon.*` (robber, guard, camera). The iris wipe plays after every screen change.
- Visual changes must not alter game logic, scoring or levels.

## Gotchas
- `List<int> v(5)` makes `{5}`; use resize/assign for sizes. Nested brace elements need explicit types.
- Theme colours are static functions (`Theme::Gold()`).

## Team workflow
- Teammate **Muzammil Younas** owns the GitHub repo and was the only committer so far. He has been
  editing `src/gui/*` (Widgets, Screens, Renderer, LevelScreen). Pull before editing and keep commits small.
  Tell the user before touching `src/gui/*`, `README.md`, `docs/TEST_REPORT.md` or `CMakeLists.txt`.
- Do not commit or push unless the user asks.
- Run the tests before every commit; all 55 must pass.
- Both members must understand every part of the code for the viva; explain changes in plain terms.
- Never claim the GUI works without running it, and say what was not verified.

## Remaining deliverables
Written report (8-12 pages: architecture, complexity analysis, benchmarks, GUI screenshots, all four AVL
rotations, heap build/extract/heapify/sorted demos), manual GUI checklist (spec 9.2), and the ZIP
`25I-XXXX_25I-XXXX_Section.zip`.

