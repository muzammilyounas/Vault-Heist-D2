#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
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

    const List<LevelDef>& campaign() const { return campaign_; }
    const LevelDef* find(const std::string& id) const;
    const LevelDef* next(const std::string& id) const;     // nullptr after the last level
    const LevelDef* endless() const { return endless_.empty() ? nullptr : &endless_[0]; }
    List<int> acts() const;
    std::string actTitle(int act) const;
    List<const LevelDef*> levelsOfAct(int act) const;

    Box<Level> create(const std::string& id) const;

private:
    List<LevelDef> campaign_;
    List<LevelDef> endless_;
    void sortCampaign();
};
