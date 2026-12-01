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
- Tests (expect `59 passed, 0 failed`): `g++ -std=c++17 -O1 -Isrc tests/*.cpp src/model/*.cpp src/game/*.cpp -o /tmp/vault_tests && /tmp/vault_tests docs/TEST_REPORT.md`
  (use clang++ on the Mac; add `-fsanitize=address,undefined` for the sanitizer run; add `-DVH_LEVEL_DIR='"levels"'` if levels are not found).
- Evidence: `g++ -std=c++17 -Isrc tools/evidence.cpp src/model/*.cpp src/game/*.cpp -o /tmp/evidence && /tmp/evidence levels > docs/EXECUTION_EVIDENCE.md`
- Own code should compile clean under `-Wall -Wextra`.

## Direction (decided with the user, 2026-11-30)
The user wants an AMAZING, story-driven game (any number of screens), still inside every rule above. D2 must visibly CONTINUE D1 ("The Living Vault"):
same hero Bob, same comic look and loud caption style; D1 = the vault heist, D2 = the escape across the city after the vault job (the D2 PDF opens with
"The thief has escaped the vault"). Plan: 0 safety base (DONE) -> 1 dev driver (DONE) -> 2 play-verify all 10 missions (DONE) -> 3 story bible `docs/STORY.md` (APPROVED: 5-panel intro,
Vex + Dispatch, credits Muzammil Younas + Tayyab Ahmed, keep assets/kenney, Notebook screen + hint button IN) ->
4 intro cinematic + per-act scenes + ending (story text in data files; drawing only in `gui/`) -> 5 theme/polish (city map, per-act music, sfx, hint button) ->
6 report, checklist, screenshots, README, ZIP. D1 reference copy: `~/Downloads/25I-3057_25I-3117_SE-D 2` (builds, 61 tests pass; has IntroScreen, Sandbox, Endless, shop, cheats).
Work happens on branch `story`; the teammate is NOT working on the project any more, so any file may be edited (README, CMakeLists, TEST_REPORT included).

## Dev driver (not part of the game)
`bash tools/dev/run_script.sh tools/dev/scripts/smoke.txt` (also scripts perfect_all, loss_all, flow, rounds, run_all in the same folder) builds with `-DVH_DEV` and plays a script in the real window: click / button / vertex / edge / auto / autoall /
open / shot FILE / info / wait N / quit (full list in `src/gui/DevScript.h`). Fixed 1/60 s steps; screenshots go to `$WORK/shots` (default `/tmp/VaultHeistDev`), own savegame there.
`info` prints the screen, mission state, heat, objective and state panel as text, so behaviour can be checked without looking at pixels. `./run.sh` builds without `-DVH_DEV`.

## Status
- DONE and tested headless: core containers, Graph, all 10 algorithms, Validator, ScoreSystem, all 10 Level classes, LevelManager, SaveManager, levels JSON, 57 tests, evidence generator, StoryManager + levels/story.json (story text, checked by tests).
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
Follow the Direction plan above (steps 2-6). Always: tests 57/57 (update the expected count when tests change), regenerate `docs/TEST_REPORT.md` and
`docs/EXECUTION_EVIDENCE.md` when behaviour changes, clean D1 leftovers (`docs/benchmarks`, `docs/report`, `docs/ref_images`, D1 files in `docs/assignment`,
unused `assets/kenney`) before the ZIP, ZIP named `<roll>_<roll>_Section.zip` (confirm the name with the user).

## Team workflow
Branch `story`; small commits; run the tests before every commit; do NOT commit or push unless the user asks.
The teammate is no longer working on the project (user, 2026-11-30): README, CMakeLists and TEST_REPORT may be edited freely.
The parent folder's `AGENTS.md` (if any) belongs to an unrelated project: ignore it.

