#pragma once
#include <string>
#include "../core/Algo.h"
#include "../core/Box.h"

// ---------------------------------------------------------------------------
// Graph model (Section 4.3).  Districts are vertices, streets are edges.
//   Vertex = { id, label, x, y }                       (x, y are FIXED layout coordinates, 0..1000 by 0..600)
//   Edge   = { id, from, to, weight, capacity, directed }
//   Graph  = { vertices[], edges[], adjacencyList[] }
// IDs are stable integers (the index in the list).  An undirected edge appears in the adjacency
// list of BOTH ends; a directed edge only at its tail, so traversals see exactly what they should.
// Arcs of one vertex are kept sorted by (neighbour id, edge id): every traversal is deterministic.
// weight is used by the path / spanning-tree missions, capacity only by the maximum-flow mission.
// ---------------------------------------------------------------------------
struct Vertex {
    int id = 0;
    std::string label;
    float x = 0.f, y = 0.f;
};

struct Edge {
    int id = 0;
    int from = 0, to = 0;
    int weight = 1;
    int capacity = 0;
    bool directed = false;
};

struct Arc {                  // one entry of an adjacency list
    int to = 0;
    int edge = 0;
};

class Graph {
public:
    static constexpr int kInf = 1000000000;     // "no path yet" distance

    int addVertex(const std::string& label, float x, float y);
    int addEdge(int from, int to, int weight = 1, int capacity = 0, bool directed = false);

    int vertexCount() const { return (int)verts_.size(); }
    int edgeCount() const { return (int)edges_.size(); }
    const Vertex& vertex(int v) const { return verts_[v]; }
    const Edge& edge(int e) const { return edges_[e]; }
    const std::string& label(int v) const { return verts_[v].label; }
    const List<Arc>& adj(int v) const { return adj_[v]; }

    // ---- representation questions (level 1.1) -----------------------------------------------------------------------
    int degree(int v) const { return (int)adj_[v].size(); }          // out-degree for directed graphs
    int inDegree(int v) const;                                       // number of directed arcs ending at v
    List<int> neighbours(int v) const;                               // sorted, without duplicates
    bool hasArc(int u, int v) const;                                 // an edge usable from u to v
    int findEdge(int u, int v) const;                                // lightest edge usable from u to v, or -1
    List<List<int>> adjacencyMatrix() const;                         // m[u][v] = 1 when hasArc(u, v)
    int other(int edgeId, int v) const;                              // the end of the edge that is not v

    bool isDirected() const;                                         // true if any edge is directed
    bool hasNegativeWeight() const;
    Graph reversed() const;                                          // every directed edge flipped (undirected stay)
    int indexOfLabel(const std::string& s) const;                    // -1 if missing

    // text helpers for the state panel
    std::string adjacencyListText(int v) const;                      // "A: B, C, D"
    std::string edgeText(int e) const;                               // "A-B (4)" or "A->B (4)"

private:
    List<Vertex> verts_;
    List<Edge> edges_;
    List<List<Arc>> adj_;
    void insertArc(int v, int to, int edge);
};
