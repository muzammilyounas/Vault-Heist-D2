# Vault Heist: The Escape Network (Deliverable 2)

A GUI puzzle game that teaches ten graph algorithms. Bob the robber has the loot and is crossing a city of districts (vertices) and
streets (edges) to reach the airfield. 5 acts, 10 missions:

| Act | Mission | Algorithm |
|---|---|---|
| 1 | 1.1 Map the City | adjacency list, adjacency matrix, edge list |
| 1 | 1.2 Scout the Districts | BFS, DFS, connected components, cycle detection (undirected) |
| 2 | 2.1 Fastest Escape | Dijkstra |
| 2 | 2.2 Toll Trap | Bellman-Ford (negative edges, negative cycle) |
| 3 | 3.1 Build the Tunnel | Kruskal + Union-Find |
| 3 | 3.2 Power the District | Prim |
| 4 | 4.1 Schedule the Heist | Kahn topological sort |
| 4 | 4.2 Crew Assignment | bipartite two-colouring |
| 5 | 5.1 Find the Weak Point | bridges and articulation points |
| 5 | 5.2 Escape Capacity | Edmonds-Karp max flow, min cut |

**Course rules followed:** C++17, SFML 2.6 for the GUI only; no STL containers/algorithms, no enums, no global variables;
`std::string` and SFML types allowed. Our own containers live in `src/core/` (`List`, `Queue`, `Stack`, `MinHeap`, `UnionFind`, `Box`, ...).
Named `static constexpr int` constants replace enums.

## Setup and run (macOS, SFML 2.6 in `~/SFML`)

```
./run.sh
```
It builds with clang++ and starts the game (run it from the project folder: the game reads `assets/` and `levels/`).
Sound is optional (needs `sfml-audio`); without it the game is silent. With CMake: `cmake -S . -B build && cmake --build build`.

## Tests (no GUI needed)

```
g++ -std=c++17 -O1 -Isrc tests/*.cpp src/model/*.cpp src/game/*.cpp -o /tmp/vault_tests && /tmp/vault_tests docs/TEST_REPORT.md
```
Expected: `57 passed, 0 failed`. The optional argument writes the Markdown test report (inputs, expected, actual).
Algorithm execution evidence (Section 7.2): `g++ -std=c++17 -Isrc tools/evidence.cpp src/model/*.cpp src/game/*.cpp -o /tmp/evidence && /tmp/evidence levels > docs/EXECUTION_EVIDENCE.md`.

## Controls

* Click a district or a street to make a move; level buttons (Submit, Accept, Reject ...) appear under the state panel.
* **Run** lets the game play the next correct moves by itself, **Step** plays one, **Restart** restarts the mission. Run/Step are an assist: at most 1 star.
* Space = Step, R = Restart, Esc = back, M = mute.
* Window: resizable (the macOS green button works); the picture keeps its shape with black bars. F11 (or Cmd+F) = full screen (a borderless window the size of the screen), Esc leaves it.
* Pages: a D1-style main menu, mission briefing cards, a hint card (Hint button or H: it explains the idea but never makes the move), WELL DONE / BUSTED result pages, a padlock popup for locked missions and a NEW PAGE popup (Bob's notebook) the first time a mission is cleared.
* Campaign map: one road through the city; click a glowing mission. The first visit to an act plays its cutscene, then every mission opens a briefing card (Bob and Dispatch) with Start Mission.
* Story: the first Start Campaign (no stars yet) plays the "Previously..." flashback and the intro comic; "Watch Intro" on the menu replays them; "Story Preview" (or F1-F7 on the menu, with fn on a Mac laptop) plays any single story scene. Click / Space / Right = next panel, Esc or SKIP = leave.
* Colour code: grey unused, gold current, blue frontier, teal visited, green + check accepted, red + cross (dashed) rejected. Every state has a second cue (symbol / line style).
* Heat: capacity = ceil(1.5 x optimal route cost) + 2 on route missions; other missions use a fixed mistake budget.
* Stars: 3 optimal, no mistakes; 2 within 1.25x with at most one mistake; 1 completed before heat ran out; 0 failed.

## Structure

```
src/core/   own containers (List, Queue, Stack, MinHeap, UnionFind, Box, IntMap, Rng)
src/model/  Graph, GraphAlgorithms, Validator (independent brute-force checks), Marks   - no SFML
src/game/   Level + Act1..5Levels, LevelManager, ScoreSystem (heat/stars), SaveManager, Json - no SFML
src/gui/    App (menu, instructions, map, play, result, comic), GraphRenderer, CityScene, ComicPlayer + ComicArt (story comics), widgets, characters  - the only SFML code
levels/     act1..5.json (graphs with fixed coordinates, parameters), story.json (all story text)
tests/      headless tests;  tools/evidence.cpp  execution evidence generator
tools/dev/  developer-only script driver (built only with -DVH_DEV; plays the real GUI from a script and takes screenshots; not part of the game)
docs/       TEST_REPORT.md, EXECUTION_EVIDENCE.md, ADDING_LEVELS.md
```
Modules of the brief: Graph, GraphAlgorithms, LevelManager, Renderer (`GraphRenderer`), StatePanel (the panel of each `Level`), ScoreManager (`ScoreSystem`), Validator,
AnimationController (the Run timer and mark animations in `App` / `GraphRenderer`).

## Limitations
The GUI uses fixed coordinates (no zoom/pan), one fixed window size, and Run animates by stepping the level's perfect player once per 0.7 s.
