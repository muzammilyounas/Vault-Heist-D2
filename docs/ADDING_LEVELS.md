# Adding or editing levels

**Levels** are JSON files, `levels/act1.json` ... `act5.json`:

```
{ "act": 2, "actTitle": "...", "levels": [ { "id": "2.1", "title": "...", "type": "dijkstra", "mission": "...", "concept": "...",
    "source": 0, "target": 7, "seed": 1, "heatBudget": 10, "penalty": 2,
    "vertices": [ {"label": "A", "x": 100, "y": 300}, ... ],
    "edges":    [ {"from": 0, "to": 1, "weight": 4, "capacity": 0, "directed": false}, ... ] } ] }
```

* Coordinates are in a fixed 1000 x 600 space (the renderer scales them uniformly; no zoom or pan). `from` / `to` are vertex indices.
* `type` selects the Level class (`createLevel` in `src/game/Level.cpp`): `representation`, `traversal`, `dijkstra`, `bellmanford`, `kruskal`, `prim`,
  `topo`, `bipartite`, `bridges`, `flow`.
* Multi-round missions (2.2, 4.1, 4.2) have a `rounds` array; each round holds its own `vertices`, `edges`, `source` and `target` instead of the top-level lists.
* Route missions (Dijkstra) get their heat capacity from the formula `ceil(1.5 x optimal cost) + 2`; the other missions use `heatBudget` (heat added by one mistake: `penalty`).
* Optimal answers are always computed by the algorithms, never typed in. Adding a level of an existing type needs no recompilation; update the expected level count in `tests/test_game.cpp`.

**Story text** lives in `levels/story.json`: `flashback` (3 captions), `intro` (5), `finale` (5), `credits` {title, lines}, `acts` (one entry per act: `act`, one `cutscene` caption,
a `taunt`) and `missions` (one entry per mission id: `bob`, `dispatch`, `win`, `notebook` {algorithm, rule, complexity with an `O( )` bound}). The tests call `StoryManager::check`,
which verifies these counts and lengths. The game also runs without `story.json`: every story screen is then skipped.

Run the tests after editing (see the README); `python3 tools/dev/check_layout.py` checks that no street runs through a district or label.
