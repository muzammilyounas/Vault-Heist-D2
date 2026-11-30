// Act 4 - The Heist Plan: level 4.1 (topological sort with Kahn's algorithm) and level 4.2 (bipartite check by two-colouring).
#include "../core/Containers.h"
#include "Level.h"

namespace {

// ============================================================================================================== 4.1
class TopoLevel : public Level {
public:
    explicit TopoLevel(const LevelDef& d) {
        def = d;
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        rounds_ = d.params["rounds"];
        startRound(0);
        reference = "Round 1 (DAG): any order that puts every prerequisite first, e.g. " + vertexListText(g_, GraphAlgorithms::kahn(g_).order) + ". Round 2: a directed cycle makes an order impossible.";
    }
    const Graph& graph() const override { return g_; }
    int vertexMark(int v) const override {
        if (done_[v]) return Mark::Visited;
        if (stuck()) return Mark::Rejected;
        return indeg_[v] == 0 ? Mark::Frontier : Mark::None;
    }
    int edgeMark(int e) const override { return em_[e]; }
    int roundNumber() const override { return round_ + 1; }
    std::string vertexBadge(int v) const override { return done_[v] ? "done" : "in:" + std::to_string(indeg_[v]); }
    std::string edgeBadge(int e) const override { (void)e; return ""; }
    std::string phaseTitle() const override { return "Kahn's algorithm, plan " + std::to_string(round_ + 1) + "/" + std::to_string(rounds_.size()); }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Heist scheduled: a valid order, and the impossible plan was exposed.";
        return "Click a task with NO unfinished prerequisites (in-degree 0) to schedule it next. If none is left but tasks remain, press Impossible.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        p.push_back("Ready now (in-degree 0): " + readyText());
        p.push_back("Scheduled order: " + (order_.empty() ? std::string("-") : vertexListText(g_, order_)));
        p.push_back("Tasks left: " + std::to_string(g_.vertexCount() - (int)order_.size()));
        p.push_back("Every street u -> v means: task u must come before task v.");
        return p;
    }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status == LevelStatus::Playing) b.push_back("Impossible");
        return b;
    }
    void clickVertex(int v) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        if (done_[v]) { mistake(g_.label(v) + " is already scheduled."); return; }
        if (indeg_[v] != 0) { mistake(g_.label(v) + " still waits for " + std::to_string(indeg_[v]) + " prerequisite(s)."); return; }
        done_[v] = 1;
        order_.push_back(v);
        for (const Arc& a : g_.adj(v)) { --indeg_[a.to]; em_[a.edge] = Mark::Accepted; }
        log("Schedule " + g_.label(v) + "; order " + vertexListText(g_, order_));
        note("Scheduled " + g_.label(v) + ".");
        if ((int)order_.size() == g_.vertexCount()) {
            std::string why;
            if (!Validator::topologicalOrder(g_, order_, why)) { status = LevelStatus::Lost; message = "Validation failed: " + why; return; }
            endRound();
        }
    }
    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing || label != "Impossible") return;
        beginAction();
        if (readyCount() > 0) { mistake("Tasks are still ready - keep scheduling."); return; }
        if (!cyclic_) { mistake("This plan has no cycle."); return; }
        log("Plan declared impossible: a directed cycle remains among " + std::to_string(g_.vertexCount() - (int)order_.size()) + " task(s)");
        endRound();
    }

protected:
    bool correctMove() override {
        for (int v = 0; v < g_.vertexCount(); ++v) if (!done_[v] && indeg_[v] == 0) { clickVertex(v); return true; }
        pressButton("Impossible");
        return true;
    }

