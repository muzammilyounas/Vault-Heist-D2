# Vault Heist 2: The Escape Network - Story Bible (APPROVED 2026-11-30)

Nothing in this file is built yet. It fixes the story, the screen flow and the exact captions so the user can approve or change them
before any code is written. Everything stays inside the course rules (no STL, no enums, no globals, model/game code without SFML).

## 1. How D2 continues D1

| D1: The Living Vault (the heist) | D2: The Escape Network (the escape) |
|---|---|
| Bob breaks into a bank whose vault rooms grow like a TREE | Bob runs through a city whose districts form a GRAPH |
| Rooms = tree nodes, alarm meter | Districts = vertices, streets = edges, heat meter (the wanted level) |
| Traversals (pre/in/post/level-order) | BFS (= level order) and DFS (= preorder) scout the city |
| Max Heap and Heap Sort open the final vault | The same heap (a priority queue) runs inside Dijkstra and Prim |
| Boss: **The Lazy Architect** (builds a corridor, not a tree) | He is back: he planned the city's roads and his tollbooths loop forever (Act 2) |
| Final vault unlocked: Bob grabs the sorted loot | The loot sack is on Bob's back in every scene of D2 |
| Same Bob, same loud comic captions in CAPITALS, same fonts, same music | kept |

Key idea shown to the player in Act 3: **a tree is just a graph with no cycle**, and a minimum spanning tree is the cheapest tree that
touches every district. Last night's trees were the first chapter; the city is the whole book.

## 2. Cast (small on purpose: every character is drawn from SFML shapes)

- **Bob** - masked burglar, striped beanie, loot sack. Cocky, funny, thinks out loud in short lines. (exists in D1 and D2)
- **Inspector Vex** - the rival. Big hat, big moustache, always one street behind Bob. Shouts into a radio. (new: a guard variant)
- **Dispatch** - the radio voice on Bob's earpiece and the police radio at the same time (no drawing needed: a speech bubble).
- **The Lazy Architect** - D1's boss. Cameo in Act 2 as the man behind the broken tollbooths and in the finale. (new: a guard variant with glasses and a blueprint roll)
- **Bob's Notebook** - not a character but a device: after every mission a page gets stamped with the algorithm, the key rule and its time complexity.

## 3. Screen flow

