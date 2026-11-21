#include "../core/Algo.h"
#include "../core/Box.h"
#include "LayoutEngine.h"
#include "../model/Serializer.h"

// ---------------------------------------------------------------------------
TreeSnap TreeSnap::fromString(const std::string& s) {
    TreeSnap t;
    auto tok = Serializer::split(s);
    // iterative preorder rebuild with an explicit stack of (parentIdx, side)
    struct Slot { int parent; int side; };
    List<Slot> st{{-1, -1}};
    for (auto& k : tok) {
        if (st.empty()) break;
        Slot slot = st.back();
        st.pop_back();
        if (k == "#") continue;
        size_t c = k.find(':');
        SnapNode n{};
        n.left = n.right = -1;
        try {
            n.id = std::stoi(k.substr(0, c));
            n.value = std::stoi(k.substr(c + 1));
        } catch (...) {
            return TreeSnap();
        }
        n.parent = slot.parent;
        int idx = (int)t.nodes.size();
        t.nodes.push_back(n);
        if (slot.parent < 0) t.root = idx;
        else if (slot.side == 0) t.nodes[slot.parent].left = idx;
        else t.nodes[slot.parent].right = idx;
        st.push_back({idx, 1});     // right is processed after left
        st.push_back({idx, 0});
    }
    t.finish();
    return t;
}

TreeSnap TreeSnap::fromTree(const BinaryTree* tr) {
    if (!tr) return TreeSnap();
    return fromString(Serializer::serializeIds(tr->root()));
}

TreeSnap TreeSnap::fromHeap(const List<int>& a, int heapSize) {
    TreeSnap t;
    for (int i = 0; i < heapSize; ++i) {
        SnapNode n{};
        n.id = i;
        n.value = a[i];
        n.parent = i == 0 ? -1 : (i - 1) / 2;
        n.left = 2 * i + 1 < heapSize ? 2 * i + 1 : -1;
        n.right = 2 * i + 2 < heapSize ? 2 * i + 2 : -1;
        t.nodes.push_back(n);
    }
    t.root = heapSize > 0 ? 0 : -1;
    t.finish();
    return t;
}

int TreeSnap::indexOf(int id) const {
    for (size_t i = 0; i < nodes.size(); ++i) if (nodes[i].id == id) return (int)i;
    return -1;
}

int TreeSnap::balanceFactor(int idx) const {
    const SnapNode& n = nodes[idx];
    int l = n.left >= 0 ? nodes[n.left].height : 0;
    int r = n.right >= 0 ? nodes[n.right].height : 0;
    return l - r;
}

void TreeSnap::finish() {
    if (root < 0) return;
    // iterative inorder for rank + depth
    List<int> st;
    int cur = root, rank = 0;
    nodes[root].depth = 0;
    while (cur >= 0 || !st.empty()) {
        while (cur >= 0) {
            st.push_back(cur);
            int l = nodes[cur].left;
            if (l >= 0) nodes[l].depth = nodes[cur].depth + 1;
            cur = l;
        }
        cur = st.back();
        st.pop_back();
        nodes[cur].inorder = rank++;
        int r = nodes[cur].right;
        if (r >= 0) nodes[r].depth = nodes[cur].depth + 1;
        cur = r;
    }
    // heights / sizes: children always have larger indices in preorder storage
    // (and in heap storage), so a reverse sweep is a valid bottom-up order.
    for (int i = (int)nodes.size() - 1; i >= 0; --i) {
        SnapNode& n = nodes[i];
        int lh = n.left >= 0 ? nodes[n.left].height : 0, rh = n.right >= 0 ? nodes[n.right].height : 0;
        n.height = 1 + (lh > rh ? lh : rh);
        n.size = 1 + (n.left >= 0 ? nodes[n.left].size : 0) + (n.right >= 0 ? nodes[n.right].size : 0);
    }
}

