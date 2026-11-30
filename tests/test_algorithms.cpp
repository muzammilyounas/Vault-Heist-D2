// Unit tests for every graph algorithm (Section 7): hand-worked graphs with known answers, edge cases, and a small randomized set.
#include "TestFramework.h"
#include "../src/core/Containers.h"
#include "../src/model/GraphAlgorithms.h"
#include "../src/model/Validator.h"

namespace {

Graph mk(int n) {
    Graph g;
    for (int i = 0; i < n; ++i) g.addVertex(std::string(1, (char)('A' + i)), 0, 0);
    return g;
}
int U(Graph& g, int a, int b, int w = 1) { return g.addEdge(a, b, w); }                 // undirected edge
int D(Graph& g, int a, int b, int w = 1) { return g.addEdge(a, b, w, 0, true); }        // directed edge
int C(Graph& g, int a, int b, int cap) { return g.addEdge(a, b, 1, cap, true); }        // capacity edge

Graph randomGraph(Rng& rng, int n, int m, bool directed, int lo, int hi) {
    Graph g = mk(n);
    for (int i = 0; i < m; ++i) {
        int a = rng.range(0, n - 1), b = rng.range(0, n - 1);
        if (a == b) continue;
        g.addEdge(a, b, rng.range(lo, hi), 0, directed);
    }
    return g;
}

// ------------------------------------------------------------------------------------------------------------- containers
TEST(testQueueFifo) {
    Queue<int> q;
    for (int i = 0; i < 20; ++i) q.push(i);                  // forces the ring buffer to grow
    for (int i = 0; i < 10; ++i) CHECK_EQ(q.pop(), i);
    for (int i = 20; i < 30; ++i) q.push(i);                 // wraps around
    CHECK_EQ(q.size(), (size_t)20);
    for (int i = 10; i < 30; ++i) CHECK_EQ(q.pop(), i);
    CHECK(q.empty());
}
TEST(testStackLifo) {
    Stack<int> s;
    for (int i = 0; i < 5; ++i) s.push(i);
    CHECK_EQ(s.top(), 4);
    CHECK_EQ(s.pop(), 4);
    CHECK_EQ(s.pop(), 3);
    CHECK_EQ(s.size(), (size_t)3);
}
TEST(testMinHeapOrder) {
    MinHeap<int> h;
    int vals[9] = {5, 3, 8, 1, 9, 2, 7, 3, 0};
    for (int i = 0; i < 9; ++i) h.push(vals[i]);
    int prev = -1;
    for (int i = 0; i < 9; ++i) { int x = h.pop(); CHECK(x >= prev); prev = x; }
    CHECK(h.empty());
}
TEST(testUnionFind) {
    UnionFind uf(6);
    CHECK(uf.unite(0, 1));
    CHECK(uf.unite(2, 3));
    CHECK(!uf.unite(1, 0));
    CHECK(uf.unite(1, 3));
    CHECK(uf.same(0, 2));
    CHECK(!uf.same(0, 4));
    CHECK_EQ(uf.sets(), 3);
}

// ------------------------------------------------------------------------------------------------------------- BFS / DFS
TEST(testBfsConnected) {
    Graph g = mk(6);   // A-B, A-C, B-D, C-D, D-E, E-F
    U(g, 0, 1); U(g, 0, 2); U(g, 1, 3); U(g, 2, 3); U(g, 3, 4); U(g, 4, 5);
    TraversalResult r = GraphAlgorithms::bfs(g, 0);
    CHECK_EQ(r.order, List<int>(0, 1, 2, 3, 4, 5));
    CHECK_EQ(r.depth[5], 4);
    CHECK_EQ(r.depth[3], 2);                                    // shortest edge-count path A..D
    CHECK_OK(Validator::traversal(g, 0, r, why));
}
TEST(testBfsDisconnectedAndSingle) {
    Graph g = mk(5);
    U(g, 0, 1); U(g, 2, 3);                                     // E isolated
    TraversalResult r = GraphAlgorithms::bfs(g, 0);
    CHECK_EQ(r.order, List<int>(0, 1));
    CHECK_EQ(r.depth[2], -1);
    CHECK_OK(Validator::traversal(g, 0, r, why));
    Graph one = mk(1);
    TraversalResult s = GraphAlgorithms::bfs(one, 0);
    CHECK_EQ(s.order, List<int>(0));
    CHECK_OK(Validator::traversal(one, 0, s, why));
}
TEST(testDfsOrderAndValidity) {
    Graph g = mk(6);
    U(g, 0, 1); U(g, 0, 2); U(g, 1, 3); U(g, 2, 3); U(g, 3, 4); U(g, 4, 5);
    TraversalResult r = GraphAlgorithms::dfs(g, 0);
    CHECK_EQ(r.order, List<int>(0, 1, 3, 2, 4, 5));            // A, B, D, C (from D), E, F
    CHECK_OK(Validator::traversal(g, 0, r, why));
    Graph d = mk(4);
    U(d, 0, 1); U(d, 2, 3);
    TraversalResult s = GraphAlgorithms::dfs(d, 2);
    CHECK_EQ(s.order, List<int>(2, 3));
    CHECK_OK(Validator::traversal(d, 2, s, why));
}
TEST(testDirectedTraversalRespectsDirection) {
    Graph g = mk(3);
    D(g, 0, 1); D(g, 2, 1);                                     // C can reach B, but A cannot reach C
    TraversalResult r = GraphAlgorithms::bfs(g, 0);
    CHECK_EQ(r.order, List<int>(0, 1));
    CHECK_OK(Validator::traversal(g, 0, r, why));
}

// ------------------------------------------------------------------------------------------------------------- components / cycle
TEST(testComponents) {
    Graph g = mk(7);
    U(g, 0, 1); U(g, 1, 2); U(g, 3, 4);                         // {A,B,C} {D,E} {F} {G}
    ComponentResult c = GraphAlgorithms::components(g);
    CHECK_EQ(c.count, 4);
    CHECK_EQ(c.comp[0] == c.comp[2], true);
    CHECK_EQ(c.comp[0] == c.comp[3], false);
    CHECK_EQ(Validator::componentCount(g), 4);
}
TEST(testCycleDetection) {
    Graph tree = mk(5);
    U(tree, 0, 1); U(tree, 0, 2); U(tree, 2, 3); U(tree, 2, 4);
    CHECK_EQ(GraphAlgorithms::findCycleUndirected(tree).hasCycle, false);
    Graph cyc = mk(5);
    U(cyc, 0, 1); U(cyc, 1, 2); U(cyc, 2, 0); U(cyc, 3, 4);     // triangle + separate edge
    CycleResult r = GraphAlgorithms::findCycleUndirected(cyc);
    CHECK_EQ(r.hasCycle, true);
    CHECK_EQ(r.vertices.size(), (size_t)3);
    List<int> bridges = Validator::bruteBridges(cyc);           // the cycle edge is not a bridge
    bool onCycle = true;
    for (size_t i = 0; i < bridges.size(); ++i) if (bridges[i] == r.edge) onCycle = false;
    CHECK(onCycle);
    Graph par = mk(2);                                          // two parallel edges form a cycle
    U(par, 0, 1); U(par, 0, 1);
    CHECK_EQ(GraphAlgorithms::findCycleUndirected(par).hasCycle, true);
}

// ------------------------------------------------------------------------------------------------------------- Dijkstra
TEST(testDijkstraMultiplePaths) {
    Graph g = mk(5);   // A-B 4, A-C 1, C-B 2, B-D 1, C-D 5, D-E 3
    U(g, 0, 1, 4); U(g, 0, 2, 1); U(g, 2, 1, 2); U(g, 1, 3, 1); U(g, 2, 3, 5); U(g, 3, 4, 3);
    PathResult r = GraphAlgorithms::dijkstra(g, 0);
    CHECK_EQ(r.dist[1], 3);
    CHECK_EQ(r.dist[3], 4);
    CHECK_EQ(r.dist[4], 7);
    List<int> path = GraphAlgorithms::pathTo(r.parent, 0, 4);
    CHECK_EQ(path, List<int>(0, 2, 1, 3, 4));
    CHECK_OK(Validator::shortestPath(g, path, r.dist[4], why));
    CHECK_OK(Validator::distancesMatchBruteForce(g, 0, r.dist, why));
}
TEST(testDijkstraUnreachableAndZeroWeight) {
    Graph g = mk(5);
    U(g, 0, 1, 0); U(g, 1, 2, 3); D(g, 3, 2, 1);                 // zero-weight edge; D only points at C; E isolated
    PathResult r = GraphAlgorithms::dijkstra(g, 0);
    CHECK_EQ(r.dist[1], 0);
    CHECK_EQ(r.dist[2], 3);
    CHECK_EQ(r.dist[3], Graph::kInf);
    CHECK_EQ(r.dist[4], Graph::kInf);
    CHECK_EQ(GraphAlgorithms::pathTo(r.parent, 0, 4).size(), (size_t)0);
    CHECK_OK(Validator::distancesMatchBruteForce(g, 0, r.dist, why));
}
TEST(testDijkstraRejectsNegative) {
    Graph g = mk(3);
    D(g, 0, 1, 4); D(g, 1, 2, -2);
    PathResult r = GraphAlgorithms::dijkstra(g, 0);
    CHECK_EQ(r.rejected, true);
}

// ------------------------------------------------------------------------------------------------------------- Bellman-Ford
TEST(testBellmanFordNegativeEdge) {
    Graph g = mk(5);   // A->B 6, A->C 7, B->C 8, B->D 5, B->E -4, C->D -3, C->E 9, D->B -2, E->D 7  (CLRS style, no negative cycle)
    D(g, 0, 1, 6); D(g, 0, 2, 7); D(g, 1, 2, 8); D(g, 1, 3, 5); D(g, 1, 4, -4); D(g, 2, 3, -3); D(g, 2, 4, 9); D(g, 3, 1, -2); D(g, 4, 3, 7);
    PathResult r = GraphAlgorithms::bellmanFord(g, 0);
    CHECK_EQ(r.negativeCycle, false);
    CHECK_EQ(r.dist[1], 2);
    CHECK_EQ(r.dist[2], 7);
    CHECK_EQ(r.dist[3], 4);
    CHECK_EQ(r.dist[4], -2);
    CHECK_OK(Validator::distancesMatchBruteForce(g, 0, r.dist, why));
    CHECK_EQ(g.edge(4).weight, -4);                              // weights are never altered
}
TEST(testBellmanFordReachableNegativeCycle) {
    Graph g = mk(4);
    D(g, 0, 1, 1); D(g, 1, 2, -3); D(g, 2, 1, 1); D(g, 2, 3, 2);   // B -> C -> B costs -2
    PathResult r = GraphAlgorithms::bellmanFord(g, 0);
    CHECK_EQ(r.negativeCycle, true);
    CHECK_EQ(r.cycle.size(), (size_t)2);
    int total = 0;
    for (size_t i = 0; i < r.cycle.size(); ++i) total += g.edge(g.findEdge(r.cycle[i], r.cycle[(i + 1) % r.cycle.size()])).weight;
    CHECK(total < 0);
}
TEST(testBellmanFordUnreachableNegativeCycle) {
    Graph g = mk(5);
    D(g, 0, 1, 2); D(g, 1, 2, 2);
    D(g, 3, 4, -1); D(g, 4, 3, -1);                              // negative cycle, but not reachable from A
    PathResult r = GraphAlgorithms::bellmanFord(g, 0);
    CHECK_EQ(r.negativeCycle, false);
    CHECK_EQ(r.dist[2], 4);
    CHECK_EQ(r.dist[3], Graph::kInf);
}

// ------------------------------------------------------------------------------------------------------------- MST
TEST(testMstKruskalPrimAgree) {
    Graph g = mk(6);
    U(g, 0, 1, 4); U(g, 0, 2, 2); U(g, 1, 2, 1); U(g, 1, 3, 5); U(g, 2, 3, 8); U(g, 2, 4, 10); U(g, 3, 4, 2); U(g, 3, 5, 6); U(g, 4, 5, 3);
    MstResult k = GraphAlgorithms::kruskal(g), p = GraphAlgorithms::prim(g, 0);
    CHECK_EQ(k.total, (long long)13);
    CHECK_EQ(k.edges.size(), (size_t)5);
    CHECK_EQ(k.spanning, true);
    CHECK_OK(Validator::spanningTree(g, k.edges, why));
    CHECK_OK(Validator::spanningTree(g, p.edges, why));
    CHECK_OK(Validator::sameMstWeight(k, p, why));
    CHECK_EQ(Validator::bruteForceMstWeight(g), (long long)13);
}
TEST(testMstEqualWeights) {
    Graph g = mk(5);
    U(g, 0, 1, 3); U(g, 1, 2, 3); U(g, 2, 3, 3); U(g, 3, 4, 3); U(g, 4, 0, 3); U(g, 0, 2, 3);
    MstResult k = GraphAlgorithms::kruskal(g), p = GraphAlgorithms::prim(g, 2);
    CHECK_EQ(k.total, (long long)12);
    CHECK_OK(Validator::spanningTree(g, k.edges, why));
    CHECK_OK(Validator::spanningTree(g, p.edges, why));
    CHECK_EQ(p.total, (long long)12);
}
TEST(testMstDisconnectedForest) {
    Graph g = mk(5);
    U(g, 0, 1, 2); U(g, 1, 2, 3); U(g, 0, 2, 9); U(g, 3, 4, 1);
    MstResult k = GraphAlgorithms::kruskal(g), p = GraphAlgorithms::prim(g, 0);
    CHECK_EQ(k.spanning, false);
    CHECK_EQ(k.components, 2);
    CHECK_EQ(k.total, (long long)6);
    CHECK_EQ(p.total, (long long)6);                             // Prim also returns the forest
    CHECK_OK(Validator::spanningTree(g, k.edges, why));
    CHECK_OK(Validator::spanningTree(g, p.edges, why));
}

// ------------------------------------------------------------------------------------------------------------- topological sort
TEST(testKahnDag) {
    Graph g = mk(6);   // A->C, B->C, B->D, C->E, D->E, E->F  (several valid orders)
    D(g, 0, 2); D(g, 1, 2); D(g, 1, 3); D(g, 2, 4); D(g, 3, 4); D(g, 4, 5);
    TopoResult r = GraphAlgorithms::kahn(g);
    CHECK_EQ(r.hasCycle, false);
    CHECK_OK(Validator::topologicalOrder(g, r.order, why));
    List<int> other;                                             // a different valid order exists too
    other.push_back(1); other.push_back(3); other.push_back(0); other.push_back(2); other.push_back(4); other.push_back(5);
    CHECK_OK(Validator::topologicalOrder(g, other, why));
}
TEST(testKahnCycle) {
    Graph g = mk(5);
    D(g, 0, 1); D(g, 1, 2); D(g, 2, 3); D(g, 3, 1); D(g, 3, 4);  // B -> C -> D -> B
    TopoResult r = GraphAlgorithms::kahn(g);
    CHECK_EQ(r.hasCycle, true);
    CHECK_EQ(r.order.size(), (size_t)1);
    CHECK_EQ(Validator::hasDirectedCycleBrute(g), true);
    List<int> bad = List<int>(0, 1, 2, 3, 4);
    std::string why;
    CHECK(!Validator::topologicalOrder(g, bad, why));            // the validator rejects any order of a cyclic graph
}

// ------------------------------------------------------------------------------------------------------------- bipartite
TEST(testBipartiteTreeAndEvenCycle) {
    Graph t = mk(5);
    U(t, 0, 1); U(t, 0, 2); U(t, 2, 3); U(t, 2, 4);
    BipartiteResult a = GraphAlgorithms::bipartite(t);
    CHECK_EQ(a.bipartite, true);
    CHECK_OK(Validator::bipartiteColouring(t, a.color, why));
    Graph c = mk(6);
    for (int i = 0; i < 6; ++i) U(c, i, (i + 1) % 6);
    BipartiteResult b = GraphAlgorithms::bipartite(c);
    CHECK_EQ(b.bipartite, true);
    CHECK_OK(Validator::bipartiteColouring(c, b.color, why));
}
TEST(testBipartiteOddCycle) {
    Graph c = mk(5);
    for (int i = 0; i < 5; ++i) U(c, i, (i + 1) % 5);
    BipartiteResult r = GraphAlgorithms::bipartite(c);
    CHECK_EQ(r.bipartite, false);
    CHECK(r.conflictEdge >= 0);
    CHECK_EQ(r.color[c.edge(r.conflictEdge).from], r.color[c.edge(r.conflictEdge).to]);
    Graph d = mk(7);                                             // bipartite component + triangle component
    U(d, 0, 1); U(d, 1, 2); U(d, 3, 4); U(d, 4, 5); U(d, 5, 3);
    CHECK_EQ(GraphAlgorithms::bipartite(d).bipartite, false);
}

// ------------------------------------------------------------------------------------------------------------- bridges / articulation points
TEST(testBridgesPathGraph) {
    Graph g = mk(5);
    for (int i = 0; i < 4; ++i) U(g, i, i + 1);
    BridgeResult r = GraphAlgorithms::bridges(g);
    CHECK_EQ(r.bridges.size(), (size_t)4);
    CHECK_EQ(r.articulation, List<int>(1, 2, 3));
    CHECK_OK(Validator::cutCandidates(g, r, why));
}
TEST(testBridgesCycleHasNone) {
    Graph g = mk(5);
    for (int i = 0; i < 5; ++i) U(g, i, (i + 1) % 5);
    BridgeResult r = GraphAlgorithms::bridges(g);
    CHECK_EQ(r.bridges.size(), (size_t)0);
    CHECK_EQ(r.articulation.size(), (size_t)0);
    CHECK_OK(Validator::cutCandidates(g, r, why));
}
TEST(testBridgesBarbell) {
    Graph g = mk(7);   // triangle A-B-C, bridge C-D, triangle D-E-F, pendant G on F
    U(g, 0, 1); U(g, 1, 2); U(g, 2, 0); U(g, 2, 3); U(g, 3, 4); U(g, 4, 5); U(g, 5, 3); U(g, 5, 6);
    BridgeResult r = GraphAlgorithms::bridges(g);
    CHECK_EQ(r.bridges.size(), (size_t)2);
    CHECK_EQ(r.articulation, List<int>(2, 3, 5));
    CHECK_OK(Validator::cutCandidates(g, r, why));
    Graph par = mk(2);                                           // two parallel edges: neither is a bridge
    U(par, 0, 1); U(par, 0, 1);
    CHECK_EQ(GraphAlgorithms::bridges(par).bridges.size(), (size_t)0);
}

// ------------------------------------------------------------------------------------------------------------- maximum flow
TEST(testMaxFlowClassic) {
    Graph g = mk(6);   // s=A, t=F: the classic network with maximum flow 23
    C(g, 0, 1, 16); C(g, 0, 2, 13); C(g, 1, 3, 12); C(g, 2, 1, 4); C(g, 2, 4, 14); C(g, 3, 2, 9); C(g, 3, 5, 20); C(g, 4, 3, 7); C(g, 4, 5, 4);
    FlowResult r = GraphAlgorithms::edmondsKarp(g, 0, 5);
    CHECK_EQ(r.maxFlow, 23);
    CHECK_EQ(r.cutCapacity, 23);
    CHECK(r.paths.size() >= 2);
    CHECK_OK(Validator::flow(g, 0, 5, r, why));
}
TEST(testMaxFlowNeedsReverseResidualEdges) {
    Graph g = mk(4);   // the greedy path A-B-C-D blocks flow; the reverse residual edge B->C is required for 2
    C(g, 0, 1, 1); C(g, 0, 2, 1); C(g, 1, 2, 1); C(g, 1, 3, 1); C(g, 2, 3, 1);
    FlowResult r = GraphAlgorithms::edmondsKarp(g, 0, 3);
    CHECK_EQ(r.maxFlow, 2);
    CHECK_OK(Validator::flow(g, 0, 3, r, why));
}
TEST(testMaxFlowNoPath) {
    Graph g = mk(3);
    C(g, 1, 2, 5);
    FlowResult r = GraphAlgorithms::edmondsKarp(g, 0, 2);
    CHECK_EQ(r.maxFlow, 0);
    CHECK_OK(Validator::flow(g, 0, 2, r, why));
}

// ------------------------------------------------------------------------------------------------------------- randomized (does not replace the cases above)
TEST(testRandomShortestPathsAndMst) {
    Rng rng(2026);
    for (int round = 0; round < 60; ++round) {
        Graph g = randomGraph(rng, rng.range(2, 8), rng.range(1, 14), rng.range(0, 1) == 1, 0, 9);
        PathResult r = GraphAlgorithms::dijkstra(g, 0);
        CHECK_OK(Validator::distancesMatchBruteForce(g, 0, r.dist, why));
        Graph u = randomGraph(rng, rng.range(2, 7), rng.range(1, 11), false, 1, 6);
        MstResult k = GraphAlgorithms::kruskal(u), p = GraphAlgorithms::prim(u, 0);
        CHECK_OK(Validator::spanningTree(u, k.edges, why));
        CHECK_OK(Validator::spanningTree(u, p.edges, why));
        CHECK_OK(Validator::sameMstWeight(k, p, why));
        CHECK_EQ(k.total, Validator::bruteForceMstWeight(u));
    }
}
TEST(testRandomBridgesTopoBipartiteFlow) {
    Rng rng(77);
    for (int round = 0; round < 60; ++round) {
        Graph u = randomGraph(rng, rng.range(2, 8), rng.range(1, 12), false, 1, 1);
        CHECK_OK(Validator::cutCandidates(u, GraphAlgorithms::bridges(u), why));
        BipartiteResult b = GraphAlgorithms::bipartite(u);
        if (b.bipartite) CHECK_OK(Validator::bipartiteColouring(u, b.color, why));
        Graph d = mk(7);                                         // random DAG: edges only from lower to higher id
        for (int i = 0; i < 10; ++i) { int a = rng.range(0, 5), c = rng.range(a + 1, 6); D(d, a, c); }
        TopoResult t = GraphAlgorithms::kahn(d);
        CHECK_EQ(t.hasCycle, false);
        CHECK_OK(Validator::topologicalOrder(d, t.order, why));
        Graph f = mk(6);
        for (int i = 0; i < 12; ++i) { int a = rng.range(0, 5), c = rng.range(0, 5); if (a != c) C(f, a, c, rng.range(1, 9)); }
        FlowResult fr = GraphAlgorithms::edmondsKarp(f, 0, 5);
        CHECK_OK(Validator::flow(f, 0, 5, fr, why));
    }
}

// ------------------------------------------------------------------------------------------------------------- execution evidence: the algorithm really updates its state
TEST(testStepsShowRealExecution) {
    Graph g = mk(5);
    U(g, 0, 1, 4); U(g, 0, 2, 1); U(g, 2, 1, 2); U(g, 1, 3, 1); U(g, 3, 4, 3);
    StepList steps;
    PathResult r = GraphAlgorithms::dijkstra(g, 0, &steps);
    CHECK(steps.size() >= (size_t)5);
    CHECK(steps[0].text != steps[steps.size() - 1].text);
    CHECK(steps[0].state[0] != steps[steps.size() - 1].state[0]);   // the distance table changes between the first and last state
    CHECK_EQ(r.dist[4], 7);
    StepList s2;                                                  // recording does not change the result
    PathResult r2 = GraphAlgorithms::dijkstra(g, 0);
    CHECK_EQ(r.dist, r2.dist);
}

}  // namespace

