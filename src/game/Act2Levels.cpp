// Act 2 - The Getaway: level 2.1 (Dijkstra) and level 2.2 (Bellman-Ford with a negative edge and a negative cycle).
#include "../core/Containers.h"
#include "Level.h"

namespace {

// ============================================================================================================== 2.1
class DijkstraLevel : public GraphLevel {
public:
    struct Phase { static constexpr int Settle = 0, Route = 1; };

    explicit DijkstraLevel(const LevelDef& d) {
        def = d;
        setGraph(loadGraph(d.params));
        src_ = d.params.getInt("source", 0);
        dst_ = d.params.getInt("target", g_.vertexCount() - 1);
        score.penalty = d.params.getInt("penalty", 2);
        ref_ = GraphAlgorithms::dijkstra(g_, src_);
        Graph rev = g_.reversed();
        rdist_ = GraphAlgorithms::dijkstra(rev, dst_).dist;              // distance from every vertex TO the target
        best_ = ref_.dist[dst_];
        score.setRoute(best_);                                           // heat capacity = ceil(1.5 x optimal cost) + 2
        dist_.assign(g_.vertexCount(), Graph::kInf);
        settled_.assign(g_.vertexCount(), 0);
        dist_[src_] = 0;
        vm_[src_] = Mark::Frontier;
        log("Dijkstra starts: distance of " + g_.label(src_) + " is 0");
        List<int> p = GraphAlgorithms::pathTo(ref_.parent, src_, dst_);
        reference = "Shortest route " + vertexListText(g_, p) + " costs " + std::to_string(best_) + ".";
    }

    std::string phaseTitle() const override { return phase_ == Phase::Settle ? "Dijkstra: settle vertices" : "Reconstruct the escape route"; }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Escaped! You reached the Airfield with the cheapest route.";
        if (phase_ == Phase::Settle) return "Click the UNSETTLED vertex with the smallest tentative distance. The game relaxes its streets.";
        return "Drive the escape route from " + g_.label(src_) + " to " + g_.label(dst_) + ": click the next vertex of a shortest path. Every street raises the heat by its cost.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        std::string t = "Tentative distances:";
        for (int v = 0; v < g_.vertexCount(); ++v) p.push_back("  " + g_.label(v) + " = " + distText(dist_[v]) + (settled_[v] ? "   (settled)" : ""));
        p.insert(p.begin(), t);
        std::string s = "Settled order: ";
        s += settledOrder_.empty() ? "-" : vertexListText(g_, settledOrder_);
        p.push_back(s);
        if (phase_ == Phase::Route) {
            p.push_back("Route so far: " + vertexListText(g_, route_));
            p.push_back("Route cost " + std::to_string(score.routeCost) + " (reference " + std::to_string(best_) + ")");
        }
        p.push_back("Heat capacity = ceil(1.5 x " + std::to_string(best_) + ") + 2 = " + std::to_string(score.capacity));
        return p;
    }
    std::string vertexBadge(int v) const override { return distText(dist_[v]); }

    void clickVertex(int v) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        if (phase_ == Phase::Settle) settleClick(v); else routeClick(v);
    }

protected:
    bool correctMove() override {
        if (phase_ == Phase::Settle) {
            int bestV = -1;
            for (int v = 0; v < g_.vertexCount(); ++v)
                if (!settled_[v] && dist_[v] < Graph::kInf && (bestV < 0 || dist_[v] < dist_[bestV])) bestV = v;
            if (bestV < 0) return false;
            clickVertex(bestV);
            return true;
        }
        int cur = route_.back();
        for (const Arc& a : g_.adj(cur))
            if (onShortestStep(cur, a)) { clickVertex(a.to); return true; }
        return false;
    }

