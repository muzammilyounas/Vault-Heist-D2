#include "BST.h"

BST BST::fromKeys(const std::vector<int>& keys, EventLog* log) {
    BST t;
    t.setLog(log);
    for (int k : keys) t.insert(k);
    return t;
}

TreeNode* BST::findKey(int key) const {
    TreeNode* n = root_;
    while (n && n->value != key) n = key < n->value ? n->left : n->right;
    return n;
}

std::vector<int> BST::searchPath(int key) const {
    std::vector<int> p;
    TreeNode* n = root_;
    while (n) {
        p.push_back(n->id);
        if (key == n->value) break;
        n = key < n->value ? n->left : n->right;
    }
    return p;
}

std::vector<int> BST::sortedKeys() const { return valuesOf(inorderIterative()); }

// ----------------------------------------------------------------------------
void BST::updateNode(TreeNode* n) {
    int l = nodeHeight(n->left), r = nodeHeight(n->right);
    int h = 1 + (l > r ? l : r);
    int s = 1 + nodeSize(n->left) + nodeSize(n->right);
    if (h != n->height) {
        int old = n->height;
        n->height = h;
        emit({EventType::UPDATE_HEIGHT, n->id, -1, old, h});
    }
    if (s != n->size) {
        int old = n->size;
        n->size = s;
        emit({EventType::UPDATE_SIZE, n->id, -1, old, s});
    }
}

void BST::fixUpFrom(TreeNode* n) {
    for (; n; n = n->parent) updateNode(n);
}

void BST::replaceChild(TreeNode* parent, TreeNode* oldChild, TreeNode* newChild) {
    if (!parent) root_ = newChild;
    else if (parent->left == oldChild) parent->left = newChild;
    else parent->right = newChild;
    if (newChild) newChild->parent = parent;
}

// ----------------------------------------------------------------------------
int BST::insert(int key) {
    TreeNode* parent = nullptr;
    TreeNode* cur = root_;
    int side = -1;
    while (cur) {
        ++comparisons;
        int res = key < cur->value ? -1 : (key > cur->value ? 1 : 0);
        emit({EventType::COMPARE, cur->id, -1, key, res});
        if (res == 0) {
            emit({EventType::DONE, -1, -1, 0, 0, "duplicate key " + std::to_string(key) + " rejected"});
            return -1;
        }
        parent = cur;
        side = res < 0 ? 0 : 1;
        cur = res < 0 ? cur->left : cur->right;
    }
    TreeNode* n = newNode(key);
    n->parent = parent;
    if (!parent) root_ = n;
    else (side == 0 ? parent->left : parent->right) = n;
    emit({EventType::INSERT, n->id, parent ? parent->id : -1, side, 0});
    fixUpFrom(parent);
    emit({EventType::DONE, -1, -1, 0, 0, "inserted " + std::to_string(key)});
    return n->id;
}

int BST::search(int key) {
    TreeNode* cur = root_;
    while (cur) {
        ++comparisons;
        int res = key < cur->value ? -1 : (key > cur->value ? 1 : 0);
        emit({EventType::COMPARE, cur->id, -1, key, res});
        if (res == 0) {
            emit({EventType::HIGHLIGHT_SUBTREE, cur->id, -1, 0, 0, "result"});
            return cur->id;
        }
        cur = res < 0 ? cur->left : cur->right;
    }
    emit({EventType::DONE, -1, -1, 0, 0, "key " + std::to_string(key) + " not found"});
    return -1;
}

int BST::deleteCase(int key) const {
    TreeNode* n = findKey(key);
    if (!n) return 0;
    if (n->isLeaf()) return 1;
    if (!n->left || !n->right) return 2;
    return 3;
}

TreeNode* BST::spliceOut(TreeNode* n) {
    TreeNode* child = n->left ? n->left : n->right;
    TreeNode* parent = n->parent;
    int side = parent ? (parent->left == n ? 0 : 1) : -1;
    replaceChild(parent, n, child);
    emit({EventType::UNLINK, n->id, parent ? parent->id : -1, side, 0, child ? "bypass" : "leaf"});
    delete n;
    return parent;
}