// ---------------------------------------------------------------------------
namespace {
// Reingold-Tilford style tidy layout. For every subtree we keep its horizontal extent on each level (relative to its root), so two sibling
// subtrees are pushed apart only as far as their contours really need. A tree is then about as wide as its widest level instead of as wide
// as its node count, which keeps big graphs much larger on screen.
struct Contour {
    List<float> lo, hi;       // index 0 = the subtree root's own level
};

Contour buildContour(const TreeSnap& s, int v, float sep, List<float>& rel) {
    Contour c;
    if (v < 0) return c;
    const SnapNode& nd = s.nodes[(size_t)v];
    Contour cl = buildContour(s, nd.left, sep, rel);
    Contour cr = buildContour(s, nd.right, sep, rel);
    c.lo.push_back(0.f);
    c.hi.push_back(0.f);
    size_t hl = cl.lo.size(), hr = cr.lo.size();
    if (hl == 0 && hr == 0) return c;
    float offL = 0.f, offR = 0.f;
    if (hl > 0 && hr > 0) {
        float d = sep;                                           // minimum distance between the two child roots
        size_t m = hl < hr ? hl : hr;
        for (size_t k = 0; k < m; ++k) {
            float need = cl.hi[k] - cr.lo[k] + sep;
            if (need > d) d = need;
        }
        offL = -d / 2.f;
        offR = d / 2.f;
    } else if (hl > 0) offL = -sep / 2.f;
    else offR = sep / 2.f;
    if (hl > 0) rel[(size_t)nd.left] = offL;
    if (hr > 0) rel[(size_t)nd.right] = offR;
    size_t h = hl > hr ? hl : hr;
    for (size_t k = 0; k < h; ++k) {
        float lo, hi;
        if (k < hl && k < hr) {
            lo = cl.lo[k] + offL < cr.lo[k] + offR ? cl.lo[k] + offL : cr.lo[k] + offR;
            hi = cl.hi[k] + offL > cr.hi[k] + offR ? cl.hi[k] + offL : cr.hi[k] + offR;
        } else if (k < hl) { lo = cl.lo[k] + offL; hi = cl.hi[k] + offL; }
        else { lo = cr.lo[k] + offR; hi = cr.hi[k] + offR; }
        c.lo.push_back(lo);
        c.hi.push_back(hi);
    }
    return c;
}
} // namespace

List<NodePos> LayoutEngine::layoutTree(const TreeSnap& s) const {
    List<NodePos> out;
    size_t n = s.nodes.size();
    out.reserve(n);
    if (n == 0) return out;
    if (s.root < 0 || s.nodes[(size_t)s.root].height > 2500) {          // absurdly deep chain: the simple inorder layout (no recursion)
        for (auto& nd : s.nodes) out.push_back({nd.id, {nd.inorder * spacing, nd.depth * levelGap}});
        return out;
    }
    List<float> rel, x;
    rel.assign(n, 0.f);
    x.assign(n, 0.f);
    buildContour(s, s.root, spacing * 1.35f, rel);                       // neighbours on one level are at least 1.35 * spacing apart (room for badges and markers)
    for (size_t i = 0; i < n; ++i) {                                      // parents always come before their children in storage order
        int p = s.nodes[i].parent;
        x[i] = p >= 0 ? x[(size_t)p] + rel[i] : 0.f;
    }
    for (size_t i = 0; i < n; ++i) out.push_back({s.nodes[i].id, {x[i], s.nodes[i].depth * levelGap}});
    return out;
}

bool LayoutEngine::find(const List<NodePos>& v, int id, sf::Vector2f& out) {
    for (auto& p : v)
        if (p.id == id) { out = p.pos; return true; }
    return false;
}

void LayoutEngine::bounds(const List<NodePos>& v, float& minX, float& minY, float& maxX, float& maxY) {
    minX = minY = 0;
    maxX = maxY = 0;
    bool first = true;
    for (auto& p : v) {
        if (first) { minX = maxX = p.pos.x; minY = maxY = p.pos.y; first = false; continue; }
        if (p.pos.x < minX) minX = p.pos.x;
        if (p.pos.x > maxX) maxX = p.pos.x;
        if (p.pos.y < minY) minY = p.pos.y;
        if (p.pos.y > maxY) maxY = p.pos.y;
    }
}