private:
    Json rounds_;
    int round_ = 0;
    Graph g_;
    List<int> indeg_, order_, em_;
    List<char> done_;
    bool cyclic_ = false;

    int readyCount() const {
        int c = 0;
        for (int v = 0; v < g_.vertexCount(); ++v) if (!done_[v] && indeg_[v] == 0) ++c;
        return c;
    }
    bool stuck() const { return readyCount() == 0 && (int)order_.size() < g_.vertexCount(); }
    std::string readyText() const {
        std::string s;
        for (int v = 0; v < g_.vertexCount(); ++v) if (!done_[v] && indeg_[v] == 0) s += (s.empty() ? "" : ", ") + g_.label(v);
        return s.empty() ? "none" : s;
    }
    void startRound(int r) {
        round_ = r;
        g_ = loadGraph(rounds_[r]);
        indeg_.assign(g_.vertexCount(), 0);
        for (int e = 0; e < g_.edgeCount(); ++e) ++indeg_[g_.edge(e).to];
        done_.assign(g_.vertexCount(), 0);
        em_.assign(g_.edgeCount(), Mark::None);
        order_.clear();
        cyclic_ = GraphAlgorithms::kahn(g_).hasCycle;
        log("Plan " + std::to_string(r + 1) + " loaded");
    }
    void endRound() {
        if ((size_t)round_ + 1 < rounds_.size()) { startRound(round_ + 1); note("Plan 1 done! Plan 2: is it schedulable?"); return; }
        win("Kahn's algorithm repeatedly outputs a vertex with in-degree 0 and removes its outgoing edges (O(V+E)). If vertices remain but none has in-degree 0, they lie on or behind a directed cycle, so no topological order exists.");
    }
};

// ============================================================================================================== 4.2
// Is there a SIMPLE path from cur to target (not using skipEdge) of even length?  An edge e = (u, v) lies on an odd cycle exactly
// when such a path exists between its ends in the graph without e (path length + the edge = odd cycle).
bool evenPath(const Graph& g, int skipEdge, int cur, int target, int length, List<char>& seen) {
    if (cur == target) return length > 0 && length % 2 == 0;
    seen[cur] = 1;
    for (const Arc& a : g.adj(cur)) {
        if (a.edge == skipEdge || seen[a.to]) continue;
        if (evenPath(g, skipEdge, a.to, target, length + 1, seen)) { seen[cur] = 0; return true; }
    }
    seen[cur] = 0;
    return false;
}

List<int> oddCycleEdges(const Graph& g) {
    List<int> out;
    for (int e = 0; e < g.edgeCount(); ++e) {
        List<char> seen;
        seen.assign(g.vertexCount(), 0);
        if (g.edge(e).from == g.edge(e).to || evenPath(g, e, g.edge(e).from, g.edge(e).to, 0, seen)) out.push_back(e);
    }
    return out;
}