bool BST::remove(int key) {
    // locate with comparisons
    TreeNode* n = root_;
    while (n) {
        ++comparisons;
        int res = key < n->value ? -1 : (key > n->value ? 1 : 0);
        emit({EventType::COMPARE, n->id, -1, key, res});
        if (res == 0) break;
        n = res < 0 ? n->left : n->right;
    }
    if (!n) {
        emit({EventType::DONE, -1, -1, 0, 0, "key " + std::to_string(key) + " not found"});
        return false;
    }
    TreeNode* fixFrom;
    if (n->left && n->right) {
        // case 3: inorder successor = minimum of right subtree
        TreeNode* s = n->right;
        emit({EventType::VISIT, s->id});
        while (s->left) { s = s->left; emit({EventType::VISIT, s->id}); }
        emit({EventType::HIGHLIGHT_SUBTREE, s->id, -1, 0, 0, "successor"});
        int oldN = n->value, oldS = s->value;
        n->value = s->value;
        emit({EventType::SWAP_VALUE, n->id, s->id, oldN, oldS});
        fixFrom = spliceOut(s);   // successor has no left child
    } else {
        fixFrom = spliceOut(n);   // case 1 (leaf) or case 2 (one child)
    }
    fixUpFrom(fixFrom);
    emit({EventType::DONE, -1, -1, 0, 0, "deleted " + std::to_string(key)});
    return true;
}

// ----------------------------------------------------------------------------
int BST::findMin() const {
    TreeNode* n = root_;
    if (!n) return -1;
    while (n->left) n = n->left;
    return n->id;
}

int BST::findMax() const {
    TreeNode* n = root_;
    if (!n) return -1;
    while (n->right) n = n->right;
    return n->id;
}

int BST::successor(int id) const {
    TreeNode* n = find(id);
    if (!n) return -1;
    if (n->right) {
        n = n->right;
        while (n->left) n = n->left;
        return n->id;
    }
    TreeNode* p = n->parent;
    while (p && n == p->right) { n = p; p = p->parent; }
    return p ? p->id : -1;
}

int BST::predecessor(int id) const {
    TreeNode* n = find(id);
    if (!n) return -1;
    if (n->left) {
        n = n->left;
        while (n->right) n = n->right;
        return n->id;
    }
    TreeNode* p = n->parent;
    while (p && n == p->left) { n = p; p = p->parent; }
    return p ? p->id : -1;
}

// inorder with pruning: if key <= lo the left subtree cannot contain answers,
// if key >= hi the right subtree cannot. Skipped subtrees are greyed out.
void BST::rangeRec(TreeNode* n, int lo, int hi, std::vector<int>& out, int& visited) {
    if (!n) return;
    ++visited;
    comparisons += 2;
    emit({EventType::VISIT, n->id});
    if (n->value > lo) rangeRec(n->left, lo, hi, out, visited);
    else if (n->left) emit({EventType::HIGHLIGHT_SUBTREE, n->left->id, -1, 0, 0, "skipped"});
    if (n->value >= lo && n->value <= hi) {
        out.push_back(n->id);
        emit({EventType::HIGHLIGHT_SUBTREE, n->id, -1, 0, 0, "result"});
    }
    if (n->value < hi) rangeRec(n->right, lo, hi, out, visited);
    else if (n->right) emit({EventType::HIGHLIGHT_SUBTREE, n->right->id, -1, 0, 0, "skipped"});
}

std::vector<int> BST::rangeQuery(int lo, int hi, int* visitedOut) {
    std::vector<int> out;
    int visited = 0;
    rangeRec(root_, lo, hi, out, visited);
    emit({EventType::DONE, -1, -1, 0, 0,
          "range [" + std::to_string(lo) + "," + std::to_string(hi) + "]: " + std::to_string(out.size()) +
              " rooms found, " + std::to_string(visited) + " visited"});
    if (visitedOut) *visitedOut = visited;
    return out;
}

int BST::kthSmallest(int k) {
    // iterative inorder with a counter: O(h + k), O(n) worst case
    std::vector<TreeNode*> st;
    TreeNode* cur = root_;
    int count = 0;
    while (cur || !st.empty()) {
        while (cur) { st.push_back(cur); cur = cur->left; }
        cur = st.back();
        st.pop_back();
        ++comparisons;
        emit({EventType::VISIT, cur->id});
        if (++count == k) return cur->id;
        cur = cur->right;
    }
    return -1;
}

int BST::lcaBST(int a, int b) const {
    if (!findKey(a) || !findKey(b)) return -1;
    TreeNode* n = root_;
    while (n) {
        if (a < n->value && b < n->value) n = n->left;
        else if (a > n->value && b > n->value) n = n->right;
        else return n->id;
    }
    return -1;
}
