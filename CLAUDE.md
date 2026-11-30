# Vault Heist: The Escape Network (Deliverable 2)

C++17 + SFML 2.6 GUI game for a university Data Structures / DAA project (group of 2: Muzammil Younas owns the GitHub repo, plus a teammate).
Deliverable 2 = a focused graph-algorithms game prototype built on a copy of the D1 game ("The Living Vault", trees/AVL/heap).
D2 deadline: not declared yet. The D2 PDF (Deliverable_2_Vault_Heist_The_Escape_Network) is the source of truth; put it in `docs/assignment/`.
Never invent requirements: separate documented facts from assumptions, and ask when unsure.

## Hard rules (TA FAQ, same as D1, they override everything)
- NO STL containers or algorithms: no vector/list/map/stack/queue/set, no `<algorithm>`, smart pointers, `std::function`,
  `std::initializer_list`, `<chrono>`, string streams. Use `src/core/` (`List<T>`, `Pair`, `Box<T>`, `IntMap`, `Rng`, `Algo.h`,
  and `Containers.h`: `Queue`, `Stack`, `MinHeap`, `UnionFind`).
- `std::string` is allowed. SFML types (`sf::Vector2f`, `sf::Text`, `sf::Color`, `sf::Event` ...) allowed, GUI code only; the student must be able to explain them.
- `<cmath>` and `<cstdlib>` allowed. Also in use but not explicitly addressed by the TA: `<fstream>`, `<iostream>`, `<stdexcept>`, `<cstdio>`, `std::to_string`.
  Do not add any new header without asking the user.
- NO `enum` and NO global variables (also no function-local or class `static` data). Use `struct X { static constexpr int A = 0, B = 1; };`
  (see `Mark`, `LevelStatus`, `RobberPose`, `TypeRole`).
- Leaf height = 1 where trees are involved (not used in D2). Diameter counted in edges (D1).
- Graph algorithms are implemented from scratch; the Validator uses independent brute force.
- Both members must understand every part of the code for the viva. Explain changes in plain terms.

## D2 requirements (from the PDF)
5 acts, 10 missions:
1.1 Map the City (adjacency list, matrix, edge list) | 1.2 Scout the Districts (BFS, DFS, components, undirected cycle) |
2.1 Fastest Escape (Dijkstra) | 2.2 Toll Trap (Bellman-Ford, negative edges/cycle) | 3.1 Build the Tunnel (Kruskal + Union-Find) |
3.2 Power the District (Prim) | 4.1 Schedule the Heist (Kahn topological sort) | 4.2 Crew Assignment (bipartite two-colouring) |
5.1 Find the Weak Point (bridges, articulation points) | 5.2 Escape Capacity (Edmonds-Karp max flow, min cut).
- Modules: Graph, GraphAlgorithms, LevelManager, Renderer, StatePanel, ScoreManager, Validator (independent of the GUI), AnimationController (simplified).
- Screens: main menu (start campaign, instructions, exit), campaign map (5 acts, 10 levels, completion status), level screen (mission text,
  graph canvas, heat/mistake indicator, algorithm controls, state panel), result view (success/failure, stars, reference answer, short explanation).
- Controls: Run, Step, Restart, vertex/edge selection.
- Colour code: grey unused, gold current, blue frontier, teal visited, green + label accepted, red + label rejected. A second non-colour cue is required.
  Fixed graph coordinates; no zoom/pan.
- Heat capacity = ceil(1.5 x reference optimal path cost) + 2 for route missions with non-negative costs only. Bellman-Ford keeps real weights and a separate non-negative heat penalty.
- Stars: 3 = optimal, no mistakes; 2 = within 1.25x cost with at most one mistake (route levels); 1 = valid completion before the budget is used up; 0 = invalid / budget exhausted (restart allowed).
- Testing per Section 7 plus "Algorithm Execution Evidence" (7.2): per algorithm one full execution (initial graph and parameters, intermediate states, final output, correctness verification).
- Submission: source + README (setup, run, controls, structure); the playable campaign; algorithms with visible state; test checklist/report (inputs, expected, actual);
  concise 4-6 page report (architecture, graph representation, algorithm approach, complexity, testing, limitations); ZIP `<roll>_<roll>_Section.zip`.
