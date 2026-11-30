#pragma once
#include <string>
#include "../core/Algo.h"
#include "../core/Box.h"
#include "Graph.h"
#include "Marks.h"

// ---------------------------------------------------------------------------
// GraphAlgorithms (Section 5).  Pure logic: no SFML, no game state.  Every algorithm takes a Graph and parameters and returns
// its RESULT plus a list of AlgoStep snapshots (one per meaningful state) that the interface can display.  Passing
// `steps == nullptr` skips the recording (used by the benchmarks and by the validator tests).
//
//   Algorithm          time                      notes
//   bfs / dfs          O(V + E)                  adjacency lists
//   dijkstra           O((V + E) log V)          binary heap with lazy deletion, rejects negative weights
//   bellmanFord        O(V E)                    detects a negative cycle reachable from the source
//   kruskal            O(E log E)                sort + Union-Find
//   prim               O(E log V)                binary heap, minimum spanning FOREST when disconnected
//   kahn               O(V + E)                  topological order, reports a directed cycle
//   bipartite          O(V + E)                  BFS two-colouring, reports a conflict edge
//   bridges            O(V + E)                  DFS discovery / low-link values (undirected graphs)
//   edmondsKarp        O(V E^2)                  BFS augmenting paths on residual capacities
// ---------------------------------------------------------------------------

// One snapshot: a sentence, a mark for every vertex and every edge, and lines for the state panel (queue, stack, table ...).
struct AlgoStep {
    std::string text;
    List<int> vmark;
    List<int> emark;
    List<std::string> state;
};
typedef List<AlgoStep> StepList;

struct TraversalResult {
    List<int> order;            // vertices in visiting order
    List<int> parent;           // parent vertex in the traversal tree (-1 for roots / unreached)
    List<int> parentEdge;       // the edge used to reach the vertex (-1 for roots / unreached)
    List<int> depth;            // BFS layer / DFS depth (-1 when unreached)
};

struct ComponentResult {
    List<int> comp;             // component number of every vertex (0 ...)
    int count = 0;
};

struct CycleResult {
    bool hasCycle = false;
    int edge = -1;              // an edge that closes a cycle
    List<int> vertices;         // the vertices of that cycle
};

struct PathResult {
    List<int> dist;             // Graph::kInf when unreachable
    List<int> parent;
    List<int> parentEdge;
    bool rejected = false;      // Dijkstra refuses graphs with a negative weight
    bool negativeCycle = false; // Bellman-Ford: a negative cycle is reachable from the source
    List<int> cycle;            // vertices of such a cycle
    int passes = 0;             // Bellman-Ford: relaxation passes that were needed
};

struct MstResult {
    List<int> edges;            // chosen edge ids
    long long total = 0;
    bool spanning = false;      // true: one tree spans the graph.  false: the result is a minimum spanning FOREST
    int components = 0;
};

struct TopoResult {
    List<int> order;
    bool hasCycle = false;      // fewer than V vertices were output
};

struct BipartiteResult {
    bool bipartite = true;
    List<int> color;            // 0 / 1, or -1 for an uncoloured vertex
    int conflictEdge = -1;      // an edge whose ends got the same colour
};

struct BridgeResult {
    List<int> disc, low;
    List<int> bridges;          // edge ids
    List<int> articulation;     // vertex ids
};

struct FlowResult {
    int maxFlow = 0;
    List<int> flow;                         // flow on every edge
    List<List<int>> paths;                  // the augmenting paths (vertex lists), in the order they were found
    List<int> bottlenecks;
    List<char> sourceSide;                  // 1 = vertex is on the source side of the minimum cut
    List<int> cutEdges;                     // edges from the source side to the sink side
    int cutCapacity = 0;
};

// Residual capacities of a directed capacity network (reverse residual edges are essential for Edmonds-Karp).
struct ResArc {
    int to = 0;
    int edge = 0;
    bool forward = true;        // forward: residual = capacity - flow;  backward: residual = flow
};

class FlowNetwork {
public:
    explicit FlowNetwork(const Graph& g);
    const Graph& graph() const { return *g_; }
    int residual(const ResArc& a) const;
    // BFS for a shortest augmenting path.  Fills `arcs` (vertex path in `verts`); false when t is unreachable.
    bool shortestAugmentingPath(int s, int t, List<int>& verts, List<ResArc>& arcs) const;
    int bottleneck(const List<ResArc>& arcs) const;
    void augment(const List<ResArc>& arcs, int amount);
    // Turns a vertex path into residual arcs (the arc with the most residual capacity for every hop).  False if some hop has none.
    bool arcsForPath(const List<int>& verts, List<ResArc>& arcs) const;
    int shortestLength(int s, int t) const;       // number of arcs of a shortest augmenting path, or -1
    int arcResidual(int u, int v) const;          // best residual capacity from u to v (0 if none)
    int valueOut(int s) const;                    // net flow leaving s
    List<char> reachable(int s) const;            // vertices reachable through residual arcs
    List<int> flow;
    const List<List<ResArc>>& arcs() const { return arcs_; }

private:
    const Graph* g_;
    List<List<ResArc>> arcs_;
};

struct GraphAlgorithms {
    static TraversalResult bfs(const Graph& g, int src, StepList* steps = nullptr);
    static TraversalResult dfs(const Graph& g, int src, StepList* steps = nullptr);
    static ComponentResult components(const Graph& g);
    static CycleResult findCycleUndirected(const Graph& g);

    static PathResult dijkstra(const Graph& g, int src, StepList* steps = nullptr);
    static PathResult bellmanFord(const Graph& g, int src, StepList* steps = nullptr);
    // one pass over all edges in id order; returns true if some distance improved.  `relaxed` lists the edges that improved.
    static bool relaxPass(const Graph& g, List<int>& dist, List<int>& parent, List<int>& parentEdge, List<int>* relaxed = nullptr);
    static List<int> pathTo(const List<int>& parent, int src, int dst);          // vertex path or empty list

    static MstResult kruskal(const Graph& g, StepList* steps = nullptr);
    static MstResult prim(const Graph& g, int start, StepList* steps = nullptr);
    static List<int> edgesByWeight(const Graph& g);                               // edge ids, nondecreasing weight, ties by id

    static TopoResult kahn(const Graph& g, StepList* steps = nullptr);
    static BipartiteResult bipartite(const Graph& g, StepList* steps = nullptr);
    static BridgeResult bridges(const Graph& g, StepList* steps = nullptr);
    static FlowResult edmondsKarp(const Graph& g, int s, int t, StepList* steps = nullptr);
};

// small text helpers shared by the algorithms, the levels and the tests
std::string distText(int d);                                  // "inf" or the number
std::string vertexListText(const Graph& g, const List<int>& v);   // "A, B, C"
