#include "AVLTree.h"
#include <algorithm>

AVLTree AVLTree::fromKeys(const std::vector<int>& keys, bool autoBal, EventLog* log) {
    AVLTree t;
    t.autoBalance = autoBal;
    t.setLog(log);
    for (int k : keys) t.insert(k);
    return t;
}

int AVLTree::insert(int key) {
    lastCase = "None";
    return BST::insert(key);
}

bool AVLTree::remove(int key) {
    lastCase = "None";
    return BST::remove(key);
}

// ----------------------------------------------------------------------------
// Rotations. Both relink the parent (or root) immediately, so the tree is a
// valid linked structure after every single event (needed for snapshots).
//
//        x                 y
//       / \               / \          rotateLeft(x)
//      A   y     ==>     x   C
//         / \           / \ (subtrees)
//        B   C         A   B
// ----------------------------------------------------------------------------
TreeNode* AVLTree::rotateLeft(TreeNode* x, const std::string& label) {
    TreeNode* y = x->right;
    TreeNode* B = y->left;
    TreeNode* p = x->parent;
    x->right = B;
    if (B) B->parent = x;
    y->left = x;
    x->parent = y;
    replaceChild(p, x, y);
    // heights/sizes: x first (it is now below y)
    x->height = 1 + std::max(nodeHeight(x->left), nodeHeight(x->right));
    x->size = 1 + nodeSize(x->left) + nodeSize(x->right);
    y->height = 1 + std::max(nodeHeight(y->left), nodeHeight(y->right));
    y->size = 1 + nodeSize(y->left) + nodeSize(y->right);
    ++rotations;
    emit({EventType::ROTATE, x->id, y->id, 0, 0, label});
    return y;
}

//          y               x
//         / \             / \          rotateRight(y)
//        x   C   ==>     A   y
//       / \                 / \ (subtrees)
//      A   B               B   C
TreeNode* AVLTree::rotateRight(TreeNode* y, const std::string& label) {
    TreeNode* x = y->left;
    TreeNode* B = x->right;
    TreeNode* p = y->parent;
    y->left = B;
    if (B) B->parent = y;
    x->right = y;
    y->parent = x;
    replaceChild(p, y, x);
    y->height = 1 + std::max(nodeHeight(y->left), nodeHeight(y->right));
    y->size = 1 + nodeSize(y->left) + nodeSize(y->right);
    x->height = 1 + std::max(nodeHeight(x->left), nodeHeight(x->right));
    x->size = 1 + nodeSize(x->left) + nodeSize(x->right);
    ++rotations;
    emit({EventType::ROTATE, y->id, x->id, 0, 0, label});
    return x;
}

TreeNode* AVLTree::rebalance(TreeNode* n) {
    int b = bf(n);
    if (b >= -1 && b <= 1) return n;
    emit({EventType::BALANCE_ALERT, n->id, -1, b, 0});
    std::string c;
    TreeNode* r;
    if (b > 1) {
        if (bf(n->left) >= 0) {             // LL (bf 0 on heavy child: deletion case)
            c = "LL";
            r = rotateRight(n, c);
        } else {                            // LR
            c = "LR";
            rotateLeft(n->left, c);
            r = rotateRight(n, c);
        }
    } else {
        if (bf(n->right) <= 0) {            // RR
            c = "RR";
            r = rotateLeft(n, c);
        } else {                            // RL
            c = "RL";
            rotateRight(n->right, c);
            r = rotateLeft(n, c);
        }
    }
    ++rebalances;
    if (lastCase == "None") lastCase = c;
    return r;
}

void AVLTree::fixUpFrom(TreeNode* n) {
    while (n) {
        updateNode(n);
        if (autoBalance) n = rebalance(n);
        n = n->parent;
    }
}

// ----------------------------------------------------------------------------
bool AVLTree::rotateLeftAt(int id, const std::string& label) {
    TreeNode* x = find(id);
    if (!x || !x->right) return false;
    TreeNode* y = rotateLeft(x, label);
    for (TreeNode* a = y->parent; a; a = a->parent) updateNode(a);
    return true;
}

bool AVLTree::rotateRightAt(int id, const std::string& label) {
    TreeNode* y = find(id);
    if (!y || !y->left) return false;
    TreeNode* x = rotateRight(y, label);
    for (TreeNode* a = x->parent; a; a = a->parent) updateNode(a);
    return true;
}

int AVLTree::balanceFactor(int id) const { return bf(find(id)); }

std::string AVLTree::caseAt(int id) const {
    TreeNode* n = find(id);
    if (!n) return "";
    int b = bf(n);
    if (b > 1) return bf(n->left) >= 0 ? "LL" : "LR";
    if (b < -1) return bf(n->right) <= 0 ? "RR" : "RL";
    return "";
}

std::vector<int> AVLTree::unbalancedNodes() const {
    std::vector<int> out;
    for (int id : preorderIterative()) {
        int b = bf(find(id));
        if (b > 1 || b < -1) out.push_back(id);
    }
    return out;
}

int AVLTree::lowestUnbalanced() const {
    // deepest unbalanced node (postorder visits children before parents)
    for (int id : postorderIterative()) {
        int b = bf(find(id));
        if (b > 1 || b < -1) return id;
    }
    return -1;
}

bool AVLTree::isBalanced() const { return unbalancedNodes().empty(); }

std::string AVLTree::predictInsert(int key) const {
    AVLTree copy(*this);
    copy.setLog(nullptr);
    copy.autoBalance = true;
    copy.insert(key);
    return copy.lastCase;
}

// ----------------------------------------------------------------------------
int AVLTree::kth(int k) const {
    if (k < 1 || k > nodeSize(root_)) return -1;
    TreeNode* n = root_;
    while (n) {
        int ls = nodeSize(n->left);
        if (k == ls + 1) return n->id;
        if (k <= ls) n = n->left;
        else { k -= ls + 1; n = n->right; }
    }
    return -1;
}

std::vector<int> AVLTree::kthPath(int k) const {
    std::vector<int> p;
    if (k < 1 || k > nodeSize(root_)) return p;
    TreeNode* n = root_;
    while (n) {
        p.push_back(n->id);
        int ls = nodeSize(n->left);
        if (k == ls + 1) break;
        if (k <= ls) n = n->left;
        else { k -= ls + 1; n = n->right; }
    }
    return p;
}

int AVLTree::rank(int key) const {
    int r = 0;
    TreeNode* n = root_;
    while (n) {
        if (key < n->value) n = n->left;
        else { r += nodeSize(n->left) + 1; n = n->right; }
    }
    return r;
}