- Theme: keep the Bob-the-robber look; backgrounds are city-road scenes showing the thief's escape after the vault job (`CityScene`).

## Architecture
`src/core` containers -> `src/model` (Graph, GraphAlgorithms, Validator, Marks; NO SFML) -> `src/game` (Level + Act1..5Levels, LevelManager,
ScoreSystem, SaveManager, Json; NO SFML) -> `src/gui` (App, GraphRenderer, CityScene, plus D1 widgets/characters/typography/logo/sound; the only SFML code).
- Levels are JSON (`levels/act1..5.json`, coordinates in a 1000x600 space, multi-round levels use `"rounds"`). Optimal answers are computed, never typed.
- `Level` is abstract: `graph`, `vertexMark/edgeMark`, badges, `objective`, `panel`, `buttons`, `clickVertex/clickEdge/pressButton`, `step()` (assist, caps stars at 1),
  `autoPlay()` (perfect player, used by tests/evidence). A level is cleared only when the Validator accepts the result.
- Heat/stars: `src/game/ScoreSystem.h`. Save file: `savegame.txt` (gitignored). Unlock rule: previous mission needs >= 1 star.
- Theme colours are functions: always write `Theme::Text()`, never `Theme::Text`.
- Window 1280x780 fixed. Play screen: canvas (20,74,840,500), state panel (880,74,380,500), mission text (20,584), buttons rows at y=676 and 726.

## Build, test, run (macOS, SFML 2.6 in ~/SFML; cmake not installed)
- Game: `./run.sh` from the project folder (it reads `assets/` and `levels/`).
- Tests (expect `54 passed, 0 failed`): `g++ -std=c++17 -O1 -Isrc tests/*.cpp src/model/*.cpp src/game/*.cpp -o /tmp/vault_tests && /tmp/vault_tests docs/TEST_REPORT.md`
  (use clang++ on the Mac; add `-fsanitize=address,undefined` for the sanitizer run; add `-DVH_LEVEL_DIR='"levels"'` if levels are not found).
- Evidence: `g++ -std=c++17 -Isrc tools/evidence.cpp src/model/*.cpp src/game/*.cpp -o /tmp/evidence && /tmp/evidence levels > docs/EXECUTION_EVIDENCE.md`
- Own code should compile clean under `-Wall -Wextra`.

## Status
- DONE and tested headless: core containers, Graph, all 10 algorithms, Validator, ScoreSystem, all 10 Level classes, LevelManager, SaveManager, levels JSON, 54 tests, evidence generator.
- GUI: builds and runs on the Mac. Menu, instructions, campaign map and level 1.1 were seen working. Screen fixes just applied (menu text strips, map card text/padlock,
  top-bar overlap, state-panel density) and NOT yet re-checked on screen.
- NOT yet verified on screen: result screen (win/lose), Run/Step, mission screens 1.2-5.2 (multi-round, buttons, state panels), sound.
- Never claim the GUI works without running it, and say what was not verified.

## Remaining work
1. Play every mission 1.1-5.2 in the GUI (also with Run/Step, and deliberate mistakes/loss) and fix layout/behaviour bugs; screenshots for the report.
2. Manual GUI test checklist (inputs, expected, actual) to complement `docs/TEST_REPORT.md`.
3. 4-6 page report (architecture, graph representation, algorithm approach with complexity, testing, limitations).
4. Clean D1 leftovers: `docs/benchmarks`, `docs/report`, `docs/assignment` (add the D2 PDF), `docs/ref_images`, stale asset files if unused.
5. Final ZIP. Split the work between the two members at the end (suggestion: A = algorithms/tests/evidence/complexity text; B = GUI polish/checklist/screenshots/architecture text).

## Team workflow
Pull before editing; small commits; run the tests before every commit; do NOT commit or push unless the user asks.
Tell the user before touching `README.md`, `CMakeLists.txt` or `docs/TEST_REPORT.md` if the teammate is editing them.
The parent folder's `AGENTS.md` (if any) belongs to an unrelated project: ignore it.
