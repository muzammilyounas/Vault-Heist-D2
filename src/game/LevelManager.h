#pragma once
#include <memory>
#include <string>
#include <vector>
#include "Level.h"

// ---------------------------------------------------------------------------
// LevelManager - loads level definitions from JSON files in the levels folder
// (every *.json file is read; see docs/ADDING_LEVELS.md), keeps them ordered
// by act and position, and creates playable Level objects.
// ---------------------------------------------------------------------------
class LevelManager {
public:
    // Loads all *.json files in dir. Returns false and fills error on failure.
    bool loadFolder(const std::string& dir, std::string& error);
    bool loadFile(const std::string& path, std::string& error);

    const std::vector<LevelDef>& campaign() const { return campaign_; }
    const LevelDef* find(const std::string& id) const;
    const LevelDef* next(const std::string& id) const;     // nullptr after the last level
    const LevelDef* endless() const { return endless_.empty() ? nullptr : &endless_[0]; }
    std::vector<int> acts() const;
    std::string actTitle(int act) const;
    std::vector<const LevelDef*> levelsOfAct(int act) const;

    std::unique_ptr<Level> create(const std::string& id) const;

private:
    std::vector<LevelDef> campaign_;
    std::vector<LevelDef> endless_;
    void sortCampaign();
};
