#include "Validator.h"
#include "../core/Containers.h"

namespace {
bool fail(std::string& why, const std::string& m) { why = m; return false; }

// vertices reachable from src with plain repeated relaxation (no queue / stack: independent of the traversal code)
List<char> reachableBrute(const Graph& g, int src) {
    List<char> seen;
    seen.assign(g.vertexCount(), 0);
    seen[src] = 1;
    bool changed = true;
    while (changed) {
        changed = false;
        for (int e = 0; e < g.edgeCount(); ++e) {
            const Edge& d = g.edge(e);
            if (seen[d.from] && !seen[d.to]) { seen[d.to] = 1; changed = true; }
            if (!d.directed && seen[d.to] && !seen[d.from]) { seen[d.from] = 1; changed = true; }
        }
    }
    return seen;
}
}  // namespace

bool Validator::traversal(const Graph& g, int src, const TraversalResult& r, std::string& why) {
    int n = g.vertexCount();
    List<char> reach = reachableBrute(g, src);
    List<int> times;
    times.assign(n, 0);
    for (size_t i = 0; i < r.order.size(); ++i) {
        int v = r.order[i];
        if (v < 0 || v >= n) return fail(why, "order contains an unknown vertex");
        if (++times[v] > 1) return fail(why, "vertex " + g.label(v) + " is visited twice");
    }
    for (int v = 0; v < n; ++v) {
        if (reach[v] && times[v] != 1) return fail(why, "reachable vertex " + g.label(v) + " was not visited");
        if (!reach[v] && times[v] != 0) return fail(why, "unreachable vertex " + g.label(v) + " was visited");
    }
    for (int v = 0; v < n; ++v) {
        if (v == src || !reach[v]) continue;
        int e = r.parentEdge[v], p = r.parent[v];
        if (e < 0 || p < 0) return fail(why, "vertex " + g.label(v) + " has no parent link");
        const Edge& d = g.edge(e);
        bool ok = (d.from == p && d.to == v) || (!d.directed && d.from == v && d.to == p);
        if (!ok) return fail(why, "parent link of " + g.label(v) + " is not a real edge");
    }
    return true;
}

bool Validator::shortestPath(const Graph& g, const List<int>& path, int reportedDist, std::string& why) {
    if (path.empty()) return fail(why, "empty path");
    long long total = 0;
    for (size_t i = 0; i + 1 < path.size(); ++i) {
        int e = g.findEdge(path[i], path[i + 1]);
        if (e < 0) return fail(why, "no edge from " + g.label(path[i]) + " to " + g.label(path[i + 1]));
        total += g.edge(e).weight;
    }
    if (total != reportedDist) return fail(why, "path weight " + std::to_string(total) + " differs from reported distance " + std::to_string(reportedDist));
    return true;
}

List<int> Validator::bruteForceDistances(const Graph& g, int src) {
    int n = g.vertexCount();
    List<List<int>> d;
    for (int i = 0; i < n; ++i) {
        List<int> row;
        row.assign(n, Graph::kInf);
        row[i] = 0;
        d.push_back(row);
    }
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge& x = g.edge(e);
        if (x.weight < d[x.from][x.to]) d[x.from][x.to] = x.weight;
        if (!x.directed && x.weight < d[x.to][x.from]) d[x.to][x.from] = x.weight;
    }
    for (int k = 0; k < n; ++k)
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j)
                if (d[i][k] < Graph::kInf && d[k][j] < Graph::kInf && d[i][k] + d[k][j] < d[i][j]) d[i][j] = d[i][k] + d[k][j];
    return d[src];
}

bool Validator::distancesMatchBruteForce(const Graph& g, int src, const List<int>& dist, std::string& why) {
    List<int> ref = bruteForceDistances(g, src);
    for (int v = 0; v < g.vertexCount(); ++v)
        if (ref[v] != dist[v]) return fail(why, "distance of " + g.label(v) + " is " + distText(dist[v]) + " but should be " + distText(ref[v]));
    return true;
}

