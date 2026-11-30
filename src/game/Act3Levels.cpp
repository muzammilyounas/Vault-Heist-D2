// Act 3 - Dig the Tunnels: level 3.1 (Kruskal + Union-Find) and level 3.2 (Prim).
#include "../core/Containers.h"
#include "Level.h"

namespace {

std::string setsOf(const Graph& g, const UnionFind& uf) {
    std::string s;
    List<char> done;
    done.assign(g.vertexCount(), 0);
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (done[v]) continue;
        int root = uf.findConst(v);
        s += "{";
        bool first = true;
        for (int u = v; u < g.vertexCount(); ++u)
            if (!done[u] && uf.findConst(u) == root) { done[u] = 1; s += (first ? "" : ",") + g.label(u); first = false; }
        s += "} ";
    }
    return s;
}

// ============================================================================================================== 3.1
class KruskalLevel : public GraphLevel {
public:
    explicit KruskalLevel(const LevelDef& d) : uf_(0) {
        def = d;
        setGraph(loadGraph(d.params));
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        order_ = GraphAlgorithms::edgesByWeight(g_);
        uf_.reset(g_.vertexCount());
        refTotal_ = GraphAlgorithms::kruskal(g_).total;
        state_.assign(g_.edgeCount(), 0);               // 0 waiting, 1 accepted, 2 rejected
        showCurrent();
        reference = "Minimum spanning tree weight: " + std::to_string(refTotal_) + " (" + std::to_string(g_.vertexCount() - 1) + " edges).";
    }
    std::string phaseTitle() const override { return "Kruskal with Union-Find"; }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Tunnel network built with the minimum total cost.";
        if (idx_ >= order_.size()) return "";
        return "Edge " + std::to_string(idx_ + 1) + "/" + std::to_string(order_.size()) + ": " + g_.edgeText(order_[idx_]) +
               ". Accept it only if it joins two DIFFERENT sets, otherwise reject it.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        p.push_back("Edges in nondecreasing weight order:");
        for (size_t i = 0; i < order_.size(); ++i) {
            int e = order_[i];
            std::string st = state_[e] == 1 ? "ACCEPTED" : state_[e] == 2 ? "rejected" : (i == idx_ && status == LevelStatus::Playing ? "<- now" : "");
            p.push_back("  " + std::to_string(i + 1) + ". " + g_.edgeText(e) + "  " + st);
        }
        p.push_back("Union-Find sets: " + setsOf(g_, uf_));
        p.push_back("Accepted " + std::to_string(accepted_.size()) + " of " + std::to_string(g_.vertexCount() - 1) + " edges, total weight " + std::to_string(total_));
        return p;
    }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status == LevelStatus::Playing) { b.push_back("Accept"); b.push_back("Reject"); }
        return b;
    }
    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing || (label != "Accept" && label != "Reject")) return;
        beginAction();
        int e = order_[idx_];
        const Edge& d = g_.edge(e);
        bool join = !uf_.same(d.from, d.to);
        if ((label == "Accept") != join) {
            mistake(join ? "That edge joins two different sets: it must be accepted." : "That edge would close a cycle (both ends are in the same set): reject it.");
            return;
        }
        if (join) {
            uf_.unite(d.from, d.to);
            accepted_.push_back(e);
            total_ += d.weight;
            state_[e] = 1;
            em_[e] = Mark::Accepted;
            vm_[d.from] = Mark::Accepted;
            vm_[d.to] = Mark::Accepted;
        } else {
            state_[e] = 2;
            em_[e] = Mark::Rejected;
        }
        log(std::string(join ? "Accept " : "Reject ") + g_.edgeText(e) + "; sets " + setsOf(g_, uf_));
        ++idx_;
        note(join ? "Accepted." : "Rejected.");
        if ((int)accepted_.size() == g_.vertexCount() - 1 || idx_ >= order_.size()) { finish(); return; }
        showCurrent();
    }

protected:
    bool correctMove() override {
        int e = order_[idx_];
        pressButton(uf_.same(g_.edge(e).from, g_.edge(e).to) ? "Reject" : "Accept");
        return true;
    }

private:
    List<int> order_, accepted_, state_;
    UnionFind uf_;
    size_t idx_ = 0;
    long long total_ = 0, refTotal_ = 0;

    void showCurrent() {
        for (int e = 0; e < g_.edgeCount(); ++e) if (em_[e] == Mark::Current) em_[e] = Mark::None;
        if (idx_ < order_.size()) em_[order_[idx_]] = Mark::Current;
    }
    void finish() {
        for (int e = 0; e < g_.edgeCount(); ++e) if (state_[e] == 0) { state_[e] = 2; em_[e] = Mark::Rejected; }
        std::string why;
        MstResult prim = GraphAlgorithms::prim(g_, 0);
        bool ok = Validator::spanningTree(g_, accepted_, why) && total_ == refTotal_ && total_ == prim.total;
        if (!ok) { status = LevelStatus::Lost; message = "Validation failed: " + why; messageIsError = true; return; }
        win("Kruskal sorts the edges (O(E log E)) and accepts an edge only when Union-Find says its ends are in different sets, which keeps the result acyclic. The tree has V-1 = " + std::to_string(accepted_.size()) + " edges and total weight " + std::to_string(total_) + ", equal to Prim's result.");
    }
};