## Story build progress (docs/STORY.md section 8)
A. StoryManager + levels/story.json + tests: DONE (57 tests).  B. comic panel screen + 5-panel intro comic: DONE (src/gui/ComicPlayer, ComicArt; Scr::Comic in App; menu has "Watch Intro"; plays on Start Campaign while the save has no stars; verified with tools/dev/scripts/comic_intro.txt + comic_flow.txt).  C. (next) city-route map, act cutscenes, briefing card.
D. result screen with quip / notebook page / taunt + hint, siren heat, loot-bag stars.  E. finale + credits, Bob's Notebook screen, Watch Ending.  F. Inspector Vex +
Architect characters, per-act music, sfx, polish.  The story is optional at run time: if story.json is missing the GUI must skip every story screen.

## Window and art-direction notes (2026-11-30)
- The window is resizable (Style::Default); the game is drawn in a fixed 1280 x 780 space through a letterboxed view (`App::applyView`); ALL mouse input must go through
  `App::logical()` (mapPixelToCoords). F11 / Cmd+F toggles a borderless desktop-size window. NEVER use sf::Style::Fullscreen: SFML 2.6 crashes on this Mac (empty fullscreen-mode list).
  Dev driver: `click X Y` = game coords, `clickpx` = raw pixel, `resize W H`, `fullscreen`; script `tools/dev/scripts/window.txt`.
- User feedback: "I want something very good" (not the plain look). References (Desktop/ref_images_d2 and pasted images) = Bob-the-Robber style: sepia ink comics with thick outlines,
  diagonal hatching, big close-up characters; dark circular-vignette framed scenes with bottom captions; TV-news insert; newspaper oval. IDEAS ONLY: never copy or trace their art,
  keep D1's Bob (red striped beanie, mask, loot sack). The comic shader (ComicPlayer `sepiaFragment`) does cel levels + hatching + grain + vignette; act cutscenes use `vignetteFragment`.
- Samples awaiting the user's yes/no before the rest of the art is built: docs/art_samples/ (TV-news intro panel, Act 1 cutscene). Act cutscene plumbing is in: ComicKind::Act,
  App::startActScene / enterLevel (plays on the first visit to an act). Acts 2-5 still use a generic scene (CityScene + big Bob).

## Story scenes: flashback + intro + preview (2026-11-30, user request)
- The user wants: a "Previously..." flashback of D1, then an intro whose first picture is Bob watching the TV news (reference: Bob in an armchair, TV with a news presenter), a more
  detailed "realistic" Bob for the story scenes (allowed to differ from the small game sprite), and a way to PREVIEW each scene before approving it (fn keys).
- Built: `src/gui/BobArt` (detailed Bob head/torso/armchair/sack/presenter, palettes Ink and Colour), `ComicKind::Flashback` (film look in the sepia shader), the new 5+5 pictures in
  `ComicArt`, `Scr::Preview` (menu button "Story Preview", F1..F7). Mute is now the M key (F2 is a preview key). The finale is still missing (chunk E, "Finale" row disabled in the list).
- Dev scripts: story_preview.txt, preview_flow.txt, comic_flow.txt (the whole story is ~40 s unattended), cutscene_sample.txt.
- Acts 2-5 cutscenes still use the generic scene (CityScene + big small-Bob): they need their own pictures + the detailed Bob (next).

- UPDATE (same day): the flashback is now 3 pictures and the intro 4 (story.json, StoryManager::check and the tests expect 3 and 4); the "PREVIOUSLY" heading plate was removed (a tape-rewind
  wobble + the film look mark the flashback); the intro comic is graded in midnight-blue ink, the flashback in brown sepia (brown = past/D1, blue = now). Theme question pending: a
  midnight-indigo UI palette (Theme.h) was mocked in a scratch copy; see docs/art_samples/THEME_OPTIONS_*.png (7 options A-G: brown current, midnight indigo, police steel blue, neon violet, emerald, burgundy, graphite+gold). NOT applied to the game yet. Caveats: the UI chrome must not clash with the mark colours (Selected = purple, Accepted = green, Frontier = blue); neon violet and emerald are the risky ones.