int Validator::componentCount(const Graph& g, int skipVertex, int skipEdge) {
    int n = g.vertexCount();
    List<int> label;
    label.assign(n, -1);
    for (int v = 0; v < n; ++v) label[v] = v;
    bool changed = true;
    while (changed) {                                           // label propagation: repeat until no label changes
        changed = false;
        for (int e = 0; e < g.edgeCount(); ++e) {
            if (e == skipEdge) continue;
            const Edge& d = g.edge(e);
            if (d.from == skipVertex || d.to == skipVertex) continue;
            int m = minOf(label[d.from], label[d.to]);
            if (label[d.from] != m) { label[d.from] = m; changed = true; }
            if (label[d.to] != m) { label[d.to] = m; changed = true; }
        }
    }
    int count = 0;
    for (int v = 0; v < n; ++v) if (v != skipVertex && label[v] == v) ++count;
    return count;
}

bool Validator::spanningTree(const Graph& g, const List<int>& edges, std::string& why) {
    int n = g.vertexCount();
    Graph sub;
    for (int v = 0; v < n; ++v) sub.addVertex(g.label(v), 0, 0);
    for (size_t i = 0; i < edges.size(); ++i) {
        if (edges[i] < 0 || edges[i] >= g.edgeCount()) return fail(why, "unknown edge in the result");
        for (size_t j = 0; j < i; ++j) if (edges[j] == edges[i]) return fail(why, "an edge is used twice");
        const Edge& d = g.edge(edges[i]);
        sub.addEdge(d.from, d.to, d.weight);
    }
    int compsG = componentCount(g), compsT = componentCount(sub);
    if (compsT != compsG) return fail(why, "the chosen edges do not connect everything the graph connects");
    if ((int)edges.size() != n - compsG) return fail(why, "expected " + std::to_string(n - compsG) + " edges (V - components) but got " + std::to_string(edges.size()));
    // V - components edges AND the same connectivity  =>  no cycle
    return true;
}

bool Validator::sameMstWeight(const MstResult& a, const MstResult& b, std::string& why) {
    if (a.total != b.total) return fail(why, "total weights differ: " + std::to_string(a.total) + " vs " + std::to_string(b.total));
    return true;
}

long long Validator::bruteForceMstWeight(const Graph& g) {
    int m = g.edgeCount(), n = g.vertexCount();
    long long best = -1;
    int comps = componentCount(g);
    for (long mask = 0; mask < (1L << m); ++mask) {
        int cnt = 0;
        long long w = 0;
        List<int> chosen;
        for (int e = 0; e < m; ++e) if (mask & (1L << e)) { ++cnt; w += g.edge(e).weight; chosen.push_back(e); }
        if (cnt != n - comps) continue;
        std::string why;
        if (!spanningTree(g, chosen, why)) continue;
        if (best < 0 || w < best) best = w;
    }
    return best;
}

bool Validator::topologicalOrder(const Graph& g, const List<int>& order, std::string& why) {
    int n = g.vertexCount();
    if ((int)order.size() != n) return fail(why, "the order has " + std::to_string(order.size()) + " vertices, expected " + std::to_string(n));
    List<int> pos;
    pos.assign(n, -1);
    for (size_t i = 0; i < order.size(); ++i) {
        if (order[i] < 0 || order[i] >= n || pos[order[i]] >= 0) return fail(why, "the order is not a permutation");
        pos[order[i]] = (int)i;
    }
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge& d = g.edge(e);
        if (pos[d.from] >= pos[d.to]) return fail(why, "edge " + g.edgeText(e) + ": " + g.label(d.from) + " must come before " + g.label(d.to));
    }
    return true;
}

bool Validator::hasDirectedCycleBrute(const Graph& g) {
    // a directed cycle exists iff some vertex can reach itself through at least one edge
    int n = g.vertexCount();
    for (int s = 0; s < n; ++s) {
        List<char> seen;
        seen.assign(n, 0);
        bool changed = true;
        for (int e = 0; e < g.edgeCount(); ++e) if (g.edge(e).from == s) { seen[g.edge(e).to] = 1; }
        while (changed) {
            changed = false;
            for (int e = 0; e < g.edgeCount(); ++e)
                if (seen[g.edge(e).from] && !seen[g.edge(e).to]) { seen[g.edge(e).to] = 1; changed = true; }
        }
        if (seen[s]) return true;
    }
    return false;
}

