#include "Level.h"

Graph loadGraph(const Json& j) {
    Graph g;
    const Json& vs = j["vertices"];
    for (size_t i = 0; i < vs.size(); ++i) {
        const Json& v = vs[i];
        g.addVertex(v.getString("label", std::string(1, (char)('A' + i))), (float)v.getDouble("x", 0), (float)v.getDouble("y", 0));
    }
    const Json& es = j["edges"];
    for (size_t i = 0; i < es.size(); ++i) {
        const Json& e = es[i];
        g.addEdge(e.getInt("from", 0), e.getInt("to", 0), e.getInt("weight", 1), e.getInt("capacity", 0), e.getBool("directed", false));
    }
    return g;
}

std::string Level::edgeBadge(int e) const { return std::to_string(graph().edge(e).weight); }

void Level::mistake(const std::string& why) {
    score.addMistake();
    message = why;
    messageIsError = true;
    log("MISTAKE: " + why + " (heat " + std::to_string(score.heat) + "/" + std::to_string(score.capacity) + ")");
    checkHeat();
}

void Level::activateCheat(int code) {
    if (status != LevelStatus::Playing) return;
    if (code == CheatCode::Ghost) { score.cheated = true; score.ghostLeft = CheatInfo::kGhostSeconds; log("CHEAT: ghost mode (no heat for 30 s)"); }
    else if (code == CheatCode::Smoke && !smokeUsed) { smokeUsed = true; score.cheated = true; score.heat = 0; log("CHEAT: smoke bomb (heat back to zero)"); }
}

void Level::checkHeat() {
    if (score.exhausted() && status == LevelStatus::Playing) {
        status = LevelStatus::Lost;
        message = "The heat meter is full - the guards caught you! Restart the level.";
        messageIsError = true;
        log("LEVEL LOST: heat budget exhausted");
    }
}

void Level::win(const std::string& text) {
    status = LevelStatus::Won;
    winText = text;
    message = "Level cleared!";
    messageIsError = false;
    log("LEVEL CLEARED: " + std::to_string(stars()) + " star(s)");
}

bool Level::step() {
    if (status != LevelStatus::Playing) return false;
    score.assisted = true;
    return correctMove();
}

void Level::run() {
    int guard = 5000;
    while (status == LevelStatus::Playing && guard-- > 0)
        if (!step()) break;
}

Box<Level> createLevel(const LevelDef& d) {
    if (d.type == "representation") return makeRepresentationLevel(d);
    if (d.type == "traversal") return makeTraversalLevel(d);
    if (d.type == "dijkstra") return makeDijkstraLevel(d);
    if (d.type == "bellmanford") return makeBellmanFordLevel(d);
    if (d.type == "kruskal") return makeKruskalLevel(d);
    if (d.type == "prim") return makePrimLevel(d);
    if (d.type == "topo") return makeTopoLevel(d);
    if (d.type == "bipartite") return makeBipartiteLevel(d);
    if (d.type == "bridges") return makeBridgeLevel(d);
    if (d.type == "flow") return makeFlowLevel(d);
    return Box<Level>();
}
