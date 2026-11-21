#include "../core/Algo.h"
#include "../core/Box.h"
#include "Validator.h"

std::string ValidationResult::summary() const {
    if (ok) return "valid";
    std::string s;
    for (size_t i = 0; i < errors.size() && i < 5; ++i) s += (i ? "; " : "") + errors[i];
    if (errors.size() > 5) s += "; ...";
    return s;
}

namespace Validator {

// every node of the tree, any order, O(n)
static List<const TreeNode*> allNodes(const BinaryTree& t) {
    List<const TreeNode*> out, st;
    if (t.root()) st.push_back(t.root());
    while (!st.empty()) {
        const TreeNode* n = st.back();
        st.pop_back();
        out.push_back(n);
        if (n->left) st.push_back(n->left);
        if (n->right) st.push_back(n->right);
    }
    return out;
}

ValidationResult checkStructure(const BinaryTree& t) {
    ValidationResult r;
    const TreeNode* root = t.root();
    if (!root) return r;
    if (root->parent) r.fail("root has a parent pointer");
    // ids are in [0, nextId); a seen[] array detects cycles / shared nodes
    int cap = t.nextId();
    List<char> seen;
    seen.assign(cap > 0 ? cap : 1, 0);
    List<const TreeNode*> st{root};
    int visited = 0;
    while (!st.empty()) {
        const TreeNode* n = st.back();
        st.pop_back();
        if (n->id < 0 || n->id >= cap) { r.fail("node id " + std::to_string(n->id) + " out of range"); return r; }
        if (seen[n->id]) { r.fail("node #" + std::to_string(n->id) + " reached twice (cycle or shared node)"); return r; }
        seen[n->id] = 1;
        ++visited;
        const TreeNode* kids[2] = {n->left, n->right};
        for (const TreeNode* c : kids) {
            if (!c) continue;
            if (c->parent != n)
                r.fail("parent pointer of #" + std::to_string(c->id) + " does not point to #" + std::to_string(n->id));
            st.push_back(c);
        }
    }
    int counted = (int)t.preorderIterative().size();
    if (counted != visited) r.fail("node count mismatch");
    return r;
}

ValidationResult checkBST(const BST& t) {
    ValidationResult r = checkStructure(t);
    if (!r.ok) return r;
    // each node must lie strictly inside (lo, hi) inherited from its ancestors
    struct Item { const TreeNode* n; long long lo, hi; };
    List<Item> st;
    const long long kNoBound = 1LL << 62;     // far outside the int range of any key (keeps <climits> out of the project)
    if (t.root()) st.push_back({t.root(), -kNoBound, kNoBound});
    while (!st.empty()) {
        Item it = st.back();
        st.pop_back();
        long long v = it.n->value;
        if (v <= it.lo || v >= it.hi)
            r.fail("BST order violated at key " + std::to_string(it.n->value));
        if (it.n->left) st.push_back({it.n->left, it.lo, v});
        if (it.n->right) st.push_back({it.n->right, v, it.hi});
    }
    return r;
}

ValidationResult checkAugmentation(const BinaryTree& t) {
    ValidationResult r;
    // each node is compared with values derived from its children's stored
    // fields; if every node passes, all stored values equal recomputed ones.
    for (const TreeNode* n : allNodes(t)) {
        int lh = nodeHeight(n->left), rh = nodeHeight(n->right);
        int h = 1 + (lh > rh ? lh : rh);
        int s = 1 + nodeSize(n->left) + nodeSize(n->right);
        if (n->height != h)
            r.fail("height of key " + std::to_string(n->value) + " is " + std::to_string(n->height) +
                   ", expected " + std::to_string(h));
        if (n->size != s)
            r.fail("size of key " + std::to_string(n->value) + " is " + std::to_string(n->size) +
                   ", expected " + std::to_string(s));
    }
    return r;
}

ValidationResult checkAVL(const AVLTree& t) {
    ValidationResult r = checkBST(t);
    if (!r.ok) return r;
    r.merge(checkAugmentation(t));
    if (!r.ok) return r;
    for (const TreeNode* n : allNodes(t)) {
        int b = AVLTree::bf(n);
        if (b > 1 || b < -1)
            r.fail("balance factor " + std::to_string(b) + " at key " + std::to_string(n->value));
    }
    return r;
}

ValidationResult checkHeap(const MaxHeap& h) {
    ValidationResult r;
    const auto& a = h.data();
    int n = h.heapSize();
    if (n < 0 || n > (int)a.size()) { r.fail("heap size out of range"); return r; }
    for (int i = 1; i < n; ++i)
        if (a[i] > a[(i - 1) / 2])
            r.fail("heap property violated: [" + std::to_string(i) + "]=" + std::to_string(a[i]) + " > parent [" +
                   std::to_string((i - 1) / 2) + "]=" + std::to_string(a[(i - 1) / 2]));
    if (!h.sortedRegionValid()) r.fail("sorted region is not consistent with the active heap");
    return r;
}

} // namespace Validator
