// Act 5 - Escape Plan: level 5.1 (bridges and articulation points) and level 5.2 (Edmonds-Karp maximum flow).
#include "../core/Containers.h"
#include "Level.h"

namespace {

// ============================================================================================================== 5.1
class BridgeLevel : public GraphLevel {
public:
    explicit BridgeLevel(const LevelDef& d) {
        def = d;
        setGraph(loadGraph(d.params));
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        ref_ = GraphAlgorithms::bridges(g_);
        selE_.assign(g_.edgeCount(), 0);
        selV_.assign(g_.vertexCount(), 0);
        std::string why;
        refOk_ = Validator::cutCandidates(g_, ref_, why);
        log("Level loaded: " + std::to_string(g_.vertexCount()) + " districts, " + std::to_string(g_.edgeCount()) + " streets; the reference DFS low-link run agrees with remove-and-recount: " + (refOk_ ? "yes" : "NO"));
        std::string b, a;
        for (size_t i = 0; i < ref_.bridges.size(); ++i) b += (i ? ", " : "") + g_.edgeText(ref_.bridges[i]);
        for (size_t i = 0; i < ref_.articulation.size(); ++i) a += (i ? ", " : "") + g_.label(ref_.articulation[i]);
        reference = "Bridges: " + (b.empty() ? std::string("none") : b) + ". Articulation points: " + (a.empty() ? std::string("none") : a) + ".";
    }
    int vertexMark(int v) const override { return selV_[v] ? Mark::Selected : vm_[v]; }
    int edgeMark(int e) const override { return selE_[e] ? Mark::Selected : em_[e]; }
    std::string edgeBadge(int e) const override { (void)e; return ""; }
    std::string vertexBadge(int v) const override { return revealed_ ? std::to_string(ref_.disc[v]) + "/" + std::to_string(ref_.low[v]) : ""; }
    std::string phaseTitle() const override { return "Bridges and articulation points"; }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Weak points found: every critical street and district identified.";
        return "Click every BRIDGE street and every ARTICULATION district (their removal splits the city), then Submit. Click again to unselect.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        int se = 0, sv = 0;
        for (int e = 0; e < g_.edgeCount(); ++e) se += selE_[e];
        for (int v = 0; v < g_.vertexCount(); ++v) sv += selV_[v];
        p.push_back("Selected streets: " + std::to_string(se) + "   Selected districts: " + std::to_string(sv));
        p.push_back("A bridge: removing the street increases the number of components.");
        p.push_back("An articulation point: removing the district increases it.");
        if (revealed_) {
            p.push_back("DFS discovery / low-link (shown under each district):");
            for (int v = 0; v < g_.vertexCount(); ++v) p.push_back("  " + g_.label(v) + ": disc " + std::to_string(ref_.disc[v]) + ", low " + std::to_string(ref_.low[v]));
            p.push_back("Street (parent -> child) is a bridge if low[child] > disc[parent].");
        } else p.push_back("Stuck? 'Reveal DFS numbers' shows the low-link table (counts as an assist).");
        return p;
    }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status == LevelStatus::Playing) { b.push_back("Submit"); b.push_back("Clear"); b.push_back("Reveal DFS numbers"); }
        return b;
    }
    void clickVertex(int v) override { if (status == LevelStatus::Playing) { beginAction(); selV_[v] = selV_[v] ? 0 : 1; } }
    void clickEdge(int e) override { if (status == LevelStatus::Playing) { beginAction(); selE_[e] = selE_[e] ? 0 : 1; } }
    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        if (label == "Clear") { selE_.assign(g_.edgeCount(), 0); selV_.assign(g_.vertexCount(), 0); return; }
        if (label == "Reveal DFS numbers") { revealed_ = true; score.assisted = true; note("DFS numbers revealed (assist: the level now earns at most 1 star)."); return; }
        if (label != "Submit") return;
        int wrong = 0, missing = 0;
        for (int e = 0; e < g_.edgeCount(); ++e) {
            bool want = indexOf(ref_.bridges, e) >= 0;
            if (selE_[e] && !want) ++wrong;
            if (!selE_[e] && want) ++missing;
        }
        for (int v = 0; v < g_.vertexCount(); ++v) {
            bool want = indexOf(ref_.articulation, v) >= 0;
            if (selV_[v] && !want) ++wrong;
            if (!selV_[v] && want) ++missing;
        }
        if (wrong || missing) { mistake("Not yet: " + std::to_string(wrong) + " wrong selection(s), " + std::to_string(missing) + " missing."); return; }
        revealed_ = true;
        log("Submitted the correct bridges and articulation points");
        win("DFS gives every vertex a discovery time and a low-link value (the earliest discovery time reachable using one back edge). A tree edge parent->child is a bridge when low[child] > disc[parent]; a non-root vertex is an articulation point when some child has low[child] >= disc[vertex], and the root is one when it has two or more DFS children. This runs in O(V+E).");
    }

