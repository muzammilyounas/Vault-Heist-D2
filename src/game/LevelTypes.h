#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "Level.h"

// Each act registers its level types here. Returns nullptr for unknown types.
//   Act 1: traversal, reconstruct, heights, lca, mirror
//   Act 2: bst_search, bst_insert, bst_delete, bst_range   (bst_search + "sorted" = boss)
//   Act 3: avl_badges, avl_rotate, avl_predict, avl_kth, endless
//   Act 4: heap  (mode = build / repair / extract / race / boss)
Box<Level> createAct1Level(const LevelDef& def);
Box<Level> createAct2Level(const LevelDef& def);
Box<Level> createAct3Level(const LevelDef& def);
Box<Level> createAct4Level(const LevelDef& def);

// Endless mode can be resumed from a save file.
struct EndlessSave {
    std::string tree;      // preorder with '#' null markers
    unsigned seed = 1;
    int ops = 0;
    double elapsed = 0;
    double interval = 0;
};
Box<Level> createEndlessFromSave(const LevelDef& def, const EndlessSave& s);
bool endlessState(const Level& l, EndlessSave& out);   // false if l is not Endless

// shared helpers
List<int> seededPermutation(int lo, int hi, unsigned seed);   // all values lo..hi shuffled
std::string joinInts(const List<int>& v, const std::string& sep = " ");
