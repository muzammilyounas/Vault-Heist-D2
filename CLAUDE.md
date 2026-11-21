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
- `src/gui/`: App, screens, TitleLogo (cached gradient "VAULT HEIST" lettering + shine shader), Characters (full-body robber with 4 poses + guard), MapTiles (cached level-select scenes, greyscale shader when locked), Scenes (doorway / jail cell / siren / spotlight for the result pages), Renderer, LayoutEngine, AnimationController, Widgets, Cartoon (characters), Dungeon (underground-dungeon scenery: `Dungeon` components, `DungeonBackground` per level canvas, `DungeonCutaway` full-screen backdrop; styles Ordinary/Treasure/Trap/Portal/Vault by act), Theme (warm palette). The only SFML code. Screens can darken the backdrop via `backdropDim()`.
- `levels/act1..4.json` define levels (see `docs/ADDING_LEVELS.md`). Optimal steps are computed, never typed.
  Adding a campaign level means updating the expected count (20) in `tests/test_game.cpp`.
- `EventLog::enabled = false` disables recording (used by the benchmarks).

## Build, test, run (macOS; cmake is not installed on this machine)
- Game: `./run.sh` (clang++, SFML 2.6 in `~/SFML`).
- Tests (expect `61 passed, 0 failed, 25533 assertions`):
  `clang++ -std=c++17 -O1 -Isrc tests/*.cpp src/model/*.cpp src/game/*.cpp -o /tmp/vault_tests && /tmp/vault_tests`
  (add `-fsanitize=address,undefined` for the sanitizer run). Build outputs go outside the repo or in
  gitignored paths.
- Benchmarks (Release): `clang++ -std=c++17 -O2 -Isrc bench/benchmark.cpp src/model/*.cpp -o vault_bench && ./vault_bench docs/benchmarks`
  This rewrites `docs/benchmarks/*`; only do that deliberately.
- CMake targets (other machines): `vault_tests`, `vault_bench`, `VaultHeist`.
- Own code compiles clean under `-Wall -Wextra`. Any remaining deprecation warnings come from SFML's headers.

## Auto-player (dev-only, `src/gui/AutoPlayer.*`, scripts in `tools/autoplay/`)
Replaces the old separate GUI driver. `VaultHeist --autoplay script.txt` plays a script of synthetic input INSIDE the real game window (it feeds
`App::dispatch`, like the OS does), so you can watch it. Run from a scratch folder with symlinks `assets` and `levels` (so `savegame.txt` stays out of
the repo): `cd ~/VaultHeistAutoplay && ./VaultHeistAuto --autoplay scripts/stage1.txt`.
- One-liner for people: `bash tools/autoplay/autoplay.sh [fast] [reset] [stages...]` (builds, writes the stage scripts with `gen_stage.py`, runs them with a pause
  between stages; stages 0 intro+menu, 1-4 acts, 5 extras). `SLOW=2` slows it down.