## Chunk C done (2026-11-30) and theme applied
- THEME: Midnight Indigo (option B) is applied (Theme.h + the hard-coded browns in Widgets/App/Typography). Brown = the flashback only.
- Campaign map = a city route (StoryScreens.cpp `App::drawMap`): one road from the Vault District to the Airfield, a landmark per act (bank, police station, bridge + tunnel, crane site,
  control tower + plane), a round badge per mission (locked padlock / gold pulsing current / green cleared + stars), Bob walks to the mission he is up to (`mapBobSpot`, `currentMission`).
  Level ids still click through `buttons()` (rects around `mapNode`), the Main menu button is bottom right.
- Mission briefing card (`Scr::Briefing`, `App::openMission`, `drawBriefing`): Bob + Dispatch speech bubbles from story.json, the mission note, "Start Mission" (`#go`). Flow:
  map -> (act cutscene on the first visit to an act) -> briefing -> mission. "Next mission" also goes through `enterLevel`. Retry/Restart start the mission directly.
- Act cutscenes 1-5 all have their own pictures with the detailed Bob (Colour palette): 1 WANTED poster, 2 police chase, 3 tunnel + MST plan, 4 task diagram board (DAG, two crews), 5 dawn airfield.
- Dev scripts smoke/flow press `#go` after the act cutscene skip. Pictures of everything: docs/art_samples/.
- NEXT: chunk D (result screen: win quip + notebook page, loss taunt by Vex + hint, siren heat meter, loot-bag stars), E (finale + credits, Bob's Notebook screen, Watch Ending),
  F (Vex/Architect characters, per-act music, sfx, hint button), then the report, GUI checklist, screenshots, ZIP.

## Session 2026-11-30 (late): D1-style pages ported, popups, intro colour options
- User references (Bob the Robber 5 screens: Busted, Well done, level select, padlock, main menu, New Gadget, wire puzzle, door code) are the same set D1 used. Ported from D1 into D2 (they compile
  unchanged): Patrol (cop, guard, soldier, robot, scientist, mummy, gangster), Building (animated multi-floor cutaway with patrollers per act), Dungeon (brick chambers, torches), Scenes (doorway,
  siren, spotlight, jail cell). MapTiles was not needed and was deleted.
- NEW pages: result pages WELL DONE / BUSTED (ResultPages.cpp; Bob's quip, Vex's taunt, the notebook rule as the loss explanation, reference answer + explanation always visible, round Map /
  Next mission / Retry buttons, ids unchanged); padlock popup for locked missions (StoryScreens.cpp, `lockedId_`); NEW PAGE popup on the first clear (`newPageOpen_`, Continue = `#pagex`);
  HINT popup (Hint button / H key, `hintOpen_`, `#hintx`; explains, never moves, so stars are unaffected); D1-style MAIN MENU (MenuScreen.cpp: five cutaway buildings, round PLAY `#play`,
  gem altar = Story Preview `#preview`).
- Comic colour grades (IntroGrade in ComicPlayer.h, 6 options, C key / Story Preview button, `grade N` in the dev driver); sheet: docs/art_samples/INTRO_COLOUR_OPTIONS.png. User still has to PICK one.
- Deliberately NOT done: the wire-cutting minigame (not a requirement), the gem shop and cheat codes of D1 (cheats would bypass validation and stars). Per-act BuildingBackground behind the play screen
  is not done (the graph canvas covers most of it): possible later.
- Dev scripts now press `#pagex` (new page popup) and `#lockx` (padlock popup) where needed. Backup of the tree before this session's big port: scratch dir vault2_backup_*.tgz (not durable).
- STILL OPEN: commit (the user has not answered), chunk E (finale + credits + Bob's Notebook screen), Vex/Architect characters polish, music per act, report/checklist/screenshots/ZIP.

## Session 2026-11-30 (night): intro 5 panels, cheats, gem shop, escape-themed look
- Intro is now 3 flashback + 5 intro panels (new panel 4 = Bob peeks through the blinds, `inWindow` in ComicArt; story.json, StoryManager::check and tests expect 5).
- Main menu = look 0 (vault bank at night) with the Escape Network drawn over the vault (chambers = vertices, gold route from the vault to "EXIT >> AIRFIELD", searchlights, siren glow). Planks: Start, Watch Intro, Story Preview, Cheat Codes, Instructions, Exit; the gem altar = Gem Shop (`#shop`).
- Cheat codes (game/Cheats.h, Level::activateCheat, ScoreState.cheated/ghostLeft): OPENALL (session unlock), GHOSTMODE (no heat 30 s), SMOKEBOMB (heat to 0 once). Typed on menu/map/mission (App::cheatKey swallows the hotkeys while a code is typed), list page via the menu or F8. A cheated mission earns max 1 star; the Validator still has to accept the answer.
- Gem shop "Black Market" (ShopScreens.cpp, SaveManager shop line, ShopItem): City Pass (15 stars, all missions open), Outfits (5 gems), Torch colours (10 gems); gems = total stars - gems spent. Outfit shows on Bob in the menu, map and result pages.
- Play screen: the canvas is see-through so the act's road scene shows behind the graph; a small pursuit strip (police cruiser closes in on Bob as the heat fills) is the second heat cue. The D1 building backgrounds stay behind the B key (off by default).
- Dev: `type LETTERS` command, script tools/dev/scripts/shop_cheats.txt. Tests 59/59.

## Session 2026-11-30 (late night): one intro slide per act, ink-graded map, escape backdrops
- Per-mission briefing cards REMOVED (Scr::Briefing gone; mission starts straight after the map / act slide). Each act has ONE intro slide with ONE caption (story.json acts[].cutscene = 1 line, checked by StoryManager).
- Campaign map redrawn (StoryScreens.cpp `bakeMap`): the still scene (sky, 2 skyline layers, landmarks, pavement, road, lamps) is baked into a texture and graded with the intro's ink shader (`ComicPlayer::inkShaderSource`, spot-colour slate grade); medals, stars, Bob, gold "route run so far" are drawn crisp on top. Same technique gives the escape backdrop of every mission canvas (`App::actBackdrop(act)`: the act's sky + skyline + landmark, dimmed under the graph).
- Menu: no flashing lights (beams/siren glow removed), bricks tinted slate-violet, vault door of the logo recoloured slate; the "Look N" strip is gone (V still cycles the looks; look 0 is the default).
- Palette direction (user): the intro look (slate ink + warm spot colours) is the reference for the whole game.

## Session 2026-11-30 (night 3): finale, credits, notebook, music
- Music: assets/audio/bob_what_was_that_noise.mp3 (user's download "Bob the robber soundtrack - What was that noice", 86 s loop, plays everywhere; replaced the earlier main-menu theme and the old bob_calm_ambience.mp3, both deleted). It is a THIRD-PARTY track from the commercial game: credited in story.json credits and must be mentioned in the README/report.
- Finale = ComicKind::Finale (5 pictures in ComicArt: plane takes off + Vex running, Bob waves from the door, sorted gold bars, architect draws a new city, THE END?). Flow: result page of mission 5.2 (button "Finale", id `#finale`) -> finale comic -> credits (Scr::Credits, NotebookCredits.cpp, scrolling over the act-5 backdrop) -> map. Story Preview list has Finale and Credits rows.
- Bob's Notebook (Scr::Notebook): ten pages from story.json missions[].notebook, written when a mission has >= 1 star; menu plank "Bob's Notebook" and a "Notebook" button on the map.
- Menu planks: Start, Watch Intro, Bob's Notebook, Story Preview, Cheat Codes, Instructions, Exit. Dev script: tools/dev/scripts/ending.txt.

## Session 2026-11-30 (night 4): per-act music, Vex + architect redrawn, ENDING cheat
- Per-act music = ONE track, five moods (SoundSystem::setMood, App::update): the theme's pitch/tempo glides per act (0.97 / 1.10 / 0.88 / 1.03 / 1.07) and a quiet synthesised drone of a different pitch sits under it; the quiet siren plays in act 2 and whenever the heat is >= 80%. Music is NOT verified by ear (the dev driver is silent): check by listening.
- Cheat ENDING (CheatCode::Ending) plays finale + credits from the menu/map/mission. Script tools/dev/scripts/cheat_ending.txt.
- Vex (full body, `vexRun`) and the architect (`architectDesk`, lamp, bow tie, glasses, drawing arm) redrawn in ComicArt.cpp with the helpers blob / quad / limb.

## Screen-by-screen review (started 2026-11-30, user-led)
Procedure: I show ONE screen (screenshot + critique + options with previews), the user picks, I finalise, then the next. Previews go to docs/art_samples/review/.
Screen list: 1 main menu (FINAL), 2 intro (FINAL: all 8 panels midnight blue + colour spots, 8 dots with a gliding gold dot, auto-advance), 3 campaign map, 4 act intro slide, 5 mission play screen, 6 hint popup, 7 WELL DONE, 8 new-page popup, 9 BUSTED, 10 padlock popup, 11 notebook, 12 gem shop, 13 cheat page, 14 instructions, 15 story preview list, 16 finale + credits.
Decided: menu = layout A (4 navy-gold planks, continue card, Black Market crate, story Bob bottom-left, gold+red logo, WANTED poster, Exit/Help icons top-left). Intro grade default IntroGrade::MidnightSpot.
Screen 3 map = FINAL (night panorama, src/gui/Landmarks.cpp illustrated landmarks, ink-graded bake, new full-body Bob via BobArt::walker which now also backs Characters::robber everywhere, navy-gold Notebook / Main menu buttons top right). Music: assets/audio/bob_what_was_that_noise.mp3.
Screen 4 (act intro slide) = FINAL as it was (dark spotlight look, user chose A). New rule: the slide plays ONCE per act, when its first mission is started (SaveManager `acts <mask>` line, App::enterLevel); script tools/dev/scripts/act_intro_once.txt. Tests 60/60.
Screen 5 (play screen) in progress: the NOTEBOOK state panel + navy-gold buttons + siren heat bar are chosen (playStyle_ 2). The background was rejected as "disconnected"; new idea = PlayScene.cpp (the graph IS the map of the place: shared ground, same light, props placed around the real vertices/edges, patrollers walking on the real roads). playConcept_ 1 = open-air diorama (act 3 = underground cut-away), 2 = cut-away rooms; waiting for the user's pick. After the pick: delete the old flat backdrop + playBg_ (D1 buildings) + playStyle_ 0/1 branches and the unused concept.
Screen 5 = FINAL: world 1 (PlayScene diorama, sparse props max 12, 2 patrollers, act 3 only underground) + notebook state panel + navy-gold buttons + siren heat bar. Old backdrop, D1 Building files, playBg_/playStyle_/playConcept_ and the cut-away concept are DELETED. Next: screen 6 hint popup.
Screen 6 (hint popup) = FINAL: Bob bust bottom-left + speech bubble sized to the text (algorithm, rule, Bob's briefing line from story.json), navy-gold GOAL plate, TIME chip, "Got it" plate; any click / Esc / H closes it (no buttons in the hint state). Next: screen 7 WELL DONE result page.
Screen 7 (WELL DONE) = FINAL: night stage (drawWellDone in ResultPages.cpp): act backdrop + landmark, searchlights, title ray fan, stars drop in, confetti/coins, Bob bounces, side panels slide in, numbers count up, navy-gold plates (Next pulses). BUSTED page still the old D1 look (screen 9). Next: screen 8 new-page popup.
Screen 8 (new-page popup) = FINAL: polished modal (violet burst, page flips in, rule types itself, NEW! stamp slams down, sparkles, page counter + ten page icons, pulsing gold Continue, notebook waits bottom-left; Continue flies the real page into the notebook via App::drawNotePage / pageFly_). Next: screen 9 BUSTED page (restyle to match WELL DONE).
Screen 9 (BUSTED) = FINAL: jail cell restyled (slate bricks, flashing siren, real Vex + speech bubble, panels that teach: what went wrong = last 3 different mistakes from Level::history, reference answer, numbers, rule to remember; plates Map / Retry (gold) / Next (off)). Old D1 round result buttons and old drawResult branches deleted. Next: screen 10 padlock popup.
Screen 10 (padlock popup) = FINAL: App::drawLockPopup (StoryScreens.cpp): card pops in, chained gold padlock (fancyPadlock + chainLinks) rattles every 2.6 s, glint sweeps, route strip fills dot by dot with Bob's head on the current mission, gold "Go to mission X" (#lockgo) + Close, click outside / Esc closes. Next: screen 11 Bob's Notebook.
Screen 11 (Bob's Notebook) = FINAL: one spread (NotebookCredits.cpp drawNotebook): left page = title + taped squared-paper doodle of YOUR answer (mission played to its solution via Level::autoPlay in nbLevel_, streets inked in red one by one) + stars; right page = rule on ruled lines, COST box, Bob's line; CLEARED stamp; ten index tabs (pulled out when open, padlock on unwritten pages); page-turn animation, page numbers, pencil on the desk. Next: screen 12 gem shop (Black Market).
Screen 12 (gem shop / Black Market) = FINAL: back-alley stall (ShopScreens.cpp): city behind a striped awning, twinkling string lights, flickering neon sign, hooded fence (eyes widen on purchase, speech bubble "Pleasure doing business..."), cat on the counter, glass display cases with swinging price tags + drifting reflections, navy-gold plates for Buy / Main menu. Next: screen 13 cheat codes page.
Screen 13 (cheat codes page) = FINAL: spy dossier (ShopScreens.cpp drawCheatList): folder opens, TOP SECRET stamp slams, Bob's polaroid, four tilted paper cards with sketches (key / ghost / smoke / clapper), scope chips MENU/MAP/MISSION, status stamps (ACTIVE for OPENALL, ACCEPTED, TRY IT IN A MISSION), typewriter slip shows typed letters (codes can be typed on this page). Next: screen 14 instructions.
Screen 14 (instructions) = FINAL: HowToPlay.cpp, six illustrated panels in a grid (goal with walking Bob, moves with click ripple + plates, colours with road samples, heat meter + capacity formula, stars, keycaps), hover lift + glow, each panel drawn in 360x250 local space via PanelMap. Next: screen 15 story preview list, 16 finale + credits.
Screen 15 (story list) = FINAL: "Now Showing" cinema lobby (StoryList.cpp `App::drawStoryList`, `storyPoster(i)` in App.h): velvet wall, swaying curtains, dropping marquee with chasing bulbs, nine ticket-numbered posters with real thumbnails (ViewMap from ViewClip.h maps a local space onto a rect; `ComicPlayer::tiles()`), glint sweep on hover, F1-F9 + clicks (#pv1..#pv9) unchanged; the "Comic colours" button and the old plank list are deleted (C key still cycles the grade). PanelMap in HowToPlay.cpp was replaced by ViewMap. Next: screen 16 finale + credits.
Screen 16 (finale + credits) = FINAL: finale comic unchanged; credits = movie end-roll (NotebookCredits.cpp drawCredits): letterbox bars with fades, plane fly-past, logo, "YOUR ESCAPE" recap card (rating stars pop in, stats count up, ten algorithm chips light in order), ruled gold headings, gold dust, the roll stops and "THE END?" stamps in, then back to the map after 5 s. Dev: `creditsat SECONDS`.
FULL REVIEW PASS (2026-12-01): tests 60/60 (also under ASan+UBSan), no warnings in own code, no forbidden STL/enum, check_layout 0 issues, all 12 dev scripts run without crash, EXECUTION_EVIDENCE + TEST_REPORT regenerated. ALL 16 SCREENS DONE. Remaining: README, GUI test checklist, report, screenshots, D1 leftovers cleanup, ZIP; ask about committing.
