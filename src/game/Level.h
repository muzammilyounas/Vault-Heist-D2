#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "../model/AVLTree.h"
#include "../model/BST.h"
#include "../model/BinaryTree.h"
#include "../model/EventLog.h"
#include "../model/MaxHeap.h"
#include "Cheats.h"
#include "Json.h"
#include "ScoreSystem.h"

// ---------------------------------------------------------------------------
// Level logic layer. A Level owns its model objects, receives abstract input
// (click node, drag node, click array cell, press button, type a number) and
// reacts by calling model operations. It knows nothing about SFML: the GUI
// reads tree()/heap(), decorate(), info lines and the EventLog of the last
// action, and draws them. This makes every level playable headlessly (the
// auto-play test drives each level to completion with autoStep()).
// ---------------------------------------------------------------------------

struct LevelDef {
    std::string id;          // "2.3"
    int act = 1;
    int order = 0;           // position inside the act
    std::string actTitle;
    std::string title;
    std::string mission;
    std::string concept_;
    std::string type;        // which Level class (see LevelFactory)
    unsigned seed = 1;
    Json params;             // the whole JSON object (type-specific keys)
};

// Named integer constants instead of enums (course rule: no enums).
struct LevelStatus { static constexpr int Playing = 0, Won = 1, Lost = 2; };
struct ViewKind { static constexpr int Tree = 0, Heap = 1; };

// Visual role of a room / array cell. The renderer maps each to a colour AND
// an icon/outline/text so colour is never the only signal.
struct Mark {
    static constexpr int None = 0, Visited = 1, Current = 2, Target = 3, Skipped = 4, Selected = 5, Done = 6,
                         Wrong = 7, Result = 8, Balanced = 9, Warning = 10, Violation = 11, Hidden = 12;
};

struct NodeDecor {
    int mark = Mark::None;          // a Mark constant
    bool hideValue = false;      // draw "?" instead of the value
    std::string badge;           // small text under the room (e.g. "h=3", "bf=+2")
    int badgeMark = Mark::None;     // colour of the badge (a Mark constant)
};

// An empty child position the player can click (BST insert levels).
struct GhostSlot {
    int parentId;
    int side;                    // 0 = left, 1 = right
};

// Anything that can describe how a room / array cell should look (levels, the
// Sandbox). The renderer asks this interface instead of holding a callback.
class DecorSource {
public:
    virtual ~DecorSource() = default;
    virtual NodeDecor decorate(int nodeIdOrIndex) const = 0;
};

struct Hint {
    std::string text;
    List<int> nodes;      // node ids (tree) or indices (heap) to flash
};

class Level : public DecorSource {
public:
    LevelDef def;
    ScoreState score;
    int status = LevelStatus::Playing;  // a LevelStatus constant
    std::string message;               // feedback for the last action
    bool messageIsError = false;
    std::string winText;               // cut-scene / completion text
    EventLog log;                      // events produced by the last action
    bool hintsAllowed = true;
    bool timed = false;                // uses update(dt)
    double elapsed = 0;                // seconds played
    unsigned logVersion = 0;           // bumped whenever `log` is restarted (GUI re-animates)

    Level() { log.captureSnapshots = true; }   // levels are small: always keep snapshots
    virtual ~Level() = default;
    virtual Box<Level> clone() const = 0;

    // ---- what to draw ------------------------------------------------------
    virtual int view() const { return ViewKind::Tree; }
    virtual const BinaryTree* tree() const { return nullptr; }
    virtual const MaxHeap* heap() const { return nullptr; }
    NodeDecor decorate(int /*nodeIdOrIndex*/) const override { return {}; }
    virtual std::string objective() const = 0;
    virtual List<std::string> info() const { return {}; }      // extra lines (sequences, queue...)
    virtual List<std::string> buttons() const { return {}; }   // level-specific actions
    virtual List<GhostSlot> ghosts() const { return {}; }
    virtual List<int> tokens() const { return {}; }            // draggable value tokens
    virtual bool wantsNumber() const { return false; }               // show the number box
    virtual std::string numberPrompt() const { return ""; }
    virtual int selected() const { return -1; }                      // selected node / cell
    virtual bool showHeights() const { return false; }               // hover tooltip extras
    virtual bool allowsDrag() const { return false; }                // node-to-parent rotations

    // ---- input -------------------------------------------------------------
    virtual void clickNode(int /*id*/) {}
    virtual void dragNode(int /*fromId*/, int /*toId*/) {}
    virtual void clickCell(int idx) { clickNode(idx); }
    virtual void clickGhost(int /*parentId*/, int /*side*/) {}
    virtual void pressButton(const std::string& /*label*/) {}
    virtual void enterNumber(int /*n*/) {}
    virtual void dropToken(int /*tokenIndex*/, int /*slotNodeId*/) {}
    virtual void update(double dt) { elapsed += dt; }

    // ---- help / automation -------------------------------------------------
    virtual Hint hint() const = 0;
    // Perform one correct action (used by the Auto button and the auto-play test).
    // Returns false if nothing could be done.
    virtual bool autoStep() = 0;

    void useHint() { if (hintsAllowed) score.hintUsed = true; }
    // call at the start of every input handler
    void beginAction() { ++logVersion; log.clear(); message.clear(); messageIsError = false; }
    // a level played with an in-level cheat earns at most one star
    int stars() const { int s = score.stars(status == LevelStatus::Won); return cheat.used && s > 1 ? 1 : s; }

    // ---- cheat codes (see Cheats.h) ------------------------------------------------------------
    CheatEffects cheat;
    bool ghost() const { return cheat.ghostLeft > 0; }                       // no alarm increases while true
    double timeScale() const { return cheat.freezeLeft > 0 ? 0.0 : 1.0; }    // multiply dt before update(): 0 = time frozen
    void tickCheats(double dt) {                                              // real-time countdown of the temporary cheats
        cheat.ghostLeft = cheat.ghostLeft > dt ? cheat.ghostLeft - dt : 0;
        cheat.freezeLeft = cheat.freezeLeft > dt ? cheat.freezeLeft - dt : 0;
    }
    void activateCheat(int code);                                             // Ghost / Master / Eye / Freeze (OpenAll belongs to the app)
    void restoreCheat(const CheatEffects& c) { cheat = c; if (cheat.master) hintsAllowed = true; }   // after an undo snapshot is restored
    virtual int finalScore() const { return score.score(status == LevelStatus::Won); }
    virtual bool isEndless() const { return false; }

protected:
    void step(int n = 1);
    void penalty(int alarm, int points, const std::string& why);
    void win(const std::string& text = "");
    void lose(const std::string& why);
    void note(const std::string& m) { message = m; messageIsError = false; }
    void addEvent(int t, int a = -1, int b = -1, int c = 0, int d = 0, const std::string& text = "");
    virtual void relink() {}           // re-point model logs after copying

    template <class D> friend class LevelImpl;
};

// CRTP helper: gives every level a correct deep clone() for undo snapshots.
template <class D>
class LevelImpl : public Level {
public:
    Box<Level> clone() const override {
        auto c = makeBox<D>(static_cast<const D&>(*this));
        c->relink();
        return c;
    }
};

// ---------------------------------------------------------------------------
Box<Level> createLevel(const LevelDef& def);