bool Validator::bipartiteColouring(const Graph& g, const List<int>& color, std::string& why) {
    for (int v = 0; v < g.vertexCount(); ++v)
        if (color[v] != 0 && color[v] != 1) return fail(why, "vertex " + g.label(v) + " has no group");
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge& d = g.edge(e);
        if (color[d.from] == color[d.to]) return fail(why, "edge " + g.edgeText(e) + " joins two vertices of the same group");
    }
    return true;
}

List<int> Validator::bruteBridges(const Graph& g) {
    List<int> out;
    int base = componentCount(g);
    for (int e = 0; e < g.edgeCount(); ++e) if (componentCount(g, -1, e) > base) out.push_back(e);
    return out;
}

List<int> Validator::bruteArticulation(const Graph& g) {
    List<int> out;
    int base = componentCount(g);
    for (int v = 0; v < g.vertexCount(); ++v) {
        bool isolated = true;
        for (int e = 0; e < g.edgeCount(); ++e) if (g.edge(e).from == v || g.edge(e).to == v) isolated = false;
        int expected = isolated ? base - 1 : base;             // removing an isolated vertex removes one component by itself
        if (componentCount(g, v) > expected) out.push_back(v);
    }
    return out;
}

bool Validator::sameSet(const List<int>& a, const List<int>& b) {
    if (a.size() != b.size()) return false;
    List<int> x = a, y = b;
    sortAsc(x);
    sortAsc(y);
    return x == y;
}

bool Validator::cutCandidates(const Graph& g, const BridgeResult& r, std::string& why) {
    if (!sameSet(r.bridges, bruteBridges(g))) return fail(why, "bridges differ from the remove-and-recount result");
    if (!sameSet(r.articulation, bruteArticulation(g))) return fail(why, "articulation points differ from the remove-and-recount result");
    return true;
}

bool Validator::flow(const Graph& g, int s, int t, const FlowResult& r, std::string& why) {
    int n = g.vertexCount();
    List<int> net;
    net.assign(n, 0);
    for (int e = 0; e < g.edgeCount(); ++e) {
        const Edge& d = g.edge(e);
        if (r.flow[e] < 0 || r.flow[e] > d.capacity) return fail(why, "flow on " + g.edgeText(e) + " violates its capacity");
        net[d.from] += r.flow[e];
        net[d.to] -= r.flow[e];
    }
    for (int v = 0; v < n; ++v)
        if (v != s && v != t && net[v] != 0) return fail(why, "flow is not conserved at " + g.label(v));
    if (net[s] != r.maxFlow) return fail(why, "flow leaving the source is " + std::to_string(net[s]) + " but the reported value is " + std::to_string(r.maxFlow));
    if (net[t] != -r.maxFlow) return fail(why, "flow entering the sink differs from the flow value");
    // minimum cut: vertices reachable from s through residual capacity (own simple relaxation)
    List<char> side;
    side.assign(n, 0);
    side[s] = 1;
    bool changed = true;
    while (changed) {
        changed = false;
        for (int e = 0; e < g.edgeCount(); ++e) {
            const Edge& d = g.edge(e);
            if (side[d.from] && !side[d.to] && r.flow[e] < d.capacity) { side[d.to] = 1; changed = true; }
            if (side[d.to] && !side[d.from] && r.flow[e] > 0) { side[d.from] = 1; changed = true; }
        }
    }
    if (side[t]) return fail(why, "an augmenting path still exists");
    int cut = 0;
    for (int e = 0; e < g.edgeCount(); ++e) if (side[g.edge(e).from] && !side[g.edge(e).to]) cut += g.edge(e).capacity;
    if (cut != r.maxFlow) return fail(why, "flow value " + std::to_string(r.maxFlow) + " differs from min-cut capacity " + std::to_string(cut));
    return true;
}
