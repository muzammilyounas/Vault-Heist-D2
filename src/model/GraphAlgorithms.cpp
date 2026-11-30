#include "GraphAlgorithms.h"
#include "../core/Containers.h"

std::string distText(int d) { return d >= Graph::kInf ? "inf" : std::to_string(d); }

std::string vertexListText(const Graph& g, const List<int>& v) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? ", " : "") + g.label(v[i]);
    return s;
}

namespace {

// Records snapshots: keeps the current vertex / edge marks and copies them into a step.
struct Rec {
    const Graph& g;
    StepList* out;
    List<int> vm, em;
    Rec(const Graph& graph, StepList* o) : g(graph), out(o) {
        vm.assign(g.vertexCount(), Mark::None);
        em.assign(g.edgeCount(), Mark::None);
    }
    void push(const std::string& text, const List<std::string>& state = List<std::string>()) {
        if (!out) return;
        AlgoStep s;
        s.text = text;
        s.vmark = vm;
        s.emark = em;
        s.state = state;
        out->push_back(s);
    }
};

std::string queueText(const Graph& g, const Queue<int>& q) {
    std::string s = "[";
    for (size_t i = 0; i < q.size(); ++i) s += (i ? ", " : "") + g.label(q.at(i));
    return s + "]";
}

std::string stackText(const Graph& g, const Stack<int>& st) {   // bottom ... top
    std::string s = "[";
    for (size_t i = 0; i < st.size(); ++i) s += (i ? ", " : "") + g.label(st.at(i));
    return s + "]";
}

std::string distTable(const Graph& g, const List<int>& dist) {
    std::string s;
    for (int v = 0; v < g.vertexCount(); ++v) s += (v ? "  " : "") + g.label(v) + "=" + distText(dist[v]);
    return s;
}

struct EdgeKey {
    int w = 0, id = 0;
    bool operator<(const EdgeKey& o) const { return w < o.w || (w == o.w && id < o.id); }
};

struct HeapItem {                 // Dijkstra
    int d = 0, v = 0;
    bool operator<(const HeapItem& o) const { return d < o.d || (d == o.d && v < o.v); }
};

struct Cand {                     // Prim: a crossing edge
    int w = 0, edge = 0, to = 0;
    bool operator<(const Cand& o) const { return w < o.w || (w == o.w && (edge < o.edge || (edge == o.edge && to < o.to))); }
};

std::string setsText(const Graph& g, const UnionFind& uf) {
    std::string s;
    List<char> done;
    done.assign(g.vertexCount(), 0);
    for (int v = 0; v < g.vertexCount(); ++v) {
        if (done[v]) continue;
        int root = uf.findConst(v);
        s += "{";
        bool first = true;
        for (int u = v; u < g.vertexCount(); ++u)
            if (!done[u] && uf.findConst(u) == root) {
                done[u] = 1;
                s += (first ? "" : ",") + g.label(u);
                first = false;
            }
        s += "} ";
    }
    return s;
}

std::string edgeLabel(const Graph& g, int e) {
    const Edge& d = g.edge(e);
    return g.label(d.from) + (d.directed ? "->" : "-") + g.label(d.to);
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------- BFS
TraversalResult GraphAlgorithms::bfs(const Graph& g, int src, StepList* steps) {
    int n = g.vertexCount();
    TraversalResult r;
    r.parent.assign(n, -1);
    r.parentEdge.assign(n, -1);
    r.depth.assign(n, -1);
    Rec rec(g, steps);
    Queue<int> q;
    r.depth[src] = 0;
    q.push(src);
    rec.vm[src] = Mark::Frontier;
    {
        List<std::string> st;
        st.push_back("Queue: " + queueText(g, q));
        st.push_back("Order: -");
        rec.push("Start at " + g.label(src) + " and put it in the queue.", st);
    }
    while (!q.empty()) {
        int u = q.pop();
        r.order.push_back(u);
        rec.vm[u] = Mark::Current;
        std::string found;
        for (const Arc& a : g.adj(u)) {
            if (r.depth[a.to] >= 0) continue;
            r.depth[a.to] = r.depth[u] + 1;
            r.parent[a.to] = u;
            r.parentEdge[a.to] = a.edge;
            q.push(a.to);
            rec.vm[a.to] = Mark::Frontier;
            rec.em[a.edge] = Mark::Accepted;
            found += (found.empty() ? "" : ", ") + g.label(a.to);
        }
        List<std::string> st;
        st.push_back("Queue: " + queueText(g, q));
        st.push_back("Order: " + vertexListText(g, r.order));
        rec.push("Dequeue " + g.label(u) + " (layer " + std::to_string(r.depth[u]) + "); " +
                 (found.empty() ? "no new neighbours." : "new neighbours: " + found + "."), st);
        rec.vm[u] = Mark::Visited;
    }
    return r;
}

// ---------------------------------------------------------------------------------------------------------------- DFS
TraversalResult GraphAlgorithms::dfs(const Graph& g, int src, StepList* steps) {
    int n = g.vertexCount();
    TraversalResult r;
    r.parent.assign(n, -1);
    r.parentEdge.assign(n, -1);
    r.depth.assign(n, -1);
    List<int> next;
    next.assign(n, 0);             // index of the next arc to try at every vertex
    Rec rec(g, steps);
    Stack<int> st;
    r.depth[src] = 0;
    r.order.push_back(src);
    st.push(src);
    rec.vm[src] = Mark::Current;
    {
        List<std::string> s;
        s.push_back("Stack: " + stackText(g, st));
        s.push_back("Order: " + vertexListText(g, r.order));
        rec.push("Start at " + g.label(src) + " and push it on the stack.", s);
    }
    while (!st.empty()) {
        int u = st.top();
        const List<Arc>& arcs = g.adj(u);
        while ((size_t)next[u] < arcs.size() && r.depth[arcs[next[u]].to] >= 0) ++next[u];
        if ((size_t)next[u] < arcs.size()) {
            const Arc& a = arcs[next[u]++];
            r.depth[a.to] = r.depth[u] + 1;
            r.parent[a.to] = u;
            r.parentEdge[a.to] = a.edge;
            r.order.push_back(a.to);
            st.push(a.to);
            rec.vm[u] = Mark::Frontier;
            rec.vm[a.to] = Mark::Current;
            rec.em[a.edge] = Mark::Accepted;
            List<std::string> s;
            s.push_back("Stack: " + stackText(g, st));
            s.push_back("Order: " + vertexListText(g, r.order));
            rec.push("Go from " + g.label(u) + " to unvisited " + g.label(a.to) + ".", s);
        } else {
            st.pop();
            rec.vm[u] = Mark::Visited;
            if (!st.empty()) rec.vm[st.top()] = Mark::Current;
            List<std::string> s;
            s.push_back("Stack: " + stackText(g, st));
            s.push_back("Order: " + vertexListText(g, r.order));
            rec.push(g.label(u) + " has no unvisited neighbour: backtrack.", s);
        }
    }
    return r;
}

ComponentResult GraphAlgorithms::components(const Graph& g) {
    int n = g.vertexCount();
    ComponentResult r;
    r.comp.assign(n, -1);
    for (int s = 0; s < n; ++s) {
        if (r.comp[s] >= 0) continue;
        Queue<int> q;
        r.comp[s] = r.count;
        q.push(s);
        while (!q.empty()) {
            int u = q.pop();
            for (const Arc& a : g.adj(u))
                if (r.comp[a.to] < 0) { r.comp[a.to] = r.count; q.push(a.to); }
        }
        ++r.count;
    }
    return r;
}

CycleResult GraphAlgorithms::findCycleUndirected(const Graph& g) {
    int n = g.vertexCount();
    CycleResult res;
    List<int> parent, parentEdge, depth, next;
    parent.assign(n, -1);
    parentEdge.assign(n, -1);
    depth.assign(n, -1);
    next.assign(n, 0);
    for (int s = 0; s < n && !res.hasCycle; ++s) {
        if (depth[s] >= 0) continue;
        Stack<int> st;
        depth[s] = 0;
        st.push(s);
        while (!st.empty() && !res.hasCycle) {
            int u = st.top();
            const List<Arc>& arcs = g.adj(u);
            if ((size_t)next[u] >= arcs.size()) { st.pop(); continue; }
            const Arc a = arcs[next[u]++];
            if (a.edge == parentEdge[u]) continue;              // do not walk back over the edge we came by (parallel edges still count)
            if (depth[a.to] < 0) {
                depth[a.to] = depth[u] + 1;
                parent[a.to] = u;
                parentEdge[a.to] = a.edge;
                st.push(a.to);
            } else {                                            // reached a visited vertex through another edge: a cycle
                res.hasCycle = true;
                res.edge = a.edge;
                int x = u;
                res.vertices.push_back(x);
                while (x != a.to && x >= 0) { x = parent[x]; if (x >= 0) res.vertices.push_back(x); }
            }
        }
    }
    return res;
}

List<int> GraphAlgorithms::pathTo(const List<int>& parent, int src, int dst) {
    List<int> path;
    if (dst == src) { path.push_back(src); return path; }
    if (parent[dst] < 0) return path;
    int x = dst;
    int guard = (int)parent.size() + 1;
    while (x >= 0 && guard-- > 0) {
        path.push_back(x);
        if (x == src) break;
        x = parent[x];
    }
    if (path.empty() || path.back() != src) return List<int>();
    reverseList(path);
    return path;
}

// ---------------------------------------------------------------------------------------------------------------- Dijkstra
PathResult GraphAlgorithms::dijkstra(const Graph& g, int src, StepList* steps) {
    int n = g.vertexCount();
    PathResult r;
    r.dist.assign(n, Graph::kInf);
    r.parent.assign(n, -1);
    r.parentEdge.assign(n, -1);
    if (g.hasNegativeWeight()) { r.rejected = true; return r; }     // correctness condition: all weights must be non-negative
    Rec rec(g, steps);
    List<char> settled;
    settled.assign(n, 0);
    MinHeap<HeapItem> heap;
    r.dist[src] = 0;
    HeapItem first;
    first.d = 0;
    first.v = src;
    heap.push(first);
    rec.vm[src] = Mark::Frontier;
    {
        List<std::string> st;
        st.push_back("Distances: " + distTable(g, r.dist));
        rec.push("Distance of " + g.label(src) + " is 0, all others are infinite.", st);
    }
    while (!heap.empty()) {
        HeapItem top = heap.pop();
        int u = top.v;
        if (settled[u] || top.d != r.dist[u]) continue;            // stale heap entry (lazy deletion)
        settled[u] = 1;
        rec.vm[u] = Mark::Current;
        std::string what = "Settle " + g.label(u) + " (distance " + std::to_string(r.dist[u]) + ").";
        for (const Arc& a : g.adj(u)) {
            if (settled[a.to]) continue;
            int nd = r.dist[u] + g.edge(a.edge).weight;
            if (nd < r.dist[a.to]) {
                what += " Relax " + g.label(u) + "-" + g.label(a.to) + ": " + g.label(a.to) + " = " + std::to_string(nd) + ".";
                if (r.parentEdge[a.to] >= 0) rec.em[r.parentEdge[a.to]] = Mark::None;
                r.dist[a.to] = nd;
                r.parent[a.to] = u;
                r.parentEdge[a.to] = a.edge;
                rec.em[a.edge] = Mark::Accepted;
                rec.vm[a.to] = Mark::Frontier;
                HeapItem it;
                it.d = nd;
                it.v = a.to;
                heap.push(it);
            }
        }
        List<std::string> st;
        st.push_back("Distances: " + distTable(g, r.dist));
        std::string h = "Heap:";
        for (size_t i = 0; i < heap.size(); ++i) h += " (" + std::to_string(heap.at(i).d) + "," + g.label(heap.at(i).v) + ")";
        st.push_back(h);
        rec.push(what, st);
        rec.vm[u] = Mark::Visited;
    }
    return r;
}

// ---------------------------------------------------------------------------------------------------------------- Bellman-Ford
bool GraphAlgorithms::relaxPass(const Graph& g, List<int>& dist, List<int>& parent, List<int>& parentEdge, List<int>* relaxed) {
    bool changed = false;
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge& d = g.edge(e);
        for (int dir = 0; dir < 2; ++dir) {
            if (dir == 1 && d.directed) break;                  // an undirected edge can be used both ways
            int u = dir == 0 ? d.from : d.to, v = dir == 0 ? d.to : d.from;
            if (dist[u] >= Graph::kInf) continue;
            if (dist[u] + d.weight < dist[v]) {
                dist[v] = dist[u] + d.weight;
                parent[v] = u;
                parentEdge[v] = e;
                changed = true;
                if (relaxed) relaxed->push_back(e);
            }
        }
    }
    return changed;
}

PathResult GraphAlgorithms::bellmanFord(const Graph& g, int src, StepList* steps) {
    int n = g.vertexCount();
    PathResult r;
    r.dist.assign(n, Graph::kInf);
    r.parent.assign(n, -1);
    r.parentEdge.assign(n, -1);
    r.dist[src] = 0;
    Rec rec(g, steps);
    rec.vm[src] = Mark::Visited;
    {
        List<std::string> st;
        st.push_back("Distances: " + distTable(g, r.dist));
        rec.push("Distance of " + g.label(src) + " is 0, all others are infinite.", st);
    }
    int pass = 0;
    bool changed = true;
    while (pass < n - 1 && changed) {
        ++pass;
        List<int> relaxed;
        changed = relaxPass(g, r.dist, r.parent, r.parentEdge, &relaxed);
        for (int e = 0; e < g.edgeCount(); ++e) rec.em[e] = Mark::None;
        for (size_t i = 0; i < relaxed.size(); ++i) rec.em[relaxed[i]] = Mark::Accepted;
        for (int v = 0; v < n; ++v) rec.vm[v] = r.dist[v] < Graph::kInf ? Mark::Visited : Mark::None;
        List<std::string> st;
        st.push_back("Distances: " + distTable(g, r.dist));
        rec.push("Pass " + std::to_string(pass) + ": " + std::to_string(relaxed.size()) + " relaxation(s)" + (changed ? "." : ", no change."), st);
    }
    r.passes = pass;
    // pass V: if a distance still improves, a negative cycle is reachable from the source
    List<int> d2 = r.dist, p2 = r.parent, pe2 = r.parentEdge, relaxed;
    if (relaxPass(g, d2, p2, pe2, &relaxed)) {
        r.negativeCycle = true;
        int v = -1;
        for (int u = 0; u < n && v < 0; ++u) if (d2[u] < r.dist[u]) v = u;
        for (int i = 0; i < n && p2[v] >= 0; ++i) v = p2[v];     // walk back V times: certainly inside the cycle
        int x = v;
        do { r.cycle.push_back(x); x = p2[x]; } while (x != v && (int)r.cycle.size() <= n);
        reverseList(r.cycle);
        for (int e = 0; e < g.edgeCount(); ++e) rec.em[e] = Mark::None;
        for (size_t i = 0; i < relaxed.size(); ++i) rec.em[relaxed[i]] = Mark::Rejected;
        List<std::string> st;
        st.push_back("Distances: " + distTable(g, d2));
        st.push_back("Negative cycle: " + vertexListText(g, r.cycle));
        rec.push("Pass " + std::to_string(n) + " still improves a distance: a negative cycle is reachable.", st);
    } else {
        List<std::string> st;
        st.push_back("Distances: " + distTable(g, r.dist));
        rec.push("Pass " + std::to_string(n) + " changes nothing: no negative cycle is reachable.", st);
    }
    return r;
}

// ---------------------------------------------------------------------------------------------------------------- spanning trees
List<int> GraphAlgorithms::edgesByWeight(const Graph& g) {
    List<EdgeKey> keys;
    for (int e = 0; e < g.edgeCount(); ++e) {
        EdgeKey k;
        k.w = g.edge(e).weight;
        k.id = e;
        keys.push_back(k);
    }
    sortAsc(keys);
    List<int> ids;
    for (size_t i = 0; i < keys.size(); ++i) ids.push_back(keys[i].id);
    return ids;
}

MstResult GraphAlgorithms::kruskal(const Graph& g, StepList* steps) {
    int n = g.vertexCount();
    MstResult r;
    UnionFind uf(n);
    Rec rec(g, steps);
    List<int> order = edgesByWeight(g);
    {
        List<std::string> st;
        st.push_back("Sets: " + setsText(g, uf));
        rec.push("Sort the edges by weight; every vertex starts in its own set.", st);
    }
    for (size_t i = 0; i < order.size(); ++i) {
        int e = order[i];
        const Edge& d = g.edge(e);
        rec.em[e] = Mark::Current;
        bool join = uf.unite(d.from, d.to);
        std::string txt = "Edge " + edgeLabel(g, e) + " (" + std::to_string(d.weight) + "): ";
        if (join) {
            r.edges.push_back(e);
            r.total += d.weight;
            rec.em[e] = Mark::Accepted;
            rec.vm[d.from] = Mark::Accepted;
            rec.vm[d.to] = Mark::Accepted;
            txt += "different sets, accept.";
        } else {
            rec.em[e] = Mark::Rejected;
            txt += "same set, it would close a cycle: reject.";
        }
        List<std::string> st;
        st.push_back("Sets: " + setsText(g, uf));
        st.push_back("Total weight: " + std::to_string(r.total));
        rec.push(txt, st);
    }
    r.components = uf.sets();
    r.spanning = (r.components <= 1);
    return r;
}

MstResult GraphAlgorithms::prim(const Graph& g, int start, StepList* steps) {
    int n = g.vertexCount();
    MstResult r;
    List<char> inTree;
    inTree.assign(n, 0);
    Rec rec(g, steps);
    MinHeap<Cand> heap;
    for (int round = -1; round < n; ++round) {                  // round -1 = the requested start, then any vertex still outside (forest)
        int s = round < 0 ? start : round;
        if (inTree[s]) continue;
        ++r.components;
        inTree[s] = 1;
        rec.vm[s] = Mark::Accepted;
        auto pushEdges = [&](int u) {
            for (const Arc& a : g.adj(u)) {
                if (inTree[a.to]) continue;
                Cand c;
                c.w = g.edge(a.edge).weight;
                c.edge = a.edge;
                c.to = a.to;
                heap.push(c);
                rec.em[a.edge] = Mark::Frontier;
            }
        };
        pushEdges(s);
        {
            List<std::string> st;
            st.push_back("Total weight: " + std::to_string(r.total));
            rec.push((r.components == 1 ? "Start the tree at " : "Graph is disconnected: start a new tree at ") + g.label(s) + ".", st);
        }
        while (!heap.empty()) {
            Cand c = heap.pop();
            if (inTree[c.to]) continue;                            // both ends are already in the tree
            inTree[c.to] = 1;
            r.edges.push_back(c.edge);
            r.total += c.w;
            rec.em[c.edge] = Mark::Accepted;
            rec.vm[c.to] = Mark::Accepted;
            pushEdges(c.to);
            List<std::string> st;
            std::string h = "Candidates:";
            for (size_t i = 0; i < heap.size(); ++i)
                if (!inTree[heap.at(i).to]) h += " " + edgeLabel(g, heap.at(i).edge) + "(" + std::to_string(heap.at(i).w) + ")";
            st.push_back(h);
            st.push_back("Total weight: " + std::to_string(r.total));
            rec.push("Cheapest crossing edge " + edgeLabel(g, c.edge) + " (" + std::to_string(c.w) + "): add " + g.label(c.to) + ".", st);
        }
    }
    r.spanning = (r.components <= 1);
    return r;
}

// ---------------------------------------------------------------------------------------------------------------- topological sort
TopoResult GraphAlgorithms::kahn(const Graph& g, StepList* steps) {
    int n = g.vertexCount();
    TopoResult r;
    List<int> indeg;
    indeg.assign(n, 0);
    for (int e = 0; e < g.edgeCount(); ++e) ++indeg[g.edge(e).to];
    Rec rec(g, steps);
    Queue<int> q;
    for (int v = 0; v < n; ++v) if (indeg[v] == 0) { q.push(v); rec.vm[v] = Mark::Frontier; }
    {
        List<std::string> st;
        st.push_back("Queue: " + queueText(g, q));
        rec.push("Vertices with in-degree 0 wait in the queue.", st);
    }
    while (!q.empty()) {
        int u = q.pop();
        r.order.push_back(u);
        rec.vm[u] = Mark::Visited;
        for (const Arc& a : g.adj(u)) {
            rec.em[a.edge] = Mark::Accepted;
            if (--indeg[a.to] == 0) { q.push(a.to); rec.vm[a.to] = Mark::Frontier; }
        }
        List<std::string> st;
        st.push_back("Queue: " + queueText(g, q));
        st.push_back("Order: " + vertexListText(g, r.order));
        rec.push("Output " + g.label(u) + " and remove its outgoing edges.", st);
    }
    r.hasCycle = (int)r.order.size() < n;
    if (r.hasCycle) {
        for (int v = 0; v < n; ++v) if (rec.vm[v] != Mark::Visited) rec.vm[v] = Mark::Rejected;
        List<std::string> st;
        st.push_back("Output " + std::to_string(r.order.size()) + " of " + std::to_string(n) + " vertices.");
        rec.push("The queue is empty but vertices are left: a directed cycle makes an order impossible.", st);
    }
    return r;
}

// ---------------------------------------------------------------------------------------------------------------- bipartite
BipartiteResult GraphAlgorithms::bipartite(const Graph& g, StepList* steps) {
    int n = g.vertexCount();
    BipartiteResult r;
    r.color.assign(n, -1);
    Rec rec(g, steps);
    for (int s = 0; s < n && r.bipartite; ++s) {
        if (r.color[s] >= 0) continue;
        r.color[s] = 0;
        rec.vm[s] = Mark::GroupA;
        Queue<int> q;
        q.push(s);
        {
            List<std::string> st;
            st.push_back("Queue: " + queueText(g, q));
            rec.push("Colour " + g.label(s) + " with group A.", st);
        }
        while (!q.empty() && r.bipartite) {
            int u = q.pop();
            std::string txt = "Visit " + g.label(u) + ":";
            for (const Arc& a : g.adj(u)) {
                if (r.color[a.to] < 0) {
                    r.color[a.to] = 1 - r.color[u];
                    rec.vm[a.to] = r.color[a.to] == 0 ? Mark::GroupA : Mark::GroupB;
                    q.push(a.to);
                    txt += " " + g.label(a.to) + " -> " + (r.color[a.to] == 0 ? "A" : "B") + ";";
                } else if (r.color[a.to] == r.color[u]) {
                    r.bipartite = false;
                    r.conflictEdge = a.edge;
                    rec.em[a.edge] = Mark::Rejected;
                    txt += " conflict on " + edgeLabel(g, a.edge) + ": both ends have the same group.";
                    break;
                }
            }
            List<std::string> st;
            st.push_back("Queue: " + queueText(g, q));
            rec.push(txt, st);
        }
    }
    return r;
}

// ---------------------------------------------------------------------------------------------------------------- bridges / articulation points
namespace {
struct BridgeDfs {
    const Graph& g;
    Rec& rec;
    BridgeResult& res;
    List<char> isCut;
    int timer = 0;
    BridgeDfs(const Graph& graph, Rec& r, BridgeResult& out) : g(graph), rec(r), res(out) {}
    void visit(int u, int parentEdge, bool isRoot) {
        res.disc[u] = res.low[u] = ++timer;
        rec.vm[u] = Mark::Current;
        int children = 0;
        for (const Arc& a : g.adj(u)) {
            if (a.edge == parentEdge) continue;
            if (res.disc[a.to] == 0) {
                ++children;
                rec.em[a.edge] = Mark::Accepted;
                visit(a.to, a.edge, false);
                if (res.low[a.to] < res.low[u]) res.low[u] = res.low[a.to];
                if (res.low[a.to] > res.disc[u]) { res.bridges.push_back(a.edge); rec.em[a.edge] = Mark::Rejected; }
                if (!isRoot && res.low[a.to] >= res.disc[u]) isCut[u] = 1;
            } else if (res.disc[a.to] < res.low[u]) {
                res.low[u] = res.disc[a.to];                  // back edge to an ancestor
            }
        }
        if (isRoot && children >= 2) isCut[u] = 1;
        rec.vm[u] = isCut[u] ? Mark::Selected : Mark::Visited;
        List<std::string> st;
        std::string t = "disc/low:";
        for (int v = 0; v < g.vertexCount(); ++v)
            if (res.disc[v]) t += " " + g.label(v) + "=" + std::to_string(res.disc[v]) + "/" + std::to_string(res.low[v]);
        st.push_back(t);
        rec.push("Finish " + g.label(u) + ": disc " + std::to_string(res.disc[u]) + ", low " + std::to_string(res.low[u]) +
                 (isCut[u] ? " - articulation point." : "."), st);
    }
};
}  // namespace

BridgeResult GraphAlgorithms::bridges(const Graph& g, StepList* steps) {
    int n = g.vertexCount();
    BridgeResult r;
    r.disc.assign(n, 0);
    r.low.assign(n, 0);
    Rec rec(g, steps);
    BridgeDfs dfs(g, rec, r);
    dfs.isCut.assign(n, 0);
    for (int s = 0; s < n; ++s) if (r.disc[s] == 0) dfs.visit(s, -1, true);
    for (int v = 0; v < n; ++v) if (dfs.isCut[v]) r.articulation.push_back(v);
    return r;
}

// ---------------------------------------------------------------------------------------------------------------- maximum flow
FlowNetwork::FlowNetwork(const Graph& g) : g_(&g) {
    arcs_.resize(g.vertexCount());
    flow.assign(g.edgeCount(), 0);
    for (int e = 0; e < g.edgeCount(); ++e) {                  // every edge is treated as directed from -> to
        ResArc f;
        f.to = g.edge(e).to;
        f.edge = e;
        f.forward = true;
        arcs_[g.edge(e).from].push_back(f);
        ResArc b;
        b.to = g.edge(e).from;
        b.edge = e;
        b.forward = false;                                      // the reverse residual edge
        arcs_[g.edge(e).to].push_back(b);
    }
}

int FlowNetwork::residual(const ResArc& a) const {
    return a.forward ? g_->edge(a.edge).capacity - flow[a.edge] : flow[a.edge];
}

bool FlowNetwork::shortestAugmentingPath(int s, int t, List<int>& verts, List<ResArc>& arcs) const {
    int n = g_->vertexCount();
    List<int> prevV;
    prevV.assign(n, -1);
    List<ResArc> prevArc;
    prevArc.resize(n);
    List<char> seen;
    seen.assign(n, 0);
    Queue<int> q;
    seen[s] = 1;
    q.push(s);
    while (!q.empty() && !seen[t]) {
        int u = q.pop();
        for (const ResArc& a : arcs_[u]) {
            if (seen[a.to] || residual(a) <= 0) continue;
            seen[a.to] = 1;
            prevV[a.to] = u;
            prevArc[a.to] = a;
            q.push(a.to);
        }
    }
    verts.clear();
    arcs.clear();
    if (!seen[t]) return false;
    for (int x = t; x != -1; x = prevV[x]) {
        verts.push_back(x);
        if (x != s) arcs.push_back(prevArc[x]);
    }
    reverseList(verts);
    reverseList(arcs);
    return true;
}

int FlowNetwork::shortestLength(int s, int t) const {
    List<int> verts;
    List<ResArc> arcs;
    if (!shortestAugmentingPath(s, t, verts, arcs)) return -1;
    return (int)arcs.size();
}

int FlowNetwork::bottleneck(const List<ResArc>& arcs) const {
    int b = Graph::kInf;
    for (size_t i = 0; i < arcs.size(); ++i) b = minOf(b, residual(arcs[i]));
    return b;
}

void FlowNetwork::augment(const List<ResArc>& arcs, int amount) {
    for (size_t i = 0; i < arcs.size(); ++i) flow[arcs[i].edge] += arcs[i].forward ? amount : -amount;
}

int FlowNetwork::arcResidual(int u, int v) const {
    int best = 0;
    for (const ResArc& a : arcs_[u]) if (a.to == v) best = maxOf(best, residual(a));
    return best;
}

bool FlowNetwork::arcsForPath(const List<int>& verts, List<ResArc>& arcs) const {
    arcs.clear();
    for (size_t i = 0; i + 1 < verts.size(); ++i) {
        bool found = false;
        ResArc best;
        for (const ResArc& a : arcs_[verts[i]])
            if (a.to == verts[i + 1] && residual(a) > 0 && (!found || residual(a) > residual(best))) { best = a; found = true; }
        if (!found) return false;
        arcs.push_back(best);
    }
    return true;
}

int FlowNetwork::valueOut(int s) const {
    int v = 0;
    for (int e = 0; e < g_->edgeCount(); ++e) {
        if (g_->edge(e).from == s) v += flow[e];
        if (g_->edge(e).to == s) v -= flow[e];
    }
    return v;
}

List<char> FlowNetwork::reachable(int s) const {
    int n = g_->vertexCount();
    List<char> seen;
    seen.assign(n, 0);
    Queue<int> q;
    seen[s] = 1;
    q.push(s);
    while (!q.empty()) {
        int u = q.pop();
        for (const ResArc& a : arcs_[u])
            if (!seen[a.to] && residual(a) > 0) { seen[a.to] = 1; q.push(a.to); }
    }
    return seen;
}

FlowResult GraphAlgorithms::edmondsKarp(const Graph& g, int s, int t, StepList* steps) {
    FlowResult r;
    FlowNetwork net(g);
    Rec rec(g, steps);
    auto flowLines = [&]() {
        List<std::string> st;
        std::string t1 = "Flow:";
        for (int e = 0; e < g.edgeCount(); ++e) t1 += " " + edgeLabel(g, e) + " " + std::to_string(net.flow[e]) + "/" + std::to_string(g.edge(e).capacity);
        st.push_back(t1);
        st.push_back("Total flow: " + std::to_string(net.valueOut(s)));
        return st;
    };
    rec.push("All flows start at 0.", flowLines());
    List<int> verts;
    List<ResArc> arcs;
    while (net.shortestAugmentingPath(s, t, verts, arcs)) {
        int b = net.bottleneck(arcs);
        net.augment(arcs, b);
        r.paths.push_back(verts);
        r.bottlenecks.push_back(b);
        for (int e = 0; e < g.edgeCount(); ++e) rec.em[e] = Mark::None;
        for (int v = 0; v < g.vertexCount(); ++v) rec.vm[v] = Mark::None;
        for (size_t i = 0; i < arcs.size(); ++i) rec.em[arcs[i].edge] = Mark::Current;
        for (size_t i = 0; i < verts.size(); ++i) rec.vm[verts[i]] = Mark::Frontier;
        rec.push("Augmenting path " + vertexListText(g, verts) + ", bottleneck " + std::to_string(b) + ".", flowLines());
    }
    r.flow = net.flow;
    r.maxFlow = net.valueOut(s);
    r.sourceSide = net.reachable(s);
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge& d = g.edge(e);
        if (r.sourceSide[d.from] && !r.sourceSide[d.to]) { r.cutEdges.push_back(e); r.cutCapacity += d.capacity; }
    }
    for (int e = 0; e < g.edgeCount(); ++e) rec.em[e] = Mark::None;
    for (size_t i = 0; i < r.cutEdges.size(); ++i) rec.em[r.cutEdges[i]] = Mark::Rejected;
    for (int v = 0; v < g.vertexCount(); ++v) rec.vm[v] = r.sourceSide[v] ? Mark::Visited : Mark::None;
    rec.push("No augmenting path is left. Max flow " + std::to_string(r.maxFlow) + " = min cut capacity " + std::to_string(r.cutCapacity) + ".", flowLines());
    return r;
}
