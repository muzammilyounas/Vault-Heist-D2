# Vault Heist: The Living Vault (university Data Structures project)

## Hard rules (instructor)
- C++17 + SFML 2.6. Everything from scratch.
- NO STL containers or algorithms (no vector, list, map, stack, queue, sort, pair, function, unique_ptr...). std::string is allowed.
- NO enums (use `struct X { static constexpr int A = 0; ... };`). NO global variables.
- Allowed: std::string, SFML types, <cmath>, <cstdlib>, <ctime>, <cstdio>, <fstream>, <iostream>, <stdexcept>, <climits>, <cstddef>. Not allowed: <sstream>, <chrono>, <initializer_list>.
- Height of a leaf node is 1 (not 0). Diameter is counted in edges.

## Layout
- src/core: our own List<T>, Box<T>, Pair, Algo.h, Rng, IntMap (no STL replacements).
- src/model: BinaryTree, BST, AVLTree, MaxHeap, Validator, EventLog, Serializer (no SFML).
- src/game: levels (Act1-4), LevelManager, ScoreSystem, SaveManager, Json (no SFML).
- src/gui: App, screens, Renderer, Widgets, Theme, Cartoon (the cartoon night-robber artwork).
- levels/actN.json: level files. tests/: 55 unit tests. bench/: benchmarks.

## Gotchas
- List<int> v(5) makes {5}; use resize/assign for sizes. Nested brace elements need explicit types.
- Theme colours are static functions (Theme::Gold()).
- Visual changes must not alter game logic, scoring or levels.

## Workflow
- Build and run: ./run.sh. Run the tests before every commit; all 55 must pass.
- Pull before working, commit and push after. Two people edit this repo.
- Before any commit, check the code for STL, enums and globals.