void registerAlgorithmTests(vt::Runner& r) {
    r.add("Containers", "Queue is FIFO and wraps around", "push 0..19, pop 10, push 20..29", testQueueFifo);
    r.add("Containers", "Stack is LIFO", "push 0..4, pop twice", testStackLifo);
    r.add("Containers", "MinHeap pops in nondecreasing order", "9 values with a duplicate", testMinHeapOrder);
    r.add("Containers", "Union-Find merges and counts sets", "6 elements, 3 unions, 1 repeat", testUnionFind);
    r.add("BFS/DFS", "BFS on a connected graph", "6 vertices, 6 edges, source A", testBfsConnected);
    r.add("BFS/DFS", "BFS on a disconnected graph / single vertex", "2 components + isolated vertex; 1 vertex", testBfsDisconnectedAndSingle);
    r.add("BFS/DFS", "DFS order and validity", "same graph, source A; disconnected source C", testDfsOrderAndValidity);
    r.add("BFS/DFS", "Directed edges are respected", "A->B, C->B from A", testDirectedTraversalRespectsDirection);
    r.add("Components/cycle", "Connected components", "7 vertices, 3 edges", testComponents);
    r.add("Components/cycle", "Cycle detection: tree / triangle / parallel edges", "tree; triangle+edge; 2 parallel edges", testCycleDetection);
    r.add("Dijkstra", "Several candidate paths", "5 vertices, source A, target E", testDijkstraMultiplePaths);
    r.add("Dijkstra", "Unreachable vertex and zero-weight edge", "weight 0 edge, D->C only, E isolated", testDijkstraUnreachableAndZeroWeight);
    r.add("Dijkstra", "Rejects negative weights", "edge B->C = -2", testDijkstraRejectsNegative);
    r.add("Bellman-Ford", "Negative edge without negative cycle", "5 vertices, edge weight -4", testBellmanFordNegativeEdge);
    r.add("Bellman-Ford", "Reachable negative cycle detected", "B->C->B costs -2", testBellmanFordReachableNegativeCycle);
    r.add("Bellman-Ford", "Unreachable negative cycle is not reported", "cycle D<->E, source A", testBellmanFordUnreachableNegativeCycle);
    r.add("MST", "Kruskal and Prim agree", "6 vertices, 9 edges", testMstKruskalPrimAgree);
    r.add("MST", "Equal-weight edges", "5 vertices, all weights 3", testMstEqualWeights);
    r.add("MST", "Disconnected graph gives a forest", "2 components", testMstDisconnectedForest);
    r.add("Topological sort", "DAG with several valid orders", "6 vertices, 6 directed edges", testKahnDag);
    r.add("Topological sort", "Directed cycle is reported", "B->C->D->B", testKahnCycle);
    r.add("Bipartite", "Tree and even cycle", "5-vertex tree; 6-cycle", testBipartiteTreeAndEvenCycle);
    r.add("Bipartite", "Odd cycle is not bipartite", "5-cycle; triangle component", testBipartiteOddCycle);
    r.add("Bridges", "Path graph", "A-B-C-D-E", testBridgesPathGraph);
    r.add("Bridges", "Simple cycle has no cut vertex", "5-cycle", testBridgesCycleHasNone);
    r.add("Bridges", "Barbell graph and parallel edges", "2 triangles joined, pendant vertex", testBridgesBarbell);
    r.add("Max flow", "Classic network (value 23)", "6 vertices, 9 capacity edges", testMaxFlowClassic);
    r.add("Max flow", "Needs reverse residual edges", "4 vertices, unit capacities", testMaxFlowNeedsReverseResidualEdges);
    r.add("Max flow", "No path from source to sink", "sink unreachable", testMaxFlowNoPath);
    r.add("Randomized", "Dijkstra vs Floyd-Warshall, Kruskal vs Prim vs brute force", "60 random graphs", testRandomShortestPathsAndMst);
    r.add("Randomized", "Bridges, topo order, bipartite, flow validated", "60 random rounds", testRandomBridgesTopoBipartiteFlow);
    r.add("Evidence", "Recorded steps show real state changes", "Dijkstra with step recording", testStepsShowRealExecution);
}