// ============================================================================================================== 3.2
class PrimLevel : public GraphLevel {
public:
    explicit PrimLevel(const LevelDef& d) {
        def = d;
        setGraph(loadGraph(d.params));
        src_ = d.params.getInt("source", 0);
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        inTree_.assign(g_.vertexCount(), 0);
        inTree_[src_] = 1;
        vm_[src_] = Mark::Accepted;
        refTotal_ = GraphAlgorithms::prim(g_, src_).total;
        refresh();
        log("Prim starts at " + g_.label(src_));
        reference = "Minimum spanning tree weight: " + std::to_string(refTotal_) + " (Kruskal and Prim agree).";
    }
    std::string phaseTitle() const override { return "Prim: grow the tree"; }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "District powered with the minimum total cost.";
        return "Click the CHEAPEST street that connects the tree to a district outside it.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        p.push_back("Tree vertices: " + inTreeText());
        p.push_back("Crossing streets (tree to outside), cheapest first:");
        List<int> c = crossing();
        List<int> sorted;
        List<int> byW = GraphAlgorithms::edgesByWeight(g_);
        for (size_t i = 0; i < byW.size(); ++i) if (indexOf(c, byW[i]) >= 0) sorted.push_back(byW[i]);
        for (size_t i = 0; i < sorted.size(); ++i) p.push_back("  " + g_.edgeText(sorted[i]));
        if (sorted.empty()) p.push_back("  -");
        p.push_back("Tree edges: " + std::to_string(treeEdges_.size()) + " of " + std::to_string(g_.vertexCount() - 1) + ", total weight " + std::to_string(total_));
        return p;
    }
    void clickVertex(int v) override {
        (void)v;
        if (status == LevelStatus::Playing) { beginAction(); note("Prim adds EDGES: click a street."); }
    }
    void clickEdge(int e) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        const Edge& d = g_.edge(e);
        if (inTree_[d.from] == inTree_[d.to]) {
            mistake(inTree_[d.from] ? "Both ends are already in the tree: that street would close a cycle." : "That street is not connected to the tree yet.");
            return;
        }
        int minW = Graph::kInf;
        List<int> c = crossing();
        for (size_t i = 0; i < c.size(); ++i) minW = minOf(minW, g_.edge(c[i]).weight);
        if (d.weight != minW) { mistake("A cheaper crossing street exists (cost " + std::to_string(minW) + ")."); return; }
        int add = inTree_[d.from] ? d.to : d.from;
        inTree_[add] = 1;
        treeEdges_.push_back(e);
        total_ += d.weight;
        em_[e] = Mark::Accepted;
        vm_[add] = Mark::Accepted;
        log("Prim adds " + g_.edgeText(e) + " and vertex " + g_.label(add));
        note("Added " + g_.label(add) + ".");
        if ((int)treeEdges_.size() == g_.vertexCount() - 1) {
            for (int x = 0; x < g_.edgeCount(); ++x) if (em_[x] == Mark::Frontier) em_[x] = Mark::None;
            std::string why;
            MstResult kr = GraphAlgorithms::kruskal(g_);
            bool ok = Validator::spanningTree(g_, treeEdges_, why) && total_ == kr.total && total_ == refTotal_;
            if (!ok) { status = LevelStatus::Lost; message = "Validation failed: " + why; messageIsError = true; return; }
            win("Prim grows one tree from the start vertex and always adds the cheapest edge leaving it (binary heap: O(E log V)). The result has V-1 = " + std::to_string(treeEdges_.size()) + " edges and weight " + std::to_string(total_) + ", the same as Kruskal.");
            return;
        }
        refresh();
    }

protected:
    bool correctMove() override {
        int bestE = -1;
        List<int> c = crossing();
        for (size_t i = 0; i < c.size(); ++i)
            if (bestE < 0 || g_.edge(c[i]).weight < g_.edge(bestE).weight) bestE = c[i];
        if (bestE < 0) return false;
        clickEdge(bestE);
        return true;
    }

private:
    List<char> inTree_;
    List<int> treeEdges_;
    long long total_ = 0, refTotal_ = 0;

    List<int> crossing() const {
        List<int> c;
        for (int e = 0; e < g_.edgeCount(); ++e) if (inTree_[g_.edge(e).from] != inTree_[g_.edge(e).to]) c.push_back(e);
        return c;
    }
    std::string inTreeText() const {
        std::string s;
        for (int v = 0; v < g_.vertexCount(); ++v) if (inTree_[v]) s += (s.empty() ? "" : ", ") + g_.label(v);
        return s;
    }
    void refresh() {
        for (int e = 0; e < g_.edgeCount(); ++e) if (em_[e] == Mark::Frontier) em_[e] = Mark::None;
        List<int> c = crossing();
        for (size_t i = 0; i < c.size(); ++i) em_[c[i]] = Mark::Frontier;
    }
};

}  // namespace

Box<Level> makeKruskalLevel(const LevelDef& d) { return makeBox<KruskalLevel>(d); }
Box<Level> makePrimLevel(const LevelDef& d) { return makeBox<PrimLevel>(d); }
