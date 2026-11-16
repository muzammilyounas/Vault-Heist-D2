#pragma once
#include <memory>
#include <string>
#include "Level.h"

// Each act registers its level types here. Returns nullptr for unknown types.
//   Act 1: traversal, reconstruct, heights, lca, mirror
//   Act 2: bst_search, bst_insert, bst_delete, bst_range   (bst_search + "sorted" = boss)
//   Act 3: avl_badges, avl_rotate, avl_predict, avl_kth, endless
//   Act 4: heap  (mode = build / repair / extract / race / boss)
std::unique_ptr<Level> createAct1Level(const LevelDef& def);
std::unique_ptr<Level> createAct2Level(const LevelDef& def);
std::unique_ptr<Level> createAct3Level(const LevelDef& def);
std::unique_ptr<Level> createAct4Level(const LevelDef& def);

// Endless mode can be resumed from a save file.
struct EndlessSave {
    std::string tree;      // preorder with '#' null markers
    unsigned seed = 1;
    int ops = 0;
    double elapsed = 0;
    double interval = 0;
};
std::unique_ptr<Level> createEndlessFromSave(const LevelDef& def, const EndlessSave& s);
bool endlessState(const Level& l, EndlessSave& out);   // false if l is not Endless

// shared helpers
std::vector<int> seededPermutation(int lo, int hi, unsigned seed);   // all values lo..hi shuffled
std::string joinInts(const std::vector<int>& v, const std::string& sep = " ");
