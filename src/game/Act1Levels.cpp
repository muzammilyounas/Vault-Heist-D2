// Act 1 - Map the City: level 1.1 (graph representations) and level 1.2 (BFS, DFS, components, cycle detection).
#include "../core/Containers.h"
#include "Level.h"

namespace {

// ============================================================================================================== 1.1
class RepresentationLevel : public GraphLevel {
public:
    struct Q { static constexpr int Degree = 0, Neighbours = 1, Cell = 2, EdgeCount = 3; };
    struct Question {
        int kind = 0, a = 0, b = 0;
        int number = 0;                // answer of a Degree / EdgeCount / Cell question (Cell: 1 = yes)
        List<int> set;                 // answer of a Neighbours question
    };

    explicit RepresentationLevel(const LevelDef& d) {
        def = d;
        setGraph(loadGraph(d.params));
        src_ = d.params.getInt("source", 0);
        dst_ = d.params.getInt("target", -1);
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        sel_.assign(g_.vertexCount(), 0);
        build((unsigned)d.params.getInt("seed", 1));
        showQuestion();
        reference = "Adjacency list, adjacency matrix and edge list describe the same city map.";
    }

    std::string objective() const override {
        if (status == LevelStatus::Won) return "Map complete: every question answered.";
        const Question& q = qs_[cur_];
        std::string n = "Question " + std::to_string(cur_ + 1) + "/" + std::to_string(qs_.size()) + ": ";
        if (q.kind == Q::Degree) return n + "what is the degree of " + g_.label(q.a) + "? (number of streets at that district)";
        if (q.kind == Q::Neighbours) return n + "click all neighbours of " + g_.label(q.a) + ", then press Confirm.";
        if (q.kind == Q::Cell) return n + "is the matrix entry [" + g_.label(q.a) + "][" + g_.label(q.b) + "] equal to 1? (is there a street " + g_.label(q.a) + " to " + g_.label(q.b) + "?)";
        return n + "how many entries does the edge list contain?";
    }
    std::string phaseTitle() const override { return "Adjacency list, matrix and edge list"; }
    List<std::string> panel() const override {
        List<std::string> p;
        p.push_back("Adjacency list");
        for (int v = 0; v < g_.vertexCount(); ++v) p.push_back("  " + g_.adjacencyListText(v));
        p.push_back("Adjacency matrix");
        std::string head = "     ";
        for (int v = 0; v < g_.vertexCount(); ++v) head += g_.label(v) + "  ";
        p.push_back(head);
        List<List<int>> m = g_.adjacencyMatrix();
        for (int u = 0; u < g_.vertexCount(); ++u) {
            std::string row = "  " + g_.label(u) + "  ";
            for (int v = 0; v < g_.vertexCount(); ++v) row += std::to_string(m[u][v]) + "  ";
            p.push_back(row);
        }
        p.push_back("Edge list");
        std::string line;
        int per = 0;
        for (int e = 0; e < g_.edgeCount(); ++e) {
            line += (per ? "   " : "  ") + g_.label(g_.edge(e).from) + "-" + g_.label(g_.edge(e).to);
            if (++per == 4) { p.push_back(line); line.clear(); per = 0; }
        }
        if (!line.empty()) p.push_back(line);
        return p;
    }
    std::string edgeBadge(int e) const override { (void)e; return ""; }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status != LevelStatus::Playing) return b;
        int k = qs_[cur_].kind;
        if (k == Q::Degree || k == Q::EdgeCount) for (int i = 0; i <= 9; ++i) b.push_back(std::to_string(i));
        else if (k == Q::Cell) { b.push_back("Yes"); b.push_back("No"); }
        else b.push_back("Confirm");
        return b;
    }

    void clickVertex(int v) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        if (qs_[cur_].kind != Q::Neighbours) { note("This question is answered with the buttons."); return; }
        sel_[v] = sel_[v] ? 0 : 1;
        vm_[v] = sel_[v] ? Mark::Selected : Mark::None;
    }

    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        const Question& q = qs_[cur_];
        bool ok = false;
        std::string wrong;
        if (q.kind == Q::Neighbours) {
            if (label != "Confirm") return;
            int miss = 0, extra = 0;
            for (int v = 0; v < g_.vertexCount(); ++v) {
                bool want = indexOf(q.set, v) >= 0;
                if (want && !sel_[v]) ++miss;
                if (!want && sel_[v]) ++extra;
            }
            ok = miss == 0 && extra == 0;
            wrong = std::to_string(miss) + " neighbour(s) missing, " + std::to_string(extra) + " wrong.";
        } else if (q.kind == Q::Cell) {
            ok = (label == "Yes") == (q.number == 1);
            if (label != "Yes" && label != "No") return;
            wrong = "Look at row " + g_.label(q.a) + " of the matrix.";
        } else {
            ok = label == std::to_string(q.number);
            wrong = "That is not the right number.";
        }
        if (!ok) { mistake(wrong); return; }
        log("Question " + std::to_string(cur_ + 1) + " answered correctly: " + (q.kind == Q::Neighbours ? "neighbours of " + g_.label(q.a) : label));
        note("Correct!");
        ++cur_;
        if ((size_t)cur_ >= qs_.size()) {
            clearMarks();
            win("Every representation stores the same graph. The adjacency list needs O(V+E) space and lists a vertex's neighbours directly; the matrix needs O(V^2) space but answers 'is there a street u-v?' in O(1); the edge list needs O(E) space and is what Kruskal sorts.");
            return;
        }
        showQuestion();
    }