private:
    int phase_ = Phase::Settle;
    PathResult ref_;
    List<int> rdist_, dist_, parentEdge_;
    List<char> settled_;
    List<int> settledOrder_, route_;
    int best_ = 0;

    bool onShortestStep(int cur, const Arc& a) const {
        int w = g_.edge(a.edge).weight;
        return ref_.dist[cur] + w == ref_.dist[a.to] && rdist_[a.to] < Graph::kInf && ref_.dist[a.to] + rdist_[a.to] == best_;
    }

    void settleClick(int v) {
        if (settled_[v]) { mistake(g_.label(v) + " is already settled."); return; }
        int minD = Graph::kInf;
        for (int u = 0; u < g_.vertexCount(); ++u) if (!settled_[u] && dist_[u] < minD) minD = dist_[u];
        if (dist_[v] >= Graph::kInf || dist_[v] != minD) {
            mistake(dist_[v] >= Graph::kInf ? g_.label(v) + " has no known distance yet." : "Not the smallest: the smallest tentative distance is " + std::to_string(minD) + ".");
            return;
        }
        settled_[v] = 1;
        settledOrder_.push_back(v);
        vm_[v] = Mark::Visited;
        std::string txt = "Settle " + g_.label(v) + " (" + std::to_string(dist_[v]) + ").";
        for (const Arc& a : g_.adj(v)) {
            if (settled_[a.to]) continue;
            int nd = dist_[v] + g_.edge(a.edge).weight;
            if (nd < dist_[a.to]) {
                dist_[a.to] = nd;
                vm_[a.to] = Mark::Frontier;
                txt += " Relax " + g_.label(a.to) + " = " + std::to_string(nd) + ".";
            }
        }
        log(txt);
        note(txt);
        if (v == dst_) {
            phase_ = Phase::Route;
            route_.clear();
            route_.push_back(src_);
            clearMarks();
            for (int u = 0; u < g_.vertexCount(); ++u) if (settled_[u]) vm_[u] = Mark::Visited;
            vm_[src_] = Mark::Current;
            note("The Airfield is settled with distance " + std::to_string(dist_[dst_]) + ". Now drive the route.");
            log("Target settled: distance " + std::to_string(dist_[dst_]));
        }
    }

    void routeClick(int v) {
        int cur = route_.back();
        int edge = -1;
        for (const Arc& a : g_.adj(cur)) if (a.to == v && onShortestStep(cur, a)) { edge = a.edge; break; }
        if (edge < 0) {
            mistake(g_.findEdge(cur, v) < 0 ? g_.label(v) + " is not next to " + g_.label(cur) + "." : "That street is not part of a shortest route.");
            return;
        }
        score.travel(g_.edge(edge).weight);
        route_.push_back(v);
        em_[edge] = Mark::Accepted;
        vm_[cur] = Mark::Visited;
        vm_[v] = Mark::Current;
        log("Drive " + g_.label(cur) + " -> " + g_.label(v) + " (cost " + std::to_string(g_.edge(edge).weight) + ", heat " + std::to_string(score.heat) + ")");
        if (v == dst_) {
            std::string why;
            bool ok = Validator::shortestPath(g_, route_, score.routeCost, why) && score.routeCost == best_;
            if (ok && !score.exhausted()) {
                win("Dijkstra settles the vertex with the smallest tentative distance, which is final because all weights are non-negative; relaxing edges lowers the distances of its neighbours. With a binary heap it runs in O((V+E) log V). Route " + vertexListText(g_, route_) + " costs " + std::to_string(score.routeCost) + ".");
                return;
            }
        }
        checkHeat();
    }
};

// ============================================================================================================== 2.2
class BellmanFordLevel : public Level {
public:
    struct Phase { static constexpr int Passes = 0, Question = 1, CycleEdge = 2; };

    explicit BellmanFordLevel(const LevelDef& d) {
        def = d;
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        rounds_ = d.params["rounds"];
        startRound(0);
        reference = "Round 1: no reachable negative cycle. Round 2: a negative cycle is reachable, so shortest distances are undefined.";
    }

    const Graph& graph() const override { return g_; }
    int vertexMark(int v) const override { return sel_[v] ? Mark::Selected : (dist_[v] < Graph::kInf ? Mark::Visited : Mark::None); }
    int edgeMark(int e) const override { return em_[e]; }
    int startVertex() const override { return src_; }
    int goalVertex() const override { return dst_; }
    int roundNumber() const override { return round_ + 1; }
    std::string vertexBadge(int v) const override { return distText(dist_[v]); }
    std::string phaseTitle() const override { return "Bellman-Ford, round " + std::to_string(round_ + 1) + "/" + std::to_string(rounds_.size()); }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Both tolls checked: negative edges handled, negative cycle found.";
        if (phase_ == Phase::Passes)
            return "Pass " + std::to_string(passes_ + 1) + ": click the vertices whose distance WILL improve in this pass (edges are relaxed in order), then press Run pass.";
        if (phase_ == Phase::Question) return "Is a negative cycle reachable from " + g_.label(src_) + "? (would one more pass still improve a distance?)";
        return "Click one street that still relaxes in the extra pass: it is part of the negative cycle's effect.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        p.push_back("Distances after " + std::to_string(passes_) + " pass(es):");
        for (int v = 0; v < g_.vertexCount(); ++v) p.push_back("  " + g_.label(v) + " = " + distText(dist_[v]));
        p.push_back("Edges are relaxed in this order:");
        std::string line;
        for (int e = 0; e < g_.edgeCount(); ++e) line += g_.edgeText(e) + "  ";
        p.push_back("  " + line);
        p.push_back("At most V-1 = " + std::to_string(g_.vertexCount() - 1) + " passes are needed when there is no negative cycle.");
        p.push_back("Gameplay heat uses a separate penalty of " + std::to_string(score.penalty) + " per mistake; edge weights are never changed.");
        return p;
    }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status != LevelStatus::Playing) return b;
        if (phase_ == Phase::Passes) b.push_back("Run pass");
        else if (phase_ == Phase::Question) { b.push_back("Yes"); b.push_back("No"); }
        return b;
    }

    void clickVertex(int v) override {
        if (status != LevelStatus::Playing || phase_ != Phase::Passes) return;
        beginAction();
        sel_[v] = sel_[v] ? 0 : 1;
    }
    void clickEdge(int e) override {
        if (status != LevelStatus::Playing || phase_ != Phase::CycleEdge) return;
        beginAction();
        if (indexOf(finalRelaxed_, e) < 0) { mistake("That street does not improve any distance in the extra pass."); return; }
        em_[e] = Mark::Rejected;
        log("Edge " + g_.edgeText(e) + " still relaxes: negative cycle confirmed");
        endRound();
    }
    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        if (phase_ == Phase::Passes && label == "Run pass") runPass();
        else if (phase_ == Phase::Question && (label == "Yes" || label == "No")) {
            if ((label == "Yes") != hasCycle_) {
                mistake(hasCycle_ ? "Look again: after V-1 passes a distance still improves, so a negative cycle is reachable." : "Distances are stable after V-1 passes, so no negative cycle is reachable from the source.");
                return;
            }
            log("Negative cycle question answered: " + label);
            if (!hasCycle_) { note("Correct: no reachable negative cycle."); endRound(); return; }
            phase_ = Phase::CycleEdge;
            note("Correct! Now find a street that still relaxes.");
            for (size_t i = 0; i < finalRelaxed_.size(); ++i) em_[finalRelaxed_[i]] = Mark::Frontier;
        }
    }

