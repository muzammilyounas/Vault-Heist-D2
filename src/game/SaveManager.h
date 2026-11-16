#pragma once
#include <string>
#include <utility>
#include <vector>
#include "LevelTypes.h"

// ---------------------------------------------------------------------------
// SaveManager (Section 8). Plain-text save file:
//   VAULTHEIST_SAVE 1
//   level <id> <stars> <bestScore>
//   setting speed <x>
//   endless_seed <seed>
//   endless_state <ops> <elapsed> <interval>
//   endless_tree <preorder with # null markers>
//   sandbox_type <Binary|BST|AVL|MaxHeap>
//   sandbox_tree <preorder with # null markers>
//   sandbox_heap <arraySize> <heapSize> v0 v1 ...
// AVL height / size are never stored: they are recomputed on load and the
// validator runs before a loaded game starts.
// ---------------------------------------------------------------------------
struct LevelProgress {
    std::string id;
    int stars = 0;
    int best = 0;
};

class SaveManager {
public:
    explicit SaveManager(const std::string& path) : path_(path) {}

    bool load();               // false if missing / corrupt (progress stays empty)
    bool save() const;

    int stars(const std::string& id) const;
    int best(const std::string& id) const;
    // keeps the best stars / score
    void record(const std::string& id, int stars, int score);
    int totalStars() const;
    const std::vector<LevelProgress>& progress() const { return progress_; }

    double speed = 1.0;
    bool hasEndless = false;
    EndlessSave endless;
    std::string sandboxType = "BST";
    std::string sandboxTree;
    std::string sandboxHeap;
    std::string lastError;

private:
    std::string path_;
    std::vector<LevelProgress> progress_;
};
