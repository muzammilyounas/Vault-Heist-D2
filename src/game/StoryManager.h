#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "LevelManager.h"

// ---------------------------------------------------------------------------
// StoryManager: the TEXT of the story (intro comic, act cutscenes, mission briefings, win quips, Bob's Notebook, loss taunts, finale,
// credits), read from levels/story.json.  No SFML here: the GUI only asks for strings and draws them, so adding or editing a line needs
// no recompilation.  The story is optional: the game plays without it when the file is missing (the GUI then skips every story screen).
// ---------------------------------------------------------------------------
struct NotebookPage {
    std::string algorithm, rule, complexity;
};

struct MissionStory {
    std::string id;           // "2.1"
    std::string bob;          // Bob's briefing line
    std::string dispatch;     // Dispatch's briefing line
    std::string win;          // win quip shown on the result screen
    NotebookPage page;        // the notebook page stamped after the mission
};

struct ActStory {
    int act = 0;
    List<std::string> cutscene;      // caption lines shown the first time the act is entered
    std::string taunt;               // Inspector Vex's line when the player is caught in this act
};

class StoryManager {
public:
    static constexpr size_t kMaxCaption = 90;      // longest caption that fits the caption bar of the comic screens

    bool loadFile(const std::string& path, std::string& error);
    bool loaded() const { return loaded_; }

    const List<std::string>& flashback() const { return flashback_; }     // "Previously, in the Living Vault ..." (the heist of Deliverable 1)
    const List<std::string>& intro() const { return intro_; }
    const List<std::string>& finale() const { return finale_; }
    const List<std::string>& creditLines() const { return credits_; }
    const std::string& creditTitle() const { return creditTitle_; }
    const ActStory* act(int n) const;                          // nullptr when the act has no story
    const MissionStory* mission(const std::string& id) const;  // nullptr when the mission has no story
    const List<MissionStory>& missions() const { return missions_; }

    // Cross-check with the campaign: every mission and act has its story, nothing is empty or too long.  Returns "" when everything is fine,
    // otherwise a description of the first problem (used by the tests and shown in the log at start-up).
    std::string check(const LevelManager& levels) const;

private:
    bool loaded_ = false;
    List<std::string> flashback_, intro_, finale_, credits_;
    std::string creditTitle_;
    List<ActStory> acts_;
    List<MissionStory> missions_;
};
