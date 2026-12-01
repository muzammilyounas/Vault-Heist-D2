#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "../model/Graph.h"
#include "../model/GraphAlgorithms.h"
#include "../model/Marks.h"
#include "../model/Validator.h"
#include "Json.h"
#include "ScoreSystem.h"
#include "Cheats.h"

// ---------------------------------------------------------------------------
// Level logic layer.  A Level owns its graph and the state of one mission, receives abstract input (click a vertex, click an edge,
// press a button) and reacts.  It knows nothing about SFML: the GUI reads graph(), vertexMark()/edgeMark(), the badges and panel()
// and draws them.  Every level can be played headlessly (tests drive each one to completion with autoPlay()).
// A level is cleared only when the result meets the objective AND passes the Validator.
// ---------------------------------------------------------------------------
struct LevelDef {
    std::string id;          // "2.1"
    int act = 1;
    int order = 0;           // position inside the act
    std::string actTitle;
    std::string title;
    std::string mission;
    std::string concept_;
    std::string type;        // which Level class (see createLevel)
    Json params;             // the whole JSON object of the level (graphs, source, target ...)
};

// Named integer constants instead of enums (course rule: no enums).
struct LevelStatus { static constexpr int Playing = 0, Won = 1, Lost = 2; };

class Level {
public:
    LevelDef def;
    ScoreState score;
    int status = LevelStatus::Playing;      // a LevelStatus constant
    std::string message;                    // feedback for the last action
    bool messageIsError = false;
    std::string winText;                    // explanation shown on the result view
    std::string reference;                  // the reference answer shown on the result view
    List<std::string> history;              // execution record: every action and its effect (used by the evidence report)
    int actions = 0;                        // player / step actions performed

    virtual ~Level() = default;

    // ---- what to draw ------------------------------------------------------------------------------------------------
    virtual const Graph& graph() const = 0;
    virtual int vertexMark(int v) const { (void)v; return Mark::None; }
    virtual int edgeMark(int e) const { (void)e; return Mark::None; }
    virtual std::string vertexBadge(int v) const { (void)v; return ""; }           // small text under a vertex (distance, in-degree ...)
    virtual std::string edgeBadge(int e) const;                                    // text on an edge (default: its weight)
    virtual int startVertex() const { return -1; }                                 // the Vault District (drawn with a marker)
    virtual int goalVertex() const { return -1; }                                  // the Airfield
    virtual std::string objective() const = 0;
    virtual std::string phaseTitle() const { return ""; }
    virtual List<std::string> panel() const = 0;                                   // the state panel: queue, stack, tables ...
    virtual List<std::string> buttons() const { return List<std::string>(); }      // level-specific buttons
    virtual int roundNumber() const { return 0; }                                  // 1-based round of a multi-round level, 0 = single

    // ---- input -------------------------------------------------------------------------------------------------------
    virtual void clickVertex(int v) { (void)v; }
    virtual void clickEdge(int e) { (void)e; }
    virtual void pressButton(const std::string& label) { (void)label; }

    // ---- guided run ---------------------------------------------------------------------------------------------------
    // Step: the game performs the next correct player decision (an ASSIST: the level is then capped at one star).
    bool step();
    // Run: step until the level is finished.
    void run();
    // The perfect player: the same decision, but not counted as an assist (used by the unit tests and the evidence report).
    bool autoPlay() { return status == LevelStatus::Playing ? correctMove() : false; }

    int stars() const { return score.stars(status == LevelStatus::Won); }

    // ---- cheat codes (Cheats.h): Ghost / Smoke only; OPENALL belongs to the app.  Either one caps the mission at 1 star.
    bool smokeUsed = false;
    void activateCheat(int code);
    void tickCheats(double dt) { score.tickCheats(dt); }

protected:
    virtual bool correctMove() = 0;
    void mistake(const std::string& why);
    void checkHeat();                       // Lost when the heat meter is full
    void note(const std::string& m) { message = m; messageIsError = false; }
    void win(const std::string& text);
    void log(const std::string& s) { history.push_back(s); }
    void beginAction() { ++actions; message.clear(); messageIsError = false; }
};

// Base of all levels that show one graph.
class GraphLevel : public Level {
public:
    const Graph& graph() const override { return g_; }
    int vertexMark(int v) const override { return vm_[v]; }
    int edgeMark(int e) const override { return em_[e]; }
    int startVertex() const override { return src_; }
    int goalVertex() const override { return dst_; }

protected:
    Graph g_;
    List<int> vm_, em_;
    int src_ = -1, dst_ = -1;
    void setGraph(const Graph& g) { g_ = g; clearMarks(); }
    void clearMarks() {
        vm_.assign(g_.vertexCount(), Mark::None);
        em_.assign(g_.edgeCount(), Mark::None);
    }
};

Graph loadGraph(const Json& j);                       // {"vertices":[{label,x,y}...], "edges":[{from,to,weight,capacity,directed}...]}
Box<Level> createLevel(const LevelDef& def);          // nullptr for an unknown type

// factories of the level classes (defined in Act1Levels.cpp ... Act5Levels.cpp)
Box<Level> makeRepresentationLevel(const LevelDef& d);
Box<Level> makeTraversalLevel(const LevelDef& d);
Box<Level> makeDijkstraLevel(const LevelDef& d);
Box<Level> makeBellmanFordLevel(const LevelDef& d);
Box<Level> makeKruskalLevel(const LevelDef& d);
Box<Level> makePrimLevel(const LevelDef& d);
Box<Level> makeTopoLevel(const LevelDef& d);
Box<Level> makeBipartiteLevel(const LevelDef& d);
Box<Level> makeBridgeLevel(const LevelDef& d);
Box<Level> makeFlowLevel(const LevelDef& d);
