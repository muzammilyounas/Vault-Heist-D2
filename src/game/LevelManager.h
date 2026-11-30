#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "Level.h"

// ---------------------------------------------------------------------------
// LevelManager - loads the ten predefined missions (their graphs, instructions and reference outcomes) from the JSON files
// levels/act1.json ... act5.json, keeps them ordered by act and position, and creates playable Level objects.
// ---------------------------------------------------------------------------
class LevelManager {
public:
    bool loadFolder(const std::string& dir, std::string& error);
    bool loadFile(const std::string& path, std::string& error);

    const List<LevelDef>& campaign() const { return campaign_; }
    const LevelDef* find(const std::string& id) const;
    const LevelDef* next(const std::string& id) const;     // nullptr after the last level
    int indexOf(const std::string& id) const;              // position in the campaign, -1 if unknown
    List<int> acts() const;
    std::string actTitle(int act) const;
    List<const LevelDef*> levelsOfAct(int act) const;
    Box<Level> create(const std::string& id) const;

private:
    List<LevelDef> campaign_;
};