protected:
    bool correctMove() override {
        selE_.assign(g_.edgeCount(), 0);
        selV_.assign(g_.vertexCount(), 0);
        for (size_t i = 0; i < ref_.bridges.size(); ++i) selE_[ref_.bridges[i]] = 1;
        for (size_t i = 0; i < ref_.articulation.size(); ++i) selV_[ref_.articulation[i]] = 1;
        pressButton("Submit");
        return true;
    }

private:
    BridgeResult ref_;
    List<char> selE_, selV_;
    bool revealed_ = false, refOk_ = true;
};

// ============================================================================================================== 5.2
class FlowLevel : public GraphLevel {
public:
    explicit FlowLevel(const LevelDef& d) {
        def = d;
        setGraph(loadGraph(d.params));
        src_ = d.params.getInt("source", 0);
        dst_ = d.params.getInt("target", g_.vertexCount() - 1);
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        net_ = makeBox<FlowNetwork>(g_);
        ref_ = GraphAlgorithms::edmondsKarp(g_, src_, dst_);
        path_.push_back(src_);
        refresh();
        reference = "Maximum flow = " + std::to_string(ref_.maxFlow) + " = minimum cut capacity " + std::to_string(ref_.cutCapacity) + ".";
        log("Flow network loaded: all flows are 0");
    }
    std::string edgeBadge(int e) const override { return std::to_string(net_->flow[e]) + "/" + std::to_string(g_.edge(e).capacity); }
    std::string phaseTitle() const override { return "Edmonds-Karp maximum flow"; }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Escape capacity found: maximum flow equals the minimum cut.";
        return "Click vertices from " + g_.label(src_) + " to " + g_.label(dst_) + " along a SHORTEST path that still has spare capacity (reverse streets with flow count too). When none is left press No more paths.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        p.push_back("Current flow value: " + std::to_string(net_->valueOut(src_)));
        p.push_back("Your path so far: " + vertexListText(g_, path_));
        p.push_back("Residual capacity of each street (forward / reverse):");
        for (int e = 0; e < g_.edgeCount(); ++e)
            p.push_back("  " + g_.edgeText(e).substr(0, g_.edgeText(e).find(" (")) + ": " + std::to_string(g_.edge(e).capacity - net_->flow[e]) + " / " + std::to_string(net_->flow[e]));
        p.push_back("Augmentations done: " + std::to_string(augmentations_));
        if (status == LevelStatus::Won) p.push_back("Max flow " + std::to_string(ref_.maxFlow) + " = min cut " + std::to_string(ref_.cutCapacity) + " (red streets).");
        return p;
    }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status == LevelStatus::Playing) { b.push_back("Reset path"); b.push_back("No more paths"); }
        return b;
    }
    void clickVertex(int v) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        int last = path_.back();
        if (v == last) return;
        for (size_t i = 0; i < path_.size(); ++i) if (path_[i] == v) { mistake("A path cannot visit " + g_.label(v) + " twice."); return; }
        if (net_->arcResidual(last, v) <= 0) { mistake("No spare capacity from " + g_.label(last) + " to " + g_.label(v) + "."); return; }
        path_.push_back(v);
        if (v != dst_) { refresh(); return; }
        List<ResArc> arcs;
        int shortest = net_->shortestLength(src_, dst_);
        if ((int)path_.size() - 1 != shortest) {
            mistake("That path works, but Edmonds-Karp always augments along a path with the FEWEST edges (" + std::to_string(shortest) + ").");
            resetPath();
            return;
        }
        net_->arcsForPath(path_, arcs);
        int b = net_->bottleneck(arcs);
        net_->augment(arcs, b);
        ++augmentations_;
        log("Augment along " + vertexListText(g_, path_) + " by " + std::to_string(b) + "; flow " + std::to_string(net_->valueOut(src_)));
        note("Augmented by " + std::to_string(b) + ".");
        resetPath();
    }
    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        if (label == "Reset path") { resetPath(); return; }
        if (label != "No more paths") return;
        if (net_->shortestLength(src_, dst_) >= 0) { mistake("An augmenting path still exists."); return; }
        FlowResult r;
        r.flow = net_->flow;
        r.maxFlow = net_->valueOut(src_);
        std::string why;
        if (!Validator::flow(g_, src_, dst_, r, why) || r.maxFlow != ref_.maxFlow) { status = LevelStatus::Lost; message = "Validation failed: " + why; messageIsError = true; return; }
        List<char> side = net_->reachable(src_);
        for (int v = 0; v < g_.vertexCount(); ++v) vm_[v] = side[v] ? Mark::Visited : Mark::None;
        for (int e = 0; e < g_.edgeCount(); ++e) em_[e] = (side[g_.edge(e).from] && !side[g_.edge(e).to]) ? Mark::Rejected : Mark::None;
        log("No augmenting path: max flow " + std::to_string(r.maxFlow) + ", min cut " + std::to_string(ref_.cutCapacity));
        win("Edmonds-Karp repeatedly finds a shortest augmenting path with BFS in the residual graph (reverse residual edges let flow be undone) and pushes the bottleneck amount, O(VE^2) overall. When no path is left, the vertices still reachable form the source side of a minimum cut, and its capacity " + std::to_string(ref_.cutCapacity) + " equals the maximum flow " + std::to_string(r.maxFlow) + ".");
    }