protected:
    bool correctMove() override {
        const Question& q = qs_[cur_];
        if (q.kind == Q::Neighbours) {
            for (int v = 0; v < g_.vertexCount(); ++v) { sel_[v] = indexOf(q.set, v) >= 0 ? 1 : 0; vm_[v] = sel_[v] ? Mark::Selected : Mark::None; }
            pressButton("Confirm");
        } else if (q.kind == Q::Cell) pressButton(q.number == 1 ? "Yes" : "No");
        else pressButton(std::to_string(q.number));
        return true;
    }

private:
    List<Question> qs_;
    int cur_ = 0;
    List<char> sel_;

    void showQuestion() {
        clearMarks();
        sel_.assign(g_.vertexCount(), 0);
        const Question& q = qs_[cur_];
        vm_[q.a] = Mark::Current;
        if (q.kind == Q::Cell) vm_[q.b] = Mark::Current;
    }

    void build(unsigned seed) {
        Rng rng(seed);
        int n = g_.vertexCount();
        // a connected street exists / does not exist for the matrix questions
        int yesU = 0, yesV = 0, noU = 0, noV = 1;
        int pick = rng.range(0, g_.edgeCount() - 1);                      // an existing street for the "yes" matrix question
        yesU = g_.edge(pick).from;
        yesV = g_.edge(pick).to;
        for (int tries = 0; tries < 100; ++tries) {
            int u = rng.range(0, n - 1), v = rng.range(0, n - 1);
            if (u != v && !g_.hasArc(u, v)) { noU = u; noV = v; break; }
        }
        int best = 0;
        for (int v = 1; v < n; ++v) if (g_.degree(v) > g_.degree(best)) best = v;
        int kinds[6] = {Q::Degree, Q::Neighbours, Q::Cell, Q::EdgeCount, Q::Neighbours, Q::Cell};
        int used = -1;
        for (int i = 0; i < 6; ++i) {
            Question q;
            q.kind = kinds[i];
            if (q.kind == Q::Cell) {
                q.a = i == 2 ? yesU : noU;
                q.b = i == 2 ? yesV : noV;
                q.number = g_.hasArc(q.a, q.b) ? 1 : 0;
            } else if (q.kind == Q::EdgeCount) {
                q.number = g_.edgeCount();
            } else {
                int v = i == 0 ? best : rng.range(0, n - 1);
                while (v == used) v = rng.range(0, n - 1);
                used = v;
                q.a = v;
                q.number = g_.degree(v);
                q.set = g_.neighbours(v);
            }
            qs_.push_back(q);
        }
    }
};

// ============================================================================================================== 1.2
class TraversalLevel : public GraphLevel {
public:
    struct Phase { static constexpr int Bfs = 0, Dfs = 1, Components = 2, Cycle = 3; };

    explicit TraversalLevel(const LevelDef& d) {
        def = d;
        setGraph(loadGraph(d.params));
        src_ = d.params.getInt("source", 0);
        dst_ = d.params.getInt("target", -1);
        score.setBudget(d.params.getInt("heatBudget", 10), d.params.getInt("penalty", 2));
        comps_ = GraphAlgorithms::components(g_);
        bridges_ = GraphAlgorithms::bridges(g_);
        refCycle_ = GraphAlgorithms::findCycleUndirected(g_);
        startBfs();
        reference = "BFS order from " + g_.label(src_) + ": " + vertexListText(g_, GraphAlgorithms::bfs(g_, src_).order) +
                    "; components: " + std::to_string(comps_.count) + "; a cycle exists: " + (refCycle_.hasCycle ? "yes (" + vertexListText(g_, refCycle_.vertices) + ")" : "no");
    }

