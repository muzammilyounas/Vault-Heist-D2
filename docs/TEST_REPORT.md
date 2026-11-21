# Vault Heist - Unit Test Report

## Summary

| Item | Value |
|---|---|
| Test runner | `vault_tests` (from-scratch framework in `tests/TestFramework.h`; no STL, no global registry; no GUI linked) |
| Result | **61 test cases passed, 0 failed, 25,533 assertions** |
| Memory checking | Whole suite also run under AddressSanitizer + UndefinedBehaviorSanitizer: no errors, no leaks |
| Validator | Runs inside the tests after every operation (BST order, stored vs recomputed height/size, balance factor, parent links, no cycles/shared nodes, heap property and sorted region) |

## Coverage of Section 9.1

| Area (spec) | Cases covered | Tests |
|---|---|---|
| Traversals | empty, single node, skewed (left and right), full, 20 random trees; recursive == iterative for all four orders | Traversals 1-4 |
| Reconstruction | round trip on 50 random trees for pre+in and post+in; empty input; mismatched/duplicate/inconsistent input rejected | Reconstruction 1-2 |
| BST delete | leaf, one left child, one right child, two children (successor + SWAP_VALUE event), repeated root deletion until empty, missing key | BST 2-6 |
| AVL rotations | LL, RR, LR, RL on insert; deletion with balance factor 0 on the heavy child (both sides); deletion LR/RL; 2,000 random inserts/deletes with full validation; manual rotations and prediction | AVL rotations 1-8 |
| Order statistics | kth and rank compared with a sorted array after each of 400 random operations; out-of-range k; countInRange | Order statistics 1 |
| Duplicates | rejected by BST and AVL, count unchanged, rejection reported in the event log | Duplicates 1 |
| Heap property | after build, insert, extract and heapify on 38 inputs | Heap property 1 |
| Build Max Heap | empty, one element, all duplicates, already a heap (0 swaps), sorted, reverse-sorted, negatives, random; multiset preserved; linear bound on 10,000 sorted values | Build Max Heap 1-2 |
| Extract maximum | each returned value equals the next maximum; the remaining heap is valid after every extraction; extracting from an empty heap throws | Extract maximum 1 |
| Heap Sort | empty, singleton, duplicates, negatives, sorted, reverse-sorted, 30 random arrays, all compared with a trusted reference (our own `sortAsc` from `src/core/Algo.h`); MARK_SORTED and HEAP_SORT_COMPLETE events | Heap Sort 1-2 |

## Additional game-layer tests (beyond Section 9.1)

| Area | What is verified |
|---|---|
| Level files | 20 campaign levels in 4 acts (5 each) load from JSON; the Endless definition is present; next-level order is correct |
| Completable | **every level is won with 3 stars by perfect play** and the step count equals the computed optimal, which proves the optimal values are correct |
| Fail and retry | every level can be failed (alarm full, or time in timed levels), shows 0 stars, and a fresh retry can be won |
| Reproducible | the same seed gives the same vault and the same optimal step count |
| Undo | level snapshots are deep copies: playing on does not change a snapshot, and a snapshot can be played to a win |
| Animation data | ROTATE and HEAP_SWAP events carry snapshots for the animator |
| Scoring | capacity formula, star thresholds, hint cap, rotation penalty (+2 alarm, -50 points), score floor; boss 4.5 has no hints |
| Endless | survives 200 s while repaired, with a BST check after every step; collapses when ignored |
| Save/Load | progress keeps the best result, settings, Endless tree and seed, Sandbox heap; the loaded tree has recomputed heights/sizes; a corrupt saved tree is rejected by the validator |
| Leaderboard | keeps the top 10 sorted, survives save and load |
| Undo by inverse events | every heap operation (build, extract, insert, shrink) is undone exactly from its recorded events, both one operation at a time and a whole 14-step sequence; mismatching events are rejected |
| Cheats (4 tests) | GHOSTMODE adds no alarm (steps, penalties, guard ticks); TIMEFREEZE stops every level timer and then lets time run again; MASTERKEY opens the locked hint and the Heap Sort autopilot; any in-level cheat caps the stars at 1 and survives an undo snapshot |
| Gem shop | prices and currencies, equip rules, and save/load keep a level's stars untouched |
| Spec conformance (7 tests) | each rotation type appears at least twice in Act 3; level 3.4 asks for every case in its level file; boss 2.5 inserts keys 1..n into a corridor of height n; level 3.5 steals exactly the k-th most valuable treasure; Act 1 trees have 6-15 rooms with distinct values; Act 4 covers random, sorted, reverse/already-heap and duplicate inputs and the final door opens only for an ascending array; leaf height = 1 everywhere |
| JSON | nesting, escapes, comments, error reporting |