class BipartiteLevel : public Level {
public:
    explicit BipartiteLevel(const LevelDef& d) {
        def = d;
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        rounds_ = d.params["rounds"];
        startRound(0);
        reference = "Round 1: the districts split into two groups with no street inside a group. Round 2: an odd cycle makes two groups impossible.";
    }
    const Graph& graph() const override { return g_; }
    int vertexMark(int v) const override { return color_[v] == 0 ? Mark::GroupA : color_[v] == 1 ? Mark::GroupB : Mark::None; }
    int edgeMark(int e) const override {
        const Edge& d = g_.edge(e);
        if (em_[e] != Mark::None) return em_[e];
        return (color_[d.from] >= 0 && color_[d.from] == color_[d.to]) ? Mark::Rejected : Mark::None;
    }
    int roundNumber() const override { return round_ + 1; }
    std::string vertexBadge(int v) const override { return color_[v] == 0 ? "A" : color_[v] == 1 ? "B" : "?"; }
    std::string edgeBadge(int e) const override { (void)e; return ""; }
    std::string phaseTitle() const override { return "Two-colouring, crew " + std::to_string(round_ + 1) + "/" + std::to_string(rounds_.size()); }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Crews assigned and the impossible split exposed.";
        if (conflictPhase_) return "Click a street that lies on an odd cycle: it is the conflict that proves the graph is not bipartite.";
        return "Click a vertex to cycle its group (none, A, B), then Submit - or press Not bipartite if no valid split exists. Red streets join the same group.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        int a = 0, b = 0, un = 0, bad = 0;
        for (int v = 0; v < g_.vertexCount(); ++v) { if (color_[v] == 0) ++a; else if (color_[v] == 1) ++b; else ++un; }
        for (int e = 0; e < g_.edgeCount(); ++e) if (color_[g_.edge(e).from] >= 0 && color_[g_.edge(e).from] == color_[g_.edge(e).to]) ++bad;
        p.push_back("Group A: " + std::to_string(a) + "   Group B: " + std::to_string(b) + "   unassigned: " + std::to_string(un));
        p.push_back("Streets inside one group (conflicts): " + std::to_string(bad));
        p.push_back("BFS two-colouring: colour a vertex, give every neighbour the OTHER colour; a neighbour that already has the same colour is a conflict.");
        return p;
    }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status == LevelStatus::Playing && !conflictPhase_) { b.push_back("Submit"); b.push_back("Not bipartite"); }
        return b;
    }
    void clickVertex(int v) override {
        if (status != LevelStatus::Playing || conflictPhase_) return;
        beginAction();
        color_[v] = color_[v] == 1 ? -1 : color_[v] + 1;
    }
    void clickEdge(int e) override {
        if (status != LevelStatus::Playing || !conflictPhase_) return;
        beginAction();
        if (indexOf(odd_, e) < 0) { mistake("That street is not on an odd cycle."); return; }
        em_[e] = Mark::Rejected;
        log("Conflict street " + g_.edgeText(e) + " lies on an odd cycle");
        endRound();
    }
    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing || conflictPhase_) return;
        beginAction();
        if (label == "Submit") {
            std::string why;
            if (!Validator::bipartiteColouring(g_, color_, why)) { mistake("Not a valid split: " + why); return; }
            if (!bipartite_) { mistake("Impossible: this graph has an odd cycle."); return; }
            log("Valid two-colouring submitted");
            endRound();
        } else if (label == "Not bipartite") {
            if (bipartite_) { mistake("A valid two-colouring exists - this graph IS bipartite."); return; }
            conflictPhase_ = true;
            odd_ = oddCycleEdges(g_);
            note("Correct! Now click a street on an odd cycle.");
        }
    }

protected:
    bool correctMove() override {
        if (!conflictPhase_) {
            if (bipartite_) {
                BipartiteResult r = GraphAlgorithms::bipartite(g_);
                color_ = r.color;
                pressButton("Submit");
            } else pressButton("Not bipartite");
            return true;
        }
        clickEdge(odd_[0]);
        return true;
    }

private:
    Json rounds_;
    int round_ = 0;
    Graph g_;
    List<int> color_, em_, odd_;
    bool bipartite_ = true, conflictPhase_ = false;

    void startRound(int r) {
        round_ = r;
        g_ = loadGraph(rounds_[r]);
        color_.assign(g_.vertexCount(), -1);
        em_.assign(g_.edgeCount(), Mark::None);
        bipartite_ = GraphAlgorithms::bipartite(g_).bipartite;
        conflictPhase_ = false;
        log("Crew " + std::to_string(r + 1) + " loaded");
    }
    void endRound() {
        if ((size_t)round_ + 1 < rounds_.size()) { startRound(round_ + 1); note("Crew 1 done! Crew 2: can it be split?"); return; }
        win("BFS two-colouring gives every neighbour the opposite colour (O(V+E)). If a street joins two vertices of the same colour, an odd cycle exists and no two-group split is possible; a graph is bipartite exactly when it has no odd cycle.");
    }
};

}  // namespace

Box<Level> makeTopoLevel(const LevelDef& d) { return makeBox<TopoLevel>(d); }
Box<Level> makeBipartiteLevel(const LevelDef& d) { return makeBox<BipartiteLevel>(d); }