protected:
    bool correctMove() override {
        List<int> verts;
        List<ResArc> arcs;
        if (!net_->shortestAugmentingPath(src_, dst_, verts, arcs)) { pressButton("No more paths"); return true; }
        resetPath();
        for (size_t i = 1; i < verts.size() && status == LevelStatus::Playing; ++i) clickVertex(verts[i]);
        return true;
    }

private:
    Box<FlowNetwork> net_;
    FlowResult ref_;
    List<int> path_;
    int augmentations_ = 0;

    void resetPath() {
        path_.clear();
        path_.push_back(src_);
        refresh();
    }
    void refresh() {
        clearMarks();
        for (int e = 0; e < g_.edgeCount(); ++e) {
            int f = net_->flow[e];
            em_[e] = f == 0 ? Mark::None : (f == g_.edge(e).capacity ? Mark::Rejected : Mark::Accepted);
        }
        for (size_t i = 0; i + 1 < path_.size(); ++i) {
            vm_[path_[i]] = Mark::Frontier;
            for (const ResArc& a : net_->arcs()[path_[i]]) if (a.to == path_[i + 1] && net_->residual(a) > 0) em_[a.edge] = Mark::Current;
        }
        vm_[path_.back()] = Mark::Current;
    }
};

}  // namespace

Box<Level> makeBridgeLevel(const LevelDef& d) { return makeBox<BridgeLevel>(d); }
Box<Level> makeFlowLevel(const LevelDef& d) { return makeBox<FlowLevel>(d); }