## GUI tests (Section 9.2 manual checklist)

The GUI layer was also stress-tested automatically: a scripted "monkey" driver fed random
clicks, drags, wheel zooms, typed digits and shortcut keys to the real GUI code for more than
300,000 frames across 20 sessions under AddressSanitizer. It visited the menu, map, briefings,
level screens, result screens, Sandbox, Leaderboard and Settings with no crash or memory
error. The run found and fixed two bugs: an integer overflow when typing a very long number,
and a slow path when bulk-inserting into the Sandbox.

Tick these on your own machine before the demo:

- [ ] Every level, including 4.1-4.5, can be completed, failed and retried
- [ ] Zoom, pan and Fit work on a 200-node tree (Sandbox → BST → type 200 → Random) and stay smooth
- [ ] After Undo, no node or array cell stays at a stale position (the animation is cleared on undo)
- [ ] Tree view and array view stay synchronised during Heap Sort (Sandbox → MaxHeap → Heap Sort, then step with Left/Right)

## Detailed results

| # | Area | Test case | Result | Time (ms) |
|---|---|---|---|---|
| 1 | Traversals | empty tree gives empty lists | PASS | 0 |
| 2 | Traversals | single node | PASS | 0.02 |
| 3 | Traversals | sample tree orders | PASS | 0.01 |
| 4 | Traversals | recursive equals iterative (random, skewed, full) | PASS | 0.12 |
| 5 | Traversals | height, diameter, LCA, paths | PASS | 0.02 |
| 6 | Traversals | mirror and symmetry | PASS | 0 |
| 7 | Reconstruction | round trip pre+in and post+in on random trees | PASS | 0.36 |
| 8 | Reconstruction | empty input and invalid input | PASS | 0.32 |
| 9 | BST | insert keeps ordering, search counts comparisons | PASS | 0 |
| 10 | BST | delete leaf | PASS | 0.02 |
| 11 | BST | delete node with one left child | PASS | 0 |
| 12 | BST | delete node with one right child | PASS | 0 |
| 13 | BST | delete node with two children uses inorder successor | PASS | 0 |
| 14 | BST | delete root repeatedly and delete missing key | PASS | 0.05 |
| 15 | BST | min, max, successor, predecessor, range, kth, lca | PASS | 0.03 |
| 16 | BST | sorted inserts degenerate to height n (Lazy Architect) | PASS | 0.02 |
| 17 | Duplicates | rejected consistently by BST and AVL | PASS | 0 |
| 18 | AVL rotations | LL case (single right rotation) | PASS | 0 |
| 19 | AVL rotations | RR case (single left rotation) | PASS | 0.02 |
| 20 | AVL rotations | LR case (left then right) | PASS | 0 |
| 21 | AVL rotations | RL case (right then left) | PASS | 0.01 |
| 22 | AVL rotations | delete with balance factor 0 on heavy child uses single rotation | PASS | 0 |
| 23 | AVL rotations | deletion LR / RL cases | PASS | 0 |
| 24 | AVL rotations | random inserts/deletes keep every invariant | PASS | 0.91 |
| 25 | AVL rotations | manual rotations and prediction | PASS | 0 |
| 26 | Order statistics | kth and rank agree with a sorted array after every operation | PASS | 1.29 |
| 27 | Heap property | after build, insertion, extraction and heapify | PASS | 0.07 |
| 28 | Build Max Heap | empty, one, duplicates, already-heap, reverse-sorted, random | PASS | 0.11 |
| 29 | Build Max Heap | bottom-up construction is linear (swaps <= n) | PASS | 0.16 |
| 30 | Extract maximum | returns the maximum, rest stays a valid heap | PASS | 0.91 |
| 31 | Heap Sort | matches trusted reference on all input classes | PASS | 0.07 |
| 32 | Heap Sort | events: HEAP_SORT_COMPLETE and MARK_SORTED for each element | PASS | 0.02 |
| 33 | Serialisation | tree preorder with null markers round trip | PASS | 0.15 |
| 34 | Serialisation | heap array plus active size | PASS | 0 |
| 35 | Validator | detects broken invariants | PASS | 0 |
| 36 | Undo | inverse events undo heap operations exactly (single operations and a whole sequence) | PASS | 1.13 |
| 37 | Levels | 20 campaign levels in 4 acts load from JSON | PASS | 0 |
| 38 | Levels | every level is completable with 3 stars by perfect play | PASS | 1.44 |
| 39 | Levels | every level can be failed (alarm full) and retried | PASS | 2.09 |
| 40 | Levels | levels are reproducible from their seed | PASS | 1.22 |
| 41 | Levels | undo snapshots (clone) are independent deep copies | PASS | 1.71 |
| 42 | Levels | events carry snapshots for the animator | PASS | 0.2 |
| 43 | Levels | hint caps stars at 2, penalties reduce stars | PASS | 0.15 |
| 44 | Levels | endless mode: survives while repaired, collapses when ignored | PASS | 15.32 |
| 45 | Save/Load | progress, settings, endless tree and sandbox round trip | PASS | 0.58 |
| 46 | Save/Load | corrupt saved endless tree is rejected by the validator | PASS | 0.08 |
| 47 | Shop | prices, currencies, equip rules, and save/load keep stars untouched | PASS | 0.42 |
| 48 | Leaderboard | keeps top 10 sorted by score | PASS | 0.18 |
| 49 | Scoring | capacity, stars and score formula | PASS | 0 |
| 50 | JSON | parser handles nesting, escapes, comments and errors | PASS | 0.13 |
| 51 | Spec conformance | Act 3 uses every rotation type at least twice (3.2, 3.3) | PASS | 0.42 |
| 52 | Spec conformance | 3.4 asks for every case listed in its level file, in order | PASS | 0.21 |
| 53 | Spec conformance | 2.5 inserts keys 1..n in sorted order: corridor of height n | PASS | 0.11 |
| 54 | Spec conformance | 3.5 steals exactly the k-th most valuable treasure each round | PASS | 0.13 |
| 55 | Spec conformance | Act 1 trees have 6 to 15 rooms; reconstruction values are distinct | PASS | 0.06 |
| 56 | Spec conformance | Act 4 inputs cover random, sorted, reverse/already-heap and duplicates | PASS | 0.01 |
| 57 | Spec conformance | leaf height is 1 everywhere (model, AVL, snapshots) | PASS | 0 |
| 58 | Cheats | GHOSTMODE adds no alarm: steps, penalties and guard ticks | PASS | 0.11 |
| 59 | Cheats | TIMEFREEZE stops every level timer, then lets time run again | PASS | 0.23 |
| 60 | Cheats | MASTERKEY opens the locked hint and the Heap Sort autopilot | PASS | 0.03 |
| 61 | Cheats | in-level cheats cap the stars at 1 and survive an undo snapshot | PASS | 0.01 |
