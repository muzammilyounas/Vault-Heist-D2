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
- `<cmath>` and `<cstdlib>` allowed (`size_t` comes from `<cstdlib>`). Also in use but not explicitly addressed by the TA: `<fstream>`, `<iostream>`, `<stdexcept>` (exceptions),
  `<cstdio>` (one test), `std::to_string`. Removed on 2026-11-30 because they were not on the list: `<ctime>`, `<cstddef>`, `<exception>`.
  Do not add any new header without asking the user. No file-scope constants either: use `struct X { static constexpr ... }`.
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

## Direction (decided with the user, 2026-11-30)
The user wants an AMAZING, story-driven game (any number of screens), still inside every rule above. D2 must visibly CONTINUE D1 ("The Living Vault"):
same hero Bob, same comic look and loud caption style; D1 = the vault heist, D2 = the escape across the city after the vault job (the D2 PDF opens with
"The thief has escaped the vault"). Plan: 0 safety base (DONE) -> 1 dev driver (DONE) -> 2 play-verify all 10 missions -> 3 story bible (user approves) ->
4 intro cinematic + per-act scenes + ending (story text in data files; drawing only in `gui/`) -> 5 theme/polish (city map, per-act music, sfx, hint button) ->
6 report, checklist, screenshots, README, ZIP. D1 reference copy: `~/Downloads/25I-3057_25I-3117_SE-D 2` (builds, 61 tests pass; has IntroScreen, Sandbox, Endless, shop, cheats).
Work happens on branch `story`; the teammate is NOT working on the project any more, so any file may be edited (README, CMakeLists, TEST_REPORT included).

## Dev driver (not part of the game)
`bash tools/dev/run_script.sh tools/dev/scripts/smoke.txt` (also scripts perfect_all, loss_all, flow, rounds, run_all in the same folder) builds with `-DVH_DEV` and plays a script in the real window: click / button / vertex / edge / auto / autoall /
open / shot FILE / info / wait N / quit (full list in `src/gui/DevScript.h`). Fixed 1/60 s steps; screenshots go to `$WORK/shots` (default `/tmp/VaultHeistDev`), own savegame there.
`info` prints the screen, mission state, heat, objective and state panel as text, so behaviour can be checked without looking at pixels. `./run.sh` builds without `-DVH_DEV`.

## Status
- DONE and tested headless: core containers, Graph, all 10 algorithms, Validator, ScoreSystem, all 10 Level classes, LevelManager, SaveManager, levels JSON, 54 tests, evidence generator.
- GUI, verified with the dev driver (2026-11-30, step 2): all 10 missions play to a win with the perfect player (3 stars); Run and Step (button + Space) finish every
  mission as an assist (1 star); Restart / R resets; every mission can be LOST by deliberate mistakes (Busted screen, Next greyed, Retry highlighted); multi-round missions
  (2.2, 4.1, 4.2) switch rounds correctly; unlock chain (>= 1 star), Next mission, Esc navigation, savegame write/reload and a corrupt savegame (ignored, no crash) all work.
  Four layout overlaps (a street through a district, colliding labels) were fixed in levels/act2.json and act3.json; `python3 -I tools/dev/check_layout.py` must print `issues: 0`.
- NOT yet verified: sound (the dev run is silent-ish), a real human click-through (tooltips do not exist), window close button, different screen scaling.
- Known polish items (not bugs): 1.1 adjacency matrix is not column-aligned (proportional font); the result panel is mostly empty for short texts; a LOSS explains only
  "heat meter is full" (no teaching text: the explanation strings live in each level's win() call); 4.2 and 5.1 complete in ONE Step (the whole answer), which is thin for
  "Step = next meaningful state"; the story layer does not exist yet (step 3-4).
- Never claim the GUI works without running it, and say what was not verified.

## Remaining work
Follow the Direction plan above (steps 2-6). Always: tests 54/54 (update the expected count when tests change), regenerate `docs/TEST_REPORT.md` and
`docs/EXECUTION_EVIDENCE.md` when behaviour changes, clean D1 leftovers (`docs/benchmarks`, `docs/report`, `docs/ref_images`, D1 files in `docs/assignment`,
unused `assets/kenney`) before the ZIP, ZIP named `<roll>_<roll>_Section.zip` (confirm the name with the user).

## Team workflow
Branch `story`; small commits; run the tests before every commit; do NOT commit or push unless the user asks.
The teammate is no longer working on the project (user, 2026-11-30): README, CMakeLists and TEST_REPORT may be edited freely.
The parent folder's `AGENTS.md` (if any) belongs to an unrelated project: ignore it.
