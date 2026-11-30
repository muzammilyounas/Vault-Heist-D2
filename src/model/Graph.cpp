#include "Graph.h"

int Graph::addVertex(const std::string& label, float x, float y) {
    Vertex v;
    v.id = (int)verts_.size();
    v.label = label;
    v.x = x;
    v.y = y;
    verts_.push_back(v);
    adj_.push_back(List<Arc>());
    return v.id;
}

// keep each adjacency list sorted by (to, edge): insertion into a sorted array
void Graph::insertArc(int v, int to, int edge) {
    List<Arc>& a = adj_[v];
    Arc arc;
    arc.to = to;
    arc.edge = edge;
    size_t i = a.size();
    a.push_back(arc);
    while (i > 0 && (a[i - 1].to > to || (a[i - 1].to == to && a[i - 1].edge > edge))) {
        a[i] = a[i - 1];
        --i;
    }
    a[i] = arc;
}

int Graph::addEdge(int from, int to, int weight, int capacity, bool directed) {
    Edge e;
    e.id = (int)edges_.size();
    e.from = from;
    e.to = to;
    e.weight = weight;
    e.capacity = capacity;
    e.directed = directed;
    edges_.push_back(e);
    insertArc(from, to, e.id);
    if (!directed && from != to) insertArc(to, from, e.id);   // an undirected edge is visible from both ends
    return e.id;
}

int Graph::inDegree(int v) const {
    int d = 0;
    for (const Edge& e : edges_) {
        if (e.directed) { if (e.to == v) ++d; }
        else if (e.to == v || e.from == v) ++d;
    }
    return d;
}

List<int> Graph::neighbours(int v) const {
    List<int> out;
    for (const Arc& a : adj_[v])
        if (out.empty() || out.back() != a.to) out.push_back(a.to);    // arcs are sorted, so duplicates are adjacent
    return out;
}

bool Graph::hasArc(int u, int v) const { return findEdge(u, v) >= 0; }

int Graph::findEdge(int u, int v) const {
    int best = -1;
    for (const Arc& a : adj_[u])
        if (a.to == v && (best < 0 || edges_[a.edge].weight < edges_[best].weight)) best = a.edge;
    return best;
}

List<List<int>> Graph::adjacencyMatrix() const {
    int n = vertexCount();
    List<List<int>> m;
    for (int i = 0; i < n; ++i) {
        List<int> row;
        row.assign(n, 0);
        m.push_back(row);
    }
    for (int u = 0; u < n; ++u)
        for (const Arc& a : adj_[u]) m[u][a.to] = 1;
    return m;
}

int Graph::other(int edgeId, int v) const {
    const Edge& e = edges_[edgeId];
    return e.from == v ? e.to : e.from;
}

bool Graph::isDirected() const {
    for (const Edge& e : edges_) if (e.directed) return true;
    return false;
}

bool Graph::hasNegativeWeight() const {
    for (const Edge& e : edges_) if (e.weight < 0) return true;
    return false;
}

Graph Graph::reversed() const {
    Graph r;
    for (const Vertex& v : verts_) r.addVertex(v.label, v.x, v.y);
    for (const Edge& e : edges_) {
        if (e.directed) r.addEdge(e.to, e.from, e.weight, e.capacity, true);
        else r.addEdge(e.from, e.to, e.weight, e.capacity, false);
    }
    return r;
}

int Graph::indexOfLabel(const std::string& s) const {
    for (const Vertex& v : verts_) if (v.label == s) return v.id;
    return -1;
}

std::string Graph::adjacencyListText(int v) const {
    std::string s = verts_[v].label + ":";
    bool first = true;
    for (const Arc& a : adj_[v]) {
        s += first ? " " : ", ";
        s += verts_[a.to].label;
        first = false;
    }
    if (first) s += " -";
    return s;
}

std::string Graph::edgeText(int e) const {
    const Edge& d = edges_[e];
    return verts_[d.from].label + (d.directed ? "->" : "-") + verts_[d.to].label + " (" + std::to_string(d.weight) + ")";
}
