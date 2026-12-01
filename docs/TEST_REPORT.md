# Vault Heist: The Escape Network - Test Report

**Result: 60 passed, 0 failed, 975 assertions.**

Every test runs headless (no GUI). "Expected" / "Actual" list the values of the equality checks of the test; tests that
validate with the independent Validator (invariants such as V-1 edges, topological order, flow conservation) pass only if the
Validator accepts the result.

| # | Area | Test case | Input | Expected | Actual | Result |
|---|---|---|---|---|---|---|
| 1 | Containers | Queue is FIFO and wraps around | push 0..19, pop 10, push 20..29 | 0; 1; 2; 3; 4; 5; 6; 7; 8; 9; 20; 10; 11; 12; 13; 14; 15; 16; 17; 18; 19 | 0; 1; 2; 3; 4; 5; 6; 7; 8; 9; 20; 10; 11; 12; 13; 14; 15; 16; 17; 18; 19 | PASS |
| 2 | Containers | Stack is LIFO | push 0..4, pop twice | 4; 4; 3; 3 | 4; 4; 3; 3 | PASS |
| 3 | Containers | MinHeap pops in nondecreasing order | 9 values with a duplicate | validator accepts | accepted | PASS |
| 4 | Containers | Union-Find merges and counts sets | 6 elements, 3 unions, 1 repeat | 3 | 3 | PASS |
| 5 | BFS/DFS | BFS on a connected graph | 6 vertices, 6 edges, source A | [0,1,2,3,4,5]; 4; 2 | [0,1,2,3,4,5]; 4; 2 | PASS |
| 6 | BFS/DFS | BFS on a disconnected graph / single vertex | 2 components + isolated vertex; 1 vertex | [0,1]; -1; [0] | [0,1]; -1; [0] | PASS |
| 7 | BFS/DFS | DFS order and validity | same graph, source A; disconnected source C | [0,1,3,2,4,5]; [2,3] | [0,1,3,2,4,5]; [2,3] | PASS |
| 8 | BFS/DFS | Directed edges are respected | A->B, C->B from A | [0,1] | [0,1] | PASS |
| 9 | Components/cycle | Connected components | 7 vertices, 3 edges | 4; true; false; 4 | 4; true; false; 4 | PASS |
| 10 | Components/cycle | Cycle detection: tree / triangle / parallel edges | tree; triangle+edge; 2 parallel edges | false; true; 3; true | false; true; 3; true | PASS |
| 11 | Dijkstra | Several candidate paths | 5 vertices, source A, target E | 3; 4; 7; [0,2,1,3,4] | 3; 4; 7; [0,2,1,3,4] | PASS |
| 12 | Dijkstra | Unreachable vertex and zero-weight edge | weight 0 edge, D->C only, E isolated | 0; 3; 1000000000; 1000000000; 0 | 0; 3; 1000000000; 1000000000; 0 | PASS |
| 13 | Dijkstra | Rejects negative weights | edge B->C = -2 | true | true | PASS |
| 14 | Bellman-Ford | Negative edge without negative cycle | 5 vertices, edge weight -4 | false; 2; 7; 4; -2; -4 | false; 2; 7; 4; -2; -4 | PASS |
| 15 | Bellman-Ford | Reachable negative cycle detected | B->C->B costs -2 | true; 2 | true; 2 | PASS |
| 16 | Bellman-Ford | Unreachable negative cycle is not reported | cycle D<->E, source A | false; 4; 1000000000 | false; 4; 1000000000 | PASS |
| 17 | MST | Kruskal and Prim agree | 6 vertices, 9 edges | 13; 5; true; 13 | 13; 5; true; 13 | PASS |
| 18 | MST | Equal-weight edges | 5 vertices, all weights 3 | 12; 12 | 12; 12 | PASS |
| 19 | MST | Disconnected graph gives a forest | 2 components | false; 2; 6; 6 | false; 2; 6; 6 | PASS |
| 20 | Topological sort | DAG with several valid orders | 6 vertices, 6 directed edges | false | false | PASS |
| 21 | Topological sort | Directed cycle is reported | B->C->D->B | true; 1; true | true; 1; true | PASS |
| 22 | Bipartite | Tree and even cycle | 5-vertex tree; 6-cycle | true; true | true; true | PASS |
| 23 | Bipartite | Odd cycle is not bipartite | 5-cycle; triangle component | false; 0; false | false; 0; false | PASS |
| 24 | Bridges | Path graph | A-B-C-D-E | 4; [1,2,3] | 4; [1,2,3] | PASS |
| 25 | Bridges | Simple cycle has no cut vertex | 5-cycle | 0; 0 | 0; 0 | PASS |
| 26 | Bridges | Barbell graph and parallel edges | 2 triangles joined, pendant vertex | 2; [2,3,5]; 0 | 2; [2,3,5]; 0 | PASS |
| 27 | Max flow | Classic network (value 23) | 6 vertices, 9 capacity edges | 23; 23 | 23; 23 | PASS |
| 28 | Max flow | Needs reverse residual edges | 4 vertices, unit capacities | 2 | 2 | PASS |
| 29 | Max flow | No path from source to sink | sink unreachable | 0 | 0 | PASS |
| 30 | Randomized | Dijkstra vs Floyd-Warshall, Kruskal vs Prim vs brute force | 60 random graphs | 0; 3; 2; 14; 13; 5; 20; 11; 3; 16; 3; 5; 2; 5; 6; 9; 20; 1; 5; 2; 6; 3 | 0; 3; 2; 14; 13; 5; 20; 11; 3; 16; 3; 5; 2; 5; 6; 9; 20; 1; 5; 2; 6; 3 | PASS |
| 31 | Randomized | Bridges, topo order, bipartite, flow validated | 60 random rounds | false; false; false; false; false; false; false; false; false; false; false | false; false; false; false; false; false; false; false; false; false; false | PASS |
| 32 | Evidence | Recorded steps show real state changes | Dijkstra with step recording | 7; [0,3,1,4,7] | 7; [0,3,1,4,7] | PASS |
| 33 | Story | story.json is complete and matches the campaign | levels/story.json + 10 missions | 3; 5; 5; 10 | 3; 5; 5; 10 | PASS |
| 34 | Story | Lookups by mission id and act number | mission 2.2 / 5.2 / 9.9, act 2 / 5 / 6 | Bellman-Ford; O(V*E^2).; 1; VEX: | Bellman-Ford; O(V*E^2).; 1; VEX: | PASS |
| 35 | Story | Missing or incomplete story files are reported | no file; 3-panel intro | validator accepts | accepted | PASS |
| 36 | Campaign | Five acts, ten missions, correct order | levels/act1..5.json | 10; 5; 1.1; 5.2; 2; 1.2 | 10; 5; 1.1; 5.2; 2; 1.2 | PASS |
| 37 | Campaign | Perfect play clears every mission with 3 stars | 10 levels, autoPlay | 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3 | 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3; 1; 0; 3 | PASS |
| 38 | Campaign | Run (guided) clears every mission but earns 1 star | 10 levels, run() | 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1 | 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1; 1 | PASS |
| 39 | Campaign | Restart restores the initial state | level 2.1 after 2 steps | 0; 0; Click the UNSETTLED vertex with the smallest tentative distance. The game relaxes... | 0; 0; Click the UNSETTLED vertex with the smallest tentative distance. The game relaxes... | PASS |
| 40 | Scoring | Heat capacity formula and star rules | ScoreState with route / selection budgets | 17; 13; 3; 2; 1; 1; 1; 0; 10; 3; 2; 1; 0 | 17; 13; 3; 2; 1; 1; 1; 0; 10; 3; 2; 1; 0 | PASS |
| 41 | Scoring | Dijkstra heat equals route cost, capacity ceil(1.5x)+2 | level 2.1 | true; 19; 31; 19; 19; 3 | true; 19; 31; 19; 19; 3 | PASS |
| 42 | Scoring | Mistakes cost heat and stars | 2.1: 1 and 2 wrong clicks | 1; 2; 1; 2; 1 | 1; 2; 1; 2; 1 | PASS |
| 43 | Scoring | Wrong street in the route phase is a mistake | 2.1 route click on a non-neighbour | 1; 2 | 1; 2 | PASS |
| 44 | Scoring | Exhausted heat budget loses the level | 3.1 rejecting every edge | 2; 0; 0 | 2; 0; 0 | PASS |
| 45 | Missions | 1.1 representation questions | wrong then right answers | 1; 1; 2 | 1; 1; 2 | PASS |
| 46 | Missions | 1.2 BFS / DFS follow the real algorithms | BFS order from the algorithm module | 1; 1; 2; 1 | 1; 1; 2; 1 | PASS |
| 47 | Missions | 2.2 negative weights are never changed | level 2.2, both rounds | 1; 3; 6; 7; 8; 5; -4; -3; 9; -2; 7; -2; -1; 2 | 1; 3; 6; 7; 8; 5; -4; -3; 9; -2; 7; -2; -1; 2 | PASS |
| 48 | Missions | 2.2 pass prediction and cycle question | wrong prediction, wrong cycle answer | 1; 2 | 1; 2 | PASS |
| 49 | Missions | 3.1 Kruskal decisions end at MST weight 39 | wrong Reject then perfect play | 1; 1; 39; 39 | 1; 1; 39; 39 | PASS |
| 50 | Missions | 3.2 Prim rejects non-crossing and non-cheapest edges | edges E-F and A-C | 1; 2; 1 | 1; 2; 1 | PASS |
| 51 | Missions | 4.1 topological sort rules | C before its prerequisites; Impossible on a DAG | 1; 2; 1 | 1; 2; 1 | PASS |
| 52 | Missions | 4.2 bipartite rules | Not bipartite on a bipartite graph; empty submit | 1; 2; 1 | 1; 2; 1 | PASS |
| 53 | Missions | 5.1 bridges submit and assist cap | wrong selection, reveal, correct | 1; true; 1; 1 | 1; true; 1; 1 | PASS |
| 54 | Missions | 5.2 flow path rules (shortest augmenting path) | A-B-D-F, then a 5-edge path | 1; 2; 2; 12/16; 1 | 1; 2; 2; 12/16; 1 | PASS |
| 55 | Missions | 5.2 a longer augmenting path is refused | A-B-D-C-E-F | 1; 0/16 | 1; 0/16 | PASS |
| 56 | Cheats | Ghost mode freezes heat, smoke bomb resets it, both cap the stars | 3.1 and 2.1 | 0; 0; 0; 2; 1; 1 | 0; 0; 0; 2; 1; 1 | PASS |
| 57 | Save | Act intro slide is remembered once per act | act 2 seen, reload, reset | validator accepts | accepted | PASS |
| 58 | Save | Gem shop: buy, equip, save and reload | 6 stars, outfit | 1; 6; 2; 0; 2; 1; 3 | 1; 6; 2; 0; 2; 1; 3 | PASS |
| 59 | Save | Progress file round trip | 3 records, reload | 2; 3; 0; 5 | 2; 3; 0; 5 | PASS |
| 60 | Evidence | State panel and history change during a run | 2.1 steps | validator accepts | accepted | PASS |