    std::string phaseTitle() const override {
        if (phase_ == Phase::Bfs) return "Breadth-first search";
        if (phase_ == Phase::Dfs) return "Depth-first search";
        if (phase_ == Phase::Components) return "Connected components";
        return "Cycle detection";
    }
    std::string objective() const override {
        if (status == LevelStatus::Won) return "Districts scouted: BFS, DFS, components and a cycle found.";
        if (phase_ == Phase::Bfs) return "BFS from " + g_.label(src_) + ": click the vertex that BFS visits next (the FRONT of the queue).";
        if (phase_ == Phase::Dfs) return "DFS from " + g_.label(src_) + ": click an unvisited neighbour of the vertex on top of the stack.";
        if (phase_ == Phase::Components) return "How many connected components does the district map have?";
        return "Click a street that lies on a cycle.";
    }
    List<std::string> panel() const override {
        List<std::string> p;
        if (phase_ == Phase::Bfs) {
            p.push_back("Queue (front first): " + queueText());
            p.push_back("Visit order: " + (order_.empty() ? std::string("-") : vertexListText(g_, order_)));
            p.push_back("Layer of each vertex: " + layers());
        } else if (phase_ == Phase::Dfs) {
            p.push_back("Stack (bottom ... top): " + stackText());
            p.push_back("Visit order: " + (order_.empty() ? std::string("-") : vertexListText(g_, order_)));
            p.push_back("When the top vertex has no unvisited neighbour it is popped automatically (backtracking).");
        } else if (phase_ == Phase::Components) {
            p.push_back("BFS and DFS only reached the component of " + g_.label(src_) + ".");
            p.push_back("Count the separate groups of connected districts.");
        } else {
            p.push_back("A cycle is a closed loop of streets. A street on a cycle is not a bridge:");
            p.push_back("removing it keeps its districts connected.");
        }
        return p;
    }
    std::string edgeBadge(int e) const override { (void)e; return ""; }
    List<std::string> buttons() const override {
        List<std::string> b;
        if (status == LevelStatus::Playing && phase_ == Phase::Components) for (int i = 1; i <= 5; ++i) b.push_back(std::to_string(i));
        return b;
    }

    void clickVertex(int v) override {
        if (status != LevelStatus::Playing) return;
        beginAction();
        if (phase_ == Phase::Bfs) bfsClick(v);
        else if (phase_ == Phase::Dfs) dfsClick(v);
        else note("This step is answered with the buttons or by clicking a street.");
    }
    void clickEdge(int e) override {
        if (status != LevelStatus::Playing || phase_ != Phase::Cycle) return;
        beginAction();
        bool onCycle = refCycle_.hasCycle;
        for (size_t i = 0; i < bridges_.bridges.size(); ++i) if (bridges_.bridges[i] == e) onCycle = false;
        if (!onCycle) { mistake("That street is a bridge: no cycle passes through it."); return; }
        em_[e] = Mark::Accepted;
        log("Cycle street " + g_.edgeText(e) + " found");
        win("A graph has an undirected cycle exactly when DFS meets an already visited vertex through an edge that is not the one it came by. BFS and DFS both run in O(V+E) with adjacency lists and find all vertices of one component; repeating them from every unvisited vertex counts the components.");
    }
    void pressButton(const std::string& label) override {
        if (status != LevelStatus::Playing || phase_ != Phase::Components) return;
        beginAction();
        if (label != std::to_string(comps_.count)) { mistake("Count again: every group of districts that cannot reach each other is one component."); return; }
        log("Components answered: " + label);
        note("Correct: " + label + " components.");
        phase_ = Phase::Cycle;
        clearMarks();
        for (int v = 0; v < g_.vertexCount(); ++v) vm_[v] = Mark::Visited;
    }

protected:
    bool correctMove() override {
        if (phase_ == Phase::Bfs) { clickVertex(queue_.front()); return true; }
        if (phase_ == Phase::Dfs) {
            int top = stack_.top();
            for (const Arc& a : g_.adj(top)) if (!seen_[a.to]) { clickVertex(a.to); return true; }
            return false;
        }
        if (phase_ == Phase::Components) { pressButton(std::to_string(comps_.count)); return true; }
        for (int e = 0; e < g_.edgeCount(); ++e) {
            bool br = false;
            for (size_t i = 0; i < bridges_.bridges.size(); ++i) if (bridges_.bridges[i] == e) br = true;
            if (!br) { clickEdge(e); return true; }
        }
        return false;
    }

private:
    int phase_ = Phase::Bfs;
    Queue<int> queue_;
    Stack<int> stack_;
    List<char> seen_;
    List<int> order_, depth_;
    ComponentResult comps_;
    BridgeResult bridges_;
    CycleResult refCycle_;