protected:
    bool correctMove() override {
        if (phase_ == Phase::Passes) {
            List<int> d = dist_, p = parent_, pe = parentEdge_;
            GraphAlgorithms::relaxPass(g_, d, p, pe);
            for (int v = 0; v < g_.vertexCount(); ++v) sel_[v] = d[v] != dist_[v] ? 1 : 0;
            pressButton("Run pass");
            return true;
        }
        if (phase_ == Phase::Question) { pressButton(hasCycle_ ? "Yes" : "No"); return true; }
        clickEdge(finalRelaxed_[0]);
        return true;
    }

private:
    Json rounds_;
    int round_ = 0;
    Graph g_;
    int src_ = 0, dst_ = -1;
    List<int> dist_, parent_, parentEdge_, em_, finalRelaxed_;
    List<char> sel_;
    int passes_ = 0, phase_ = Phase::Passes;
    bool hasCycle_ = false;

    void startRound(int r) {
        round_ = r;
        const Json& j = rounds_[r];
        g_ = loadGraph(j);
        src_ = j.getInt("source", 0);
        dst_ = j.getInt("target", -1);
        dist_.assign(g_.vertexCount(), Graph::kInf);
        parent_.assign(g_.vertexCount(), -1);
        parentEdge_.assign(g_.vertexCount(), -1);
        em_.assign(g_.edgeCount(), Mark::None);
        sel_.assign(g_.vertexCount(), 0);
        dist_[src_] = 0;
        passes_ = 0;
        phase_ = Phase::Passes;
        finalRelaxed_.clear();
        log("Round " + std::to_string(r + 1) + ": Bellman-Ford from " + g_.label(src_));
    }
    void runPass() {
        List<int> d = dist_, p = parent_, pe = parentEdge_;
        List<int> relaxed;
        bool changed = GraphAlgorithms::relaxPass(g_, d, p, pe, &relaxed);
        int wrong = 0;
        for (int v = 0; v < g_.vertexCount(); ++v) if ((d[v] != dist_[v]) != (sel_[v] != 0)) ++wrong;
        dist_ = d;
        parent_ = p;
        parentEdge_ = pe;
        ++passes_;
        for (int e = 0; e < g_.edgeCount(); ++e) em_[e] = Mark::None;
        for (size_t i = 0; i < relaxed.size(); ++i) em_[relaxed[i]] = Mark::Accepted;
        sel_.assign(g_.vertexCount(), 0);
        log("Pass " + std::to_string(passes_) + ": " + std::to_string(relaxed.size()) + " relaxation(s)");
        if (wrong) mistake("Prediction off by " + std::to_string(wrong) + " vertex(es). The pass was run for you - see the new distances.");
        else note("Prediction correct!");
        if (status != LevelStatus::Playing) return;
        if (!changed || passes_ >= g_.vertexCount() - 1) {
            List<int> d2 = dist_, p2 = parent_, pe2 = parentEdge_;
            finalRelaxed_.clear();
            hasCycle_ = GraphAlgorithms::relaxPass(g_, d2, p2, pe2, &finalRelaxed_);
            phase_ = Phase::Question;
            for (int e = 0; e < g_.edgeCount(); ++e) em_[e] = Mark::None;
        }
    }
    void endRound() {
        if ((size_t)round_ + 1 < rounds_.size()) { startRound(round_ + 1); note("Round cleared! Next toll."); return; }
        win("Bellman-Ford relaxes every edge V-1 times (O(VE)); negative edge weights are fine because distances only improve along real paths. If a V-th pass still improves a distance, a negative cycle is reachable from the source and shortest paths do not exist. A negative cycle that the source cannot reach does not matter.");
    }
};

}  // namespace

Box<Level> makeDijkstraLevel(const LevelDef& d) { return makeBox<DijkstraLevel>(d); }
Box<Level> makeBellmanFordLevel(const LevelDef& d) { return makeBox<BellmanFordLevel>(d); }
