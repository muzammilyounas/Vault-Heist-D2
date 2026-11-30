#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>

// ---------------------------------------------------------------------------
// SaveManager - plain-text progress file:
//   VAULT_ESCAPE_SAVE 1
//   level <id> <stars>
// Only the best star count of every level is stored.  A level is unlocked when the level before it has at least one star.
// ---------------------------------------------------------------------------
struct LevelProgress {
    std::string id;
    int stars = 0;
};

class SaveManager {
public:
    explicit SaveManager(const std::string& path) : path_(path) {}
    bool load();                       // false if missing / corrupt (progress stays empty)
    bool save() const;
    int stars(const std::string& id) const;
    void record(const std::string& id, int stars);       // keeps the best result
    int totalStars() const;
    const List<LevelProgress>& progress() const { return progress_; }
    void reset() { progress_.clear(); }

private:
    std::string path_;
    List<LevelProgress> progress_;
};