- Script commands (UI pixels of the 1360x805 window, N = frames): `wait N`, `click x y`, `rclick`, `drag x1 y1 x2 y2`, `rdrag`, `move x y`, `key Space|Left|Right|Escape|Enter|Tab|F1|F2|F3|A..Z|0..9`,
  `text WORD`, `typekeys WORD` (KeyPressed+TextEntered per letter), `wheel x y delta` (move the mouse over the canvas first), `shot file.png`, `screen`, `info`, `inside`
  (is the whole graph inside the canvas?), `zoom`, `intro` (show the intro again), `live` (60 fps) / `fast` (as fast as possible, fixed 1/60 s steps), `autoshots PREFIX|-`,
  `autolevel MISTAKES HINT FAIL PACE [MAXMOVES]` (plays the open level with the game's own perfect-play logic plus deliberate wrong moves via the `Screen::auto*` hooks; FAIL=1 loses on purpose), `quit`.
- A window started from a background tool is not shown by macOS; start it from your own terminal.
- Known coordinates (UI pixels): menu Campaign (680,416), Endless 470, Sandbox 524, Leaderboard 578, Settings 632, Quit 686 (x=680), PLAY (1090,440), gem shop (1090,620); map cards x=190/515/840/1165 (acts 1-4), y=175/300/427/553/679 (levels 1-5); briefing "Start heist" (885,538); result page: win map (505,721) / next (680,721) / retry (855,721); busted retry (680,689).
- Generate scripts with python3 (this machine's shell indexes arrays from 1).

## Cheat codes (dev/testing aid)
Typed on the keyboard (case-insensitive, no text box). Definitions: `src/game/Cheats.h`; effects live in the game layer
(`Level::activateCheat`, `ghost()`, `timeScale()`, `stars()`), typing/banners/cooldowns in `App::onTextEntered`/`runCheat`.
| Code | Where | Effect |
|---|---|---|
| `OPENALL` | menu, map or level | unlocks all 20 levels for the session (never wins a level, never touches the save) |
| `GHOSTMODE` | in a level | 30 s with no alarm increase: steps, penalties, race-guard ticks, Lazy Architect capacity shrink |
| `TIMEFREEZE` | in a level | 30 s with every level timer stopped (race guards, capacity shrink, Endless deliveries, HUD clock) |
| `MASTERKEY` | in a level | opens every locked feature of the level: Hint and autopilot in the boss, Heap Sort autopilot outside 4.4 |
| `TREASUREEYE` | in a level | whole level: hidden values shown, correct next target highlighted (gold ring) |
Rules: GHOSTMODE/TIMEFREEZE last 30 s, then a 30 s cooldown (typing again says "already active" / "cooling down").
Any in-level cheat marks the level "cheated": at most 1 star, no best score recorded, an Endless run cannot enter the
leaderboard. A "CHEAT USED" plaque shows once any cheat was used. Typing H/F/Z of a code does not fire the Hint/Fit/Undo
hotkeys (`App::cheatSwallowsKey`). Sandbox, settings and result pages ignore cheat typing. MASTERKEY here is not the gem
shop's "Master Key" item (that one unlocks the map permanently via `save.owns(ShopItem::MasterKey)`).

## Intro, cheat list, sound, Kenney textures
- **Intro** (`src/gui/IntroScreen.cpp`): 5 comic panels in the reference style (black caption bar with typewriter capitals, panel drawn in greys then sepia-graded by a shader + hatching, SKIP in a black footer, fades); our own story/art. Shown once per launch before the FIRST mode starts: menu buttons call `App::enter(target)` (`App::introSeen`). Click/Space/Right = next, Esc/SKIP = leave. The story is ours; only the format/look follows the user's reference photos.
- **Cheat list**: F1, Tab or ~ (backtick key) opens an animated list of the 5 codes (`App::drawCheatList`, texts in `Cheats.h` `where()/effect()`); it pauses the page; same keys or Esc/Enter/click close it. Cmd+W was tried and dropped: macOS turns it into a window-close event, so it cannot be told apart from closing the window.
- **Sound** (`src/gui/Sound.*`): effects are synthesised (sine/noise); background music is `assets/audio/bob_calm_ambience.mp3` (user-supplied, loops; the user accepted the licence risk). Fallback: synthesised pad. Optional: needs `-DVH_AUDIO` + `-lsfml-audio` (run.sh adds them when found; CMake when the audio component exists). Without it everything is a silent no-op. F2 (or the Settings button) mutes. Sound effects (all synthesised, all quiet): tree/heap animation steps (tick, pop, swap, rotate, warn; rate-limited in `App::sfxEvent`), correct / wrong move (chime / bonk + alarm beep), hint ding, level-start sting, win coins per star, lose, freeze / thaw / ghost, siren loop while the alarm is >75 % (`SoundSystem::setSiren`), buy / locked in the shop, vault clunk in the intro, button click (`Screen::ownsClickSound` lets a page replace it). sfml-audio is NOT mentioned in the TA FAQ: tell the user.
- **Kenney** "Retro Textures Fantasy" (CC0) selection in `assets/kenney/` (+License.txt): tiled textures in the intro panels.
- Logo letters follow a convex arch (`TitleLogo.cpp` archY/archRot); big trees fitted at zoom > 12 can be zoomed back in (`Canvas::zoomAt`).
- Driver: keys `F1`, `F10`, `Tab`; `intro` (re-enable the intro; scripts start with it off).

- **Report view** (`ReportScreen.cpp`, optional spec feature): Settings button or F3 on the menu; measures live with `sf::Clock`, one data point per frame. `MaxHeap::undoEvents` = inverse-event undo for heaps (tree undo stays snapshot based).

- **Canvas** (`Canvas::follow`, called every frame BEFORE drawing with the layouts of both ends of the animation step): the view zooms out at once when the graph would leave the picture and eases back in when it shrinks; wheel / pan switch to manual mode until the graph changes (a fully visible graph stays fully inside while zoomed out). `Canvas::wheel` ignores zero / tiny deltas (trackpad coasting used to zoom out by itself). Test with `inside` in auto-player scripts (a negative control with `follow` disabled gives hundreds of OUTSIDE). `TextBox` = dark inset field with caret, scrolling text and an x clear button; Sandbox / level boxes are `numbersOnly` so letter hotkeys (F = Fit) work.

## Typography (integrated)
Bundled fonts live in `assets/fonts/` (OFL licenses in `assets/fonts/README.md`) and are loaded ONCE by `Fonts::load` (which owns a
`Typography`). One font per role: `fonts.logo()` Bowlby One SC (logo, via `TitleLogo`: chunky overlapping 3D letters), `heading()` Changa One
(screen/act/level titles), `ui()` Lilita One (buttons, labels, plaques), `hud()` Barlow Condensed ExtraBold (numbers, counters, room
values), `victory()` Titan One (celebrations, achievements). `fonts.regular` (DejaVu Sans) stays for paragraphs/tooltips and
`fonts.symbols` (DejaVu Sans Bold) for anything with symbols: none of the new fonts has star/check/arrow glyphs (em dash, middle dot and
ASCII punctuation are fine). Layered subtle 3D text: `drawRole(...)`/`Typography::draw`; cached gradient only for big headings
(`Typography::drawGradient`, `Ui::burstTitle`). Burst colours behind victory lettering must contrast with gold (deep orange / red).
Logo = `LogoArt` (robber peeking over gold VAULT / red HEIST, vault door, diamond, coins; used by the main menu at scale 0.5; F11 on the menu shows it full size in `LogoPreviewScreen`). Gem shop cards have hover animations (`hov_`). Level backgrounds = `Building.*` (animated multi-floor building per act: Office / Mansion / Lab / Fortress; level 5 of each act is a finale with sirens, searchlights and a set piece) with `Patrol.*` characters (cop, guard, soldier, robot, scientist, mummy, gangster) walking each floor; they hurry/flash `!` as the alarm fills and stop on TIMEFREEZE. F10 on the menu opens the gallery of all 20 (`PatrolPreviewScreen.cpp`: Left/Right, A alarm, T freeze, G ghost, O won/lost). The background is dark and calm by default and mirrors the game (alarm, bump, TIMEFREEZE, GHOSTMODE, won, lost) via `BuildingState`. Typography preview: F9 on the main menu (dev page, `TypographyScreen`); never type text into the number box letters (cheat codes).

## UI theme and references
- Warm underground-dungeon cartoon look (thick dark outlines, torch-lit brick). Original art only, drawn in code.
- `docs/ref_images/` holds the user's 11 reference screenshots, named by the user's labels (main_menue, level_selection, level_pass, busted, lock, new, puzzle, tv; ref_01/08/09 unlabeled) (style cues only: HUD plaques, burst titles, round buttons,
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
- Run the tests before every commit; all 61 must pass.
- Both members must understand every part of the code for the viva; explain changes in plain terms.
- Never claim the GUI works without running it, and say what was not verified.

## Remaining deliverables
Written report (8-12 pages: architecture, complexity analysis, benchmarks, GUI screenshots, all four AVL
rotations, heap build/extract/heapify/sorted demos), manual GUI checklist (spec 9.2), and the ZIP
`25I-XXXX_25I-XXXX_Section.zip`.

