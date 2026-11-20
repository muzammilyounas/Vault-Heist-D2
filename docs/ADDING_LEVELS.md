# How to add a new level

Levels are data, not code. At startup the game reads the files **`levels/act1.json`, `act2.json`, …
`act99.json`** (missing numbers are skipped), so adding a level needs no recompilation. A new act
is a new file with the next number, e.g. `levels/act5.json`.

## 1. File format

```json
{
  "act": 2,
  "actTitle": "The Sorted Wing",
  "levels": [
    { "id": "2.6", "title": "Night Shift", "type": "bst_search", "seed": 9001,
      "nodes": 15, "targets": 4,
      "mission": "Text shown in the briefing.",
      "concept": "Short concept line shown on the map card." }
  ]
}
```

| Key | Required | Meaning |
|---|---|---|
| `id` | yes | Unique id, shown on the map (e.g. `"2.6"`) |
| `type` | yes | Which mechanic to use (table below) |
| `seed` | yes | Random seed: the same seed always builds the same vault, so results are reproducible and gradable |
| `title`, `mission`, `concept` | no | Text for the map card and briefing |
| `order` | no | Position inside the act (defaults to file order) |
| `act` | no | Overrides the file's act number |
| `endless: true` | no | Puts the level in Endless mode instead of the campaign |

You never write the optimal step count or the alarm capacity. The model computes them from
the generated vault.

## 2. Level types and their parameters

| `type` | Act | Parameters (defaults) |
|---|---|---|
| `traversal` | 1 | `nodes` (7), `orders`: any of `preorder`, `inorder`, `postorder`, `levelorder` |
| `reconstruct` | 1 | `nodes` (7), `modes`: `pre_in` and/or `post_in` (one round each) |
| `heights` | 1 | `nodes` (8) |
| `lca` | 1 | `nodes` (10), `rounds` (2) |
| `mirror` | 1 | `nodes` (9) |
| `bst_search` | 2 | `nodes` (10), `targets` (3). Boss: `sorted: true`, `target`, `shrinkEvery` (s), `shrinkDelay` (s) |
| `bst_insert` | 2 | `nodes` (8), `inserts` (3) |
| `bst_delete` | 2 | `nodes` (11), `cases`: list of 1 = leaf, 2 = one child, 3 = two children |
| `bst_range` | 2 | `nodes` (13), `fromRank`, `toRank`: positions in sorted order that bound the range |
| `avl_badges` | 3 | `nodes` (11), `minUnbalanced` (3) |
| `avl_rotate` | 3 | `nodes` (6), `cases`: list of `LL`/`RR`/`LR`/`RL`, `double` (false) to require identifying the case first |
| `avl_predict` | 3 | `nodes` (5), `cases`: list of `None`/`LL`/`RR`/`LR`/`RL` the deliveries should trigger |
| `avl_kth` | 3 | `nodes` (15), `ks`: "k-th most valuable" targets, `deliveries`: keys inserted between rounds |
| `endless` | - | `nodes` (5), `interval` (6 s), `minInterval` (1.5 s), `ramp` (0.93) |
| `heap` | 4 | `mode`: `build` / `repair` / `extract` / `race` / `boss`; `size` (9); `input`: `random`, `sorted`, `reverse` or `dups`; or a fixed `array`: [..]; `rounds` (repair), `extractions` (extract), `tick` (race, seconds per +1 alarm) |

## 3. Steps

1. Open the act file, e.g. `levels/act2.json`, or create `levels/act5.json` (the file name must be
   `act<number>.json`) with a new `act` and `actTitle`. New acts appear as a new column on the campaign map.
2. Add a level object with a unique `id`, a `type` and a `seed`.
3. Start the game. If a file is malformed or a `type` is unknown, the main menu shows the
   file name and the reason in a red box, and no level from that file is loaded.
4. Optional: run `vault_tests`. The auto-play test loads the folder and checks that every
   campaign level can be won with 3 stars and can be failed. The test also expects 20 campaign
   levels, so update that number in `tests/test_game.cpp` if you add campaign levels.

Tip: to make a level harder, raise `nodes`/`size` or pick a seed that gives a deeper tree.
Because the optimal step count is computed, the alarm capacity scales automatically.
