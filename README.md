# Vault Heist: The Escape Network (Deliverable 2)

Group: Muzammil Younas (25I-3057) and Tayyab Ahmed (25I-3117), Section SE-D. C++17 and SFML 2.6.

A GUI puzzle game that teaches ten graph algorithms. Bob the robber has escaped the vault (the story of Deliverable 1) and is crossing a city of districts
(vertices) and streets (edges) to reach the airfield. The player makes the key decision of each algorithm while the screen shows its state.
**The 4-6 page report is `Vault_Heist_D2_Report.pdf`** (architecture, graph representation, algorithms and complexity, testing, limitations, screenshots).

5 acts, 10 missions, all with predefined graphs:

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
| 5 | 5.2 Escape Capacity | Edmonds-Karp maximum flow and minimum cut |

**Course rules followed:** C++17; SFML only in `src/gui`; no STL containers or algorithms, no enums, no global variables (our own containers are in `src/core/`:
`List`, `Queue`, `Stack`, `MinHeap`, `UnionFind`, `Box`, `IntMap`, `Rng`); `std::string` and SFML types only where the TA allowed them; named `static constexpr int` constants replace enums.

## Setup and run

**macOS (what we developed and tested on):** needs `clang++` (Xcode command line tools) and SFML 2.6 installed in `~/SFML` (`~/SFML/include`, `~/SFML/lib`).
From the project folder:

```
./run.sh
```

It builds the game and starts it (run it from the project folder: the game reads `assets/` and `levels/`). Sound needs SFML's audio module (`libsfml-audio`);
without it the game builds and runs silently. `run.sh` is a macOS script. On other systems use CMake (`cmake -S . -B build && cmake --build build`, needs SFML 2.5 or newer);
the CMake file is provided but we have not built it ourselves.

## Tests (no GUI and no SFML needed, any C++17 compiler)

```
g++ -std=c++17 -O1 -Isrc tests/*.cpp src/model/*.cpp src/game/*.cpp -o /tmp/vault_tests && /tmp/vault_tests docs/TEST_REPORT.md
```

Expected: `60 passed, 0 failed`. The optional argument (re)writes the Markdown test report with the input, expected output and actual output of every test.
Algorithm execution evidence (initial graph, intermediate states, final output, verification) for every mission:

```
g++ -std=c++17 -Isrc tools/evidence.cpp src/model/*.cpp src/game/*.cpp -o /tmp/evidence && /tmp/evidence levels > docs/EXECUTION_EVIDENCE.md
```

## Controls

* **Click** a district or a street to make a move. The mission buttons (Submit, Accept, Reject, Yes ...) are in the row under the mission text.
* **Run** plays the next correct moves by itself (one per 0.7 s), **Step** plays one, **Restart** restarts the mission, **Hint** explains the idea without making a move.
  Run and Step are an assist: a mission finished with help earns at most 1 star.
* Keys: **Space** = Step, **R** = Restart, **H** = hint, **Esc** = back / close a popup / skip a story scene, **M** = mute, **F11** (or Cmd+F) = full screen
  (a borderless window the size of the screen), **F8** = cheat-code list. On the menu and map **F1-F7** play a story scene (F1 flashback, F2 intro, F3-F7 the act slides;
  use fn on a Mac laptop). In a story comic: click, Space, Return or Right = next picture, Esc or SKIP = leave.
* The window is resizable; the picture keeps its shape with black bars.
* **Main menu:** Start Campaign, Bob's Notebook, Story (a list of all story scenes), Options (cheat codes), Help (how to play), Exit, and the Black Market crate (shop).
* **Campaign map:** one road through the city; click a mission. A mission opens when the previous one has at least 1 star (a padlock popup explains it). The first
  Start Campaign plays the "Previously..." flashback and the intro comic; the first mission of each act plays that act's intro slide; the 5.2 result page leads to the finale and the credits.
* **Colour code (every state also has a second cue):** grey unused, gold current (pulsing halo), blue frontier (double line), teal visited (footprints),
  green + check mark accepted, red + cross rejected (broken road with cones).
* **Heat:** on route missions the capacity is `ceil(1.5 x optimal route cost) + 2` and every street used adds its cost; every mistake adds heat. The other missions use a fixed
  mistake budget. A full meter loses the mission (BUSTED page, retry allowed).
* **Stars:** 3 = optimal and no mistakes; 2 = within 1.25x of the optimum with at most one mistake (route missions) or exactly one mistake (others); 1 = completed before the heat
  ran out; 0 = failed. A mission is cleared only when its result passes validation (the independent `Validator`, or the algorithm's reference run for the question-style missions).
* **Extras (beyond the brief):** Bob's Notebook (one rule per cleared mission), the Black Market (outfits and torch colours bought with gems = stars earned; the City Pass opens every mission),
  and cheat codes typed as letters on the menu, map or in a mission: OPENALL (all missions open), GHOSTMODE (no heat for 30 s), SMOKEBOMB (heat back to zero once), ENDING (plays the finale).
  A mission that used GHOSTMODE or SMOKEBOMB earns at most 1 star and still needs a valid answer.

## Project structure

```
Vault_Heist_D2_Report.pdf   the 4-6 page report
src/core/    own containers (List, Queue, Stack, MinHeap, UnionFind, Box, IntMap, Rng, sort)
src/model/   Graph, GraphAlgorithms, Validator (independent brute-force checks), Marks                   - no SFML
src/game/    Level + Act1..5Levels, LevelManager, ScoreSystem (heat/stars), SaveManager, StoryManager, Json - no SFML
src/gui/     App (screens, input), GraphRenderer (roads and buildings), CityScene / PlayScene, story comics, widgets, characters - the only SFML code
levels/      act1..5.json (graphs with fixed coordinates and parameters), story.json (all story text)
tests/       the 60 headless tests          tools/evidence.cpp   execution-evidence generator
tools/dev/   developer-only script driver (built only with -DVH_DEV; plays the real GUI from a script and takes screenshots; not part of the game)
docs/        TEST_REPORT.md, EXECUTION_EVIDENCE.md, ADDING_LEVELS.md (how to add levels)
assets/      fonts, Kenney textures, one music track (with their licence files)
```

Modules of the brief: Graph, GraphAlgorithms, Validator (`src/model`), LevelManager, ScoreManager (`ScoreSystem`) (`src/game`), Renderer (`GraphRenderer`), StatePanel (the panel of each `Level`),
AnimationController (the Run timer and the mark animations in `App` / `GraphRenderer`) (`src/gui`).

## Limitations

Fixed graph coordinates (no zoom or pan), one fixed 1280 x 780 drawing space, small graphs (6 to 9 vertices), developed and tested on macOS only. Missions 4.2 and 5.1 are answered as a whole,
so Step finishes them in one move. More in the report.

## Credits and third-party material

* Fonts: DejaVu Sans (free licence, `assets/DejaVu-LICENSE.txt`); Bungee, Bungee Shade, Bowlby One SC, Changa One, Lilita One, Titan One, Barlow Condensed (SIL Open Font License, `assets/fonts/licenses/`).
* Textures: Kenney "Retro Textures Fantasy" (CC0, `assets/kenney/`).
* **Music:** `assets/audio/bob_what_was_that_noise.mp3` is the track "What was that noise" from the *Bob the Robber* soundtrack. It is **not our work**; it belongs to its creators and is
  included only for this coursework. The game runs without it (silently).
* The story and the look are inspired by the *Bob the Robber* games. The pictures of the game are drawn in code from SFML shapes; the only image files are the Kenney textures.