    std::string queueText() const {
        std::string s = "[";
        for (size_t i = 0; i < queue_.size(); ++i) s += (i ? ", " : "") + g_.label(queue_.at(i));
        return s + "]";
    }
    std::string stackText() const {
        std::string s = "[";
        for (size_t i = 0; i < stack_.size(); ++i) s += (i ? ", " : "") + g_.label(stack_.at(i));
        return s + "]";
    }
    std::string layers() const {
        std::string s;
        for (int v = 0; v < g_.vertexCount(); ++v) if (depth_[v] >= 0) s += g_.label(v) + "=" + std::to_string(depth_[v]) + " ";
        return s.empty() ? "-" : s;
    }

    void startBfs() {
        phase_ = Phase::Bfs;
        clearMarks();
        seen_.assign(g_.vertexCount(), 0);
        depth_.assign(g_.vertexCount(), -1);
        order_.clear();
        queue_.clear();
        seen_[src_] = 1;
        depth_[src_] = 0;
        queue_.push(src_);
        vm_[src_] = Mark::Frontier;
        log("BFS starts at " + g_.label(src_));
    }
    void bfsClick(int v) {
        if (queue_.empty() || v != queue_.front()) {
            mistake("Not that one: BFS takes the vertex at the FRONT of the queue (" + (queue_.empty() ? std::string("-") : g_.label(queue_.front())) + ").");
            return;
        }
        int u = queue_.pop();
        order_.push_back(u);
        vm_[u] = Mark::Visited;
        for (const Arc& a : g_.adj(u)) {
            if (seen_[a.to]) continue;
            seen_[a.to] = 1;
            depth_[a.to] = depth_[u] + 1;
            queue_.push(a.to);
            vm_[a.to] = Mark::Frontier;
            em_[a.edge] = Mark::Accepted;
        }
        log("BFS visits " + g_.label(u) + "; queue " + queueText());
        if (queue_.empty()) {
            note("BFS finished. Now DFS from " + g_.label(src_) + ".");
            startDfs();
        }
    }

    void startDfs() {
        phase_ = Phase::Dfs;
        clearMarks();
        seen_.assign(g_.vertexCount(), 0);
        order_.clear();
        stack_.clear();
        seen_[src_] = 1;
        order_.push_back(src_);
        stack_.push(src_);
        vm_[src_] = Mark::Current;
        log("DFS starts at " + g_.label(src_));
        backtrack();
    }
    bool hasUnseenNeighbour(int u) const {
        for (const Arc& a : g_.adj(u)) if (!seen_[a.to]) return true;
        return false;
    }
    void backtrack() {                                           // pop vertices that have nothing left to explore
        while (!stack_.empty() && !hasUnseenNeighbour(stack_.top())) {
            vm_[stack_.top()] = Mark::Visited;
            stack_.pop();
        }
        if (!stack_.empty()) { vm_[stack_.top()] = Mark::Current; return; }
        phase_ = Phase::Components;
        clearMarks();
        for (int v = 0; v < g_.vertexCount(); ++v) vm_[v] = Mark::Visited;
        log("DFS finished");
    }
    void dfsClick(int v) {
        int top = stack_.top();
        bool ok = false;
        int edge = -1;
        for (const Arc& a : g_.adj(top)) if (a.to == v && !seen_[v]) { ok = true; edge = a.edge; break; }
        if (!ok) {
            mistake(seen_[v] ? g_.label(v) + " is already visited." : g_.label(v) + " is not a neighbour of " + g_.label(top) + " (top of the stack).");
            return;
        }
        seen_[v] = 1;
        order_.push_back(v);
        stack_.push(v);
        vm_[top] = Mark::Frontier;
        vm_[v] = Mark::Current;
        em_[edge] = Mark::Accepted;
        log("DFS goes " + g_.label(top) + " -> " + g_.label(v) + "; stack " + stackText());
        backtrack();
    }
};

}  // namespace

Box<Level> makeRepresentationLevel(const LevelDef& d) { return makeBox<RepresentationLevel>(d); }
Box<Level> makeTraversalLevel(const LevelDef& d) { return makeBox<TraversalLevel>(d); }
