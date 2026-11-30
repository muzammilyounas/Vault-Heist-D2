#pragma once
#include <string>
#include "../core/Algo.h"
#include "../core/Box.h"
#include "Graph.h"
#include "GraphAlgorithms.h"

// ---------------------------------------------------------------------------
// Validator (Section 7.1).  Independently re-checks algorithm results against correctness INVARIANTS, with its own simple code
// (brute force, Floyd-Warshall, remove-and-recount ...) - it does not call the algorithms it checks, and it knows nothing about the
// GUI.  Every check returns true when the result is valid; otherwise `why` explains the first violation.
// ---------------------------------------------------------------------------
struct Validator {
    // Traversal: every reachable vertex is visited exactly once and parent links are real edges.
    static bool traversal(const Graph& g, int src, const TraversalResult& r, std::string& why);
    // Shortest path: the route is valid (real edges, correct directions) and its total weight equals the reported distance.
    static bool shortestPath(const Graph& g, const List<int>& path, int reportedDist, std::string& why);
    // All distances agree with Floyd-Warshall (graphs without a negative cycle).
    static bool distancesMatchBruteForce(const Graph& g, int src, const List<int>& dist, std::string& why);
    static List<int> bruteForceDistances(const Graph& g, int src);
    // MST: V-1 edges (when connected), connected, acyclic; for a disconnected graph a spanning forest.
    static bool spanningTree(const Graph& g, const List<int>& edges, std::string& why);
    static bool sameMstWeight(const MstResult& a, const MstResult& b, std::string& why);
    static long long bruteForceMstWeight(const Graph& g);        // small graphs only: tries every edge subset
    // Topological order: a permutation in which every edge (u, v) has u before v.
    static bool topologicalOrder(const Graph& g, const List<int>& order, std::string& why);
    static bool hasDirectedCycleBrute(const Graph& g);
    // Bipartite colouring: every vertex coloured and no edge joins two vertices of the same colour.
    static bool bipartiteColouring(const Graph& g, const List<int>& color, std::string& why);
    // Bridges / articulation points: remove each edge / vertex and recount components.
    static List<int> bruteBridges(const Graph& g);
    static List<int> bruteArticulation(const Graph& g);
    static bool cutCandidates(const Graph& g, const BridgeResult& r, std::string& why);
    static int componentCount(const Graph& g, int skipVertex = -1, int skipEdge = -1);
    // Maximum flow: capacity constraints, flow conservation, and flow value == capacity of a minimum cut.
    static bool flow(const Graph& g, int s, int t, const FlowResult& r, std::string& why);
    static bool sameSet(const List<int>& a, const List<int>& b);
};