1. **Title animation** (logo drops in, vault door rolls) -> 2. **Main menu** (Start Campaign / Continue, Bob's Notebook, Instructions, Watch Ending once unlocked, Exit)
3. **Intro comic** (first start only, skippable) -> 4. **City map** (Bob walks along a route between the 10 missions; stars = loot bags)
5. **Act cutscene** (3 caption panels, first time an act is entered) -> 6. **Mission briefing card** (Bob + Dispatch lines, then Play)
7. **Play screen** (unchanged rules, heat shown as a siren / wanted level) -> 8. **Result screen** (win: Bob's quip + the notebook page; loss: Inspector's taunt + a hint)
9. **Act outro** (one caption after the second mission of an act) -> 10. **Finale comic + credits** after 5.2, replayable from the menu.

Skippable everywhere (Esc or SKIP), so the game stays quick for a grader.

## 4. Flashback and intro (revised twice on 2026-11-30 at the user's request: 3 + 4 pictures, no heading)

**Flashback** (3 pictures; brown sepia with old-film scratches and flicker = the PAST, plus a short "tape rewind" wobble at the very start; there is no title text):
1. "LAST NIGHT, BOB CRACKED A VAULT WHOSE ROOMS GREW LIKE A TREE!" (the vault door, the tree of rooms with the patrol numbers, Bob peeking)
2. "HE BALANCED ITS TREES, SORTED THE LOOT AND OUTSMARTED THE LAZY ARCHITECT!" (a rotation, the sorted gold bars, the Architect in his hard hat)
3. "BUT THE VAULT HAD ONE LAST TRICK: A SILENT ALARM!" (BZZZT)

**Intro** (4 pictures; midnight-blue ink = NOW; it starts with Bob watching the TV news, like the reference):
1. "THE NEXT EVENING, BOB WATCHES THE NEWS... ABOUT HIMSELF!" (Bob in his armchair with the remote, the loot sack beside him, a news presenter on the TV)
2. "BUT THEN INSPECTOR VEX TAKES THE MICROPHONE: NOBODY LEAVES THE CITY!" (Vex on the TV, Bob panics)
3. "NOW THE WHOLE CITY IS LOCKED DOWN, AND EVERY STREET HAS A GUARD!" (the TV shows the street graph with roadblocks)
4. "BOB HAS A SACK, A MAP AND TEN STREETS TO SURVIVE. THE ESCAPE NETWORK!" (the map unrolls, the title slams in)

Start Campaign on a fresh game plays flashback -> intro -> map. "Watch Intro" does the same. **Story Preview** (menu button, or F1..F7 on the menu; hold fn on a Mac laptop)
plays any scene alone: F1 flashback, F2 intro, F3..F7 act cutscenes 1..5, then returns to the list. Exact captions are in `levels/story.json`.

**Where each story piece appears:** flashback + intro = a fresh game (and Watch Intro); act cutscene (3 captions over one animated scene) = the first time any mission of an act is
opened (before 1.1, 2.1, 3.1, 4.1, 5.1); mission briefing card (Bob + Dispatch lines) = before every mission; result screen = Bob's quip + notebook page (win) or Vex's taunt (loss);
finale (5 panels + credits) = after 5.2, replayable from the menu.

## 5. Acts: setting, cutscene captions, missions

Each mission has a **briefing** (Bob / Dispatch), a **win quip** (shown with the notebook page) and the act has one **loss taunt** (Inspector Vex).
Algorithm facts in the captions are exact and match the game's rules.

### Act 1 - Know the City (night, downtown)
Cutscene: "BOB SLIPS OUT OF THE VAULT DISTRICT." / "THE CITY IS A MAZE OF DISTRICTS AND STREETS." / "FIRST RULE OF RUNNING: KNOW YOUR MAP!"
- **1.1 Map the City** (list, matrix, edge list). Bob: "A district directory! Three ways to write the same city." Dispatch: "Answer the questions and the directory is yours."
  Win: "THREE LISTS, ONE CITY. THE LIST IS SMALL, THE MATRIX IS FAST, THE EDGE LIST IS SIMPLE." Notebook: space O(V+E) / O(V^2) / O(E).
- **1.2 Scout the Districts** (BFS, DFS, components, cycle). Bob: "BFS spreads like a ripple. DFS dives down one alley. Let's see who finds what." Dispatch: "Some districts are cut off. Count them. And watch for loops."
  Win: "RIPPLE OR DIVE, BOTH TOUCH EVERY DISTRICT ONCE. A LOOP OF STREETS MEANS A CYCLE!" Notebook: O(V+E); a tree has no cycle.
- Act outro / loss taunt: "VEX: YOU CAN'T HIDE ON A MAP I KNOW BY HEART!"

### Act 2 - Run for It (red dusk, sirens)
Cutscene: "SIRENS! A POLICE CAR IS ON HIS TAIL." / "EVERY STREET COSTS TIME AND HEAT." / "THE CHEAPEST ROUTE IS THE ONLY ROUTE."
- **2.1 Fastest Escape** (Dijkstra). Bob: "Always settle the closest unsettled district first. Last night's heap makes it quick." Dispatch: "Reach the Airfield before the guards do."
  Win: "THE CLOSEST DISTRICT IS NEVER BEATEN LATER, BECAUSE NO STREET COSTS LESS THAN ZERO." Notebook: O((V+E) log V), non-negative weights only.
- **2.2 Toll Trap** (Bellman-Ford). Bob: "The Lazy Architect built these tollbooths. Some of them PAY you!" Dispatch: "Careful. Dijkstra breaks on negative tolls."
  Win: "V-1 PASSES FIX EVERY DISTANCE. IF A V-TH PASS STILL IMPROVES ONE, A NEGATIVE LOOP IS REACHABLE: THE ARCHITECT'S TOLLBOOTHS REFUND FOREVER!" Notebook: O(VE); a negative cycle is only a problem if the source can reach it.
- Loss taunt: "VEX: THAT WAS A WRONG TURN, BOB. THE SIREN SAYS THANK YOU!"

### Act 3 - Dig In (blue night, under the bridge)
Cutscene: "UNDER THE BRIDGE THERE IS AN OLD TUNNEL." / "BOB DIGS HIS OWN ROADS: NO LOOPS, NO WASTE." / "A TREE THAT TOUCHES EVERY DISTRICT? HE KNOWS THOSE!"
- **3.1 Build the Tunnel** (Kruskal + Union-Find). Bob: "Cheapest tunnel first. Skip any that closes a loop." Dispatch: "Union-Find tells you if two districts are already connected."
  Win: "THE CHEAPEST EDGE THAT CLOSES NO LOOP IS ALWAYS SAFE. V-1 EDGES, ONE TREE." Notebook: O(E log E).
- **3.2 Power the District** (Prim). Bob: "Grow the grid from the Vault District, one cheapest cable at a time." Dispatch: "Only streets that reach a new district count."
  Win: "KRUSKAL GROWS A FOREST, PRIM GROWS ONE TREE. BOTH END AT THE SAME TOTAL COST!" Notebook: O(E log V).
- Loss taunt: "VEX: A WASTED TUNNEL IS A TUNNEL I CAN FIND!"

### Act 4 - Plan the Heist (amber dusk, building site)
Cutscene: "THE BUILDING SITE IS FULL OF JOBS AND CREWS." / "EVERY JOB NEEDS ANOTHER JOB FIRST." / "BOB PLANS WHO DOES WHAT, AND WHEN."
- **4.1 Schedule the Heist** (Kahn). Bob: "Start with jobs nothing waits for." Dispatch: "If every job waits for another, the plan is broken."
  Win: "TAKE A JOB WITH NO WAITING JOBS, REMOVE IT, REPEAT. IF JOBS ARE LEFT, THERE IS A CIRCLE: THE PLAN CAN NEVER WORK!" Notebook: O(V+E); a topological order needs a DAG.
- **4.2 Crew Assignment** (bipartite). Bob: "Two teams, and nobody who hates each other on the same team." Dispatch: "Some crews cannot be split at all."
  Win: "COLOUR A, THEN B, THEN A. AN ODD CIRCLE OF RIVALS CAN NEVER BE SPLIT IN TWO!" Notebook: O(V+E); bipartite = no odd cycle.
- Loss taunt: "VEX: YOUR CREW IS ARGUING, BOB. I CAN HEAR IT FROM HERE!"

### Act 5 - Break Through (dawn, the airfield)
Cutscene: "THE AIRFIELD AT DAWN. THE PLANE IS WAITING." / "ONE WEAK POINT CAN SINK THE ESCAPE." / "AND THE PLANE CAN ONLY TAKE SO MUCH LOOT."
- **5.1 Find the Weak Point** (bridges, articulation points). Bob: "Which single street or district, if blocked, cuts the city in two?" Dispatch: "Vex knows. Find them first."
  Win: "LOW-LINK VALUES SHOW WHICH STREETS HAVE NO BACKUP. THOSE ARE BRIDGES. THEIR DISTRICTS ARE THE WEAK POINTS!" Notebook: O(V+E).
- **5.2 Escape Capacity** (Edmonds-Karp). Bob: "How many vans can leave per hour? Push loot along the shortest open route." Dispatch: "Reverse streets count too. You can undo a bad choice."
  Win: "THE BIGGEST FLOW EQUALS THE SMALLEST CUT: THE BOTTLENECK IS EXACTLY WHERE VEX WOULD BLOCK!" Notebook: O(VE^2).
- Loss taunt: "VEX: ONE STREET TOO FEW, BOB!"

## 6. Finale comic (5 panels) and credits

1. "THE PLANE ROLLS DOWN THE RUNWAY. VEX RUNS AFTER IT, WAVING HIS HAT!"
2. "BOB LEANS OUT OF THE DOOR: 'THANKS FOR THE ROUTES, INSPECTOR!'"
3. *(the sack opens: sorted gold bars, smallest to largest)* "AND THE LOOT? STILL SORTED. HEAP SORT NEVER LOSES!"
4. *(a bored Lazy Architect on a rooftop, blueprint in hand)* "SOMEWHERE, THE LAZY ARCHITECT IS ALREADY DRAWING A NEW CITY..."
5. *(title)* "THE END... OR IS IT?"
Credits: game by the two team members, built with C++17 and SFML, algorithms written from scratch.

## 7. Presentation rules (so it feels like one game with D1)

- Same loud comic look as D1's intro: black caption bar on top with typed text, sepia hatched panel below, SKIP in the corner; display fonts and the title logo from D1.
- Heat meter dressed as a **siren / wanted level**; stars drawn as **loot bags**. The numbers and rules do not change.
- One ambient music loop per act (D1's calm ambience, plus synthesised variations using the existing sound code), a siren loop in Acts 2 and 5.
- Every story piece lives in **`levels/story.json`** (text only). A small game-layer `StoryManager` (no SFML) reads it; `gui/` draws it. Adding or editing a line needs no recompilation.
- Accessibility: every cue has text, never colour only; all cutscenes are skippable; keyboard (Space / Esc) works everywhere.

## 8. Build order for Step 4 and 5 (each step ends with tests green, a screenshot check and a commit)

A. `StoryManager` + `levels/story.json` (+ tests: every mission, act and finale line exists, nothing empty). 
B. Comic panel screen (typed captions, SKIP, art by panel) and the **intro comic**.
C. Map as a city route with Bob walking; **act cutscenes**; **mission briefing card**.
D. **Result screen** with Bob's quip, notebook page, loss taunt + hint; heat as siren, stars as loot bags.
E. **Finale comic + credits**; **Bob's Notebook** screen; **Watch Ending** from the menu.
F. Characters (Inspector Vex, the Architect), per-act music, sound effects, the hint button (optional in the spec), polish found while playing.

## 9. Decisions (user, 2026-11-30)

5-panel intro; Inspector Vex and Dispatch; credits "Muzammil Younas" and "Tayyab Ahmed"; keep `assets/kenney/` for the D1 recap panels;
Bob's Notebook screen and the hint button are IN; finale 5 panels; 3 cutscene lines per act.
The exact text is now data in `levels/story.json` (read by `StoryManager`, checked by tests); this file explains the intent.
