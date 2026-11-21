#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <SFML/System/Vector2.hpp>
#include <string>
#include "../model/BinaryTree.h"

// ---------------------------------------------------------------------------
// TreeSnap: a lightweight, GUI-side copy of a tree's shape (from the preorder
// "id:value" snapshot attached to events, or from a live tree). Height, size
// and depth are recomputed here, so the GUI never touches model nodes while an
// animation is playing.
// ---------------------------------------------------------------------------
struct SnapNode {
    int id, value;
    int left = -1, right = -1, parent = -1;   // indices into TreeSnap::nodes
    int height = 1, size = 1, depth = 0;
    int inorder = 0;
};

struct TreeSnap {
    List<SnapNode> nodes;
    int root = -1;

    static TreeSnap fromString(const std::string& snapshot);
    static TreeSnap fromTree(const BinaryTree* t);
    static TreeSnap fromHeap(const List<int>& a, int heapSize);   // ids = array indices
    int indexOf(int id) const;                       // -1 if not present (linear, small trees)
    int balanceFactor(int idx) const;
    bool empty() const { return nodes.empty(); }

private:
    void finish();                                   // depth, inorder index, height, size
};

// ---------------------------------------------------------------------------
// LayoutEngine: (x, y) for every node, and rectangles for array cells.
//   x = tidy (Reingold-Tilford) layout: sibling subtrees are only pushed apart as far as their outlines need, so a graph is about as
//       wide as its widest level (the old inorder layout was as wide as the node count)
//   y = depth * levelGap
// Heap trees use the same rule on the implicit tree (index arithmetic).
// ---------------------------------------------------------------------------
struct NodePos {
    int id;
    sf::Vector2f pos;
};

class LayoutEngine {
public:
    float spacing = 64.f, levelGap = 86.f, radius = 22.f;

    List<NodePos> layoutTree(const TreeSnap& s) const;
    // array cells for a heap: rectangle i starts at origin + (i * (cell + gap), 0)
    sf::Vector2f cellPos(int i, sf::Vector2f origin, float cell = 52.f, float gap = 6.f) const {
        return {origin.x + i * (cell + gap), origin.y};
    }
    static bool find(const List<NodePos>& v, int id, sf::Vector2f& out);
    // bounding box of a layout (for "fit to screen")
    static void bounds(const List<NodePos>& v, float& minX, float& minY, float& maxX, float& maxY);
};
