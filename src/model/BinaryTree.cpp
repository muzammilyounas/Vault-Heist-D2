#include "BinaryTree.h"
#include "Serializer.h"
#include <random>
#include <stdexcept>
#include <unordered_map>

// ============================================================================
// lifetime
// ============================================================================
BinaryTree::~BinaryTree() { destroy(root_); }

void BinaryTree::destroy(TreeNode* n) {
    // iterative to survive degenerate (height = n) trees without deep recursion
    std::vector<TreeNode*> st;
    if (n) st.push_back(n);
    while (!st.empty()) {
        TreeNode* c = st.back();
        st.pop_back();
        if (c->left) st.push_back(c->left);
        if (c->right) st.push_back(c->right);
        delete c;
    }
}

TreeNode* BinaryTree::cloneRec(const TreeNode* n, TreeNode* parent) {
    if (!n) return nullptr;
    TreeNode* c = new TreeNode(n->id, n->value);
    c->height = n->height;
    c->size = n->size;
    c->parent = parent;
    c->left = cloneRec(n->left, c);
    c->right = cloneRec(n->right, c);
    return c;
}

BinaryTree::BinaryTree(const BinaryTree& o)
    : root_(cloneRec(o.root_, nullptr)), nextId_(o.nextId_), log_(o.log_) {}

BinaryTree& BinaryTree::operator=(const BinaryTree& o) {
    if (this != &o) {
        TreeNode* copy = cloneRec(o.root_, nullptr);
        destroy(root_);
        root_ = copy;
        nextId_ = o.nextId_;
        log_ = o.log_;
    }
    return *this;
}

BinaryTree::BinaryTree(BinaryTree&& o) noexcept : root_(o.root_), nextId_(o.nextId_), log_(o.log_) {
    o.root_ = nullptr;
}

BinaryTree& BinaryTree::operator=(BinaryTree&& o) noexcept {
    if (this != &o) {
        destroy(root_);
        root_ = o.root_;
        nextId_ = o.nextId_;
        log_ = o.log_;
        o.root_ = nullptr;
    }
    return *this;
}

void BinaryTree::clear() {
    destroy(root_);
    root_ = nullptr;
}

void BinaryTree::emit(Event e) const {
    if (!logging()) return;
    if (log_->captureSnapshots) e.snapshot = Serializer::serializeIds(root_);
    log_->add(e);
}

// ============================================================================
// access
// ============================================================================
int BinaryTree::count() const { return (int)preorderIterative().size(); }

TreeNode* BinaryTree::find(int id) const {
    std::vector<TreeNode*> st;
    if (root_) st.push_back(root_);
    while (!st.empty()) {
        TreeNode* n = st.back();
        st.pop_back();
        if (n->id == id) return n;
        if (n->right) st.push_back(n->right);
        if (n->left) st.push_back(n->left);
    }
    return nullptr;
}

TreeNode* BinaryTree::findByValue(int value) const {
    std::vector<TreeNode*> st;
    if (root_) st.push_back(root_);
    while (!st.empty()) {
        TreeNode* n = st.back();
        st.pop_back();
        if (n->value == value) return n;
        if (n->right) st.push_back(n->right);
        if (n->left) st.push_back(n->left);
    }
    return nullptr;
}

std::vector<int> BinaryTree::valuesOf(const std::vector<int>& ids) const {
    std::vector<int> out;
    for (int id : ids) {
        TreeNode* n = find(id);
        out.push_back(n ? n->value : 0);
    }
    return out;
}

// ============================================================================
// construction
// ============================================================================
int BinaryTree::addRoot(int value) {
    if (root_) return -1;
    root_ = newNode(value);
    emit({EventType::INSERT, root_->id, -1, -1, 0});
    return root_->id;
}

int BinaryTree::addChild(int parentId, int side, int value) {
    TreeNode* p = find(parentId);
    if (!p) return -1;
    TreeNode*& slot = side == 0 ? p->left : p->right;
    if (slot) return -1;
    slot = newNode(value);
    slot->parent = p;
    recomputeAugmentation();
    emit({EventType::INSERT, slot->id, p->id, side, 0});
    return slot->id;
}

void BinaryTree::adopt(TreeNode* r, int nextId) {
    destroy(root_);
    root_ = r;
    if (root_) root_->parent = nullptr;
    nextId_ = nextId;
    recomputeAugmentation();
}

BinaryTree BinaryTree::randomTree(int n, unsigned seed, int minValue, int maxValue) {
    std::mt19937 rng(seed);
    // distinct values: partial Fisher-Yates over the value range
    std::vector<int> pool;
    for (int v = minValue; v <= maxValue; ++v) pool.push_back(v);
    if ((int)pool.size() < n) throw std::invalid_argument("value range too small");
    for (int i = 0; i < n; ++i) {
        std::uniform_int_distribution<int> d(i, (int)pool.size() - 1);
        int j = d(rng);
        std::swap(pool[i], pool[j]);
    }
    BinaryTree t;
    if (n <= 0) return t;
    t.root_ = t.newNode(pool[0]);
    std::vector<TreeNode*> open{t.root_};   // nodes with at least one free slot
    for (int i = 1; i < n; ++i) {
        std::uniform_int_distribution<int> pick(0, (int)open.size() - 1);
        int k = pick(rng);
        TreeNode* p = open[k];
        int side;
        if (!p->left && !p->right) side = (int)(rng() % 2);
        else side = p->left ? 1 : 0;
        TreeNode* c = t.newNode(pool[i]);
        c->parent = p;
        (side == 0 ? p->left : p->right) = c;
        if (p->left && p->right) {          // p is full, remove from open list
            open[k] = open.back();
            open.pop_back();
        }
        open.push_back(c);
    }
    t.recomputeAugmentation();
    return t;
}

// ============================================================================
// traversals - recursive
// ============================================================================
static void preRec(const TreeNode* n, std::vector<int>& o) {
    if (!n) return;
    o.push_back(n->id); preRec(n->left, o); preRec(n->right, o);
}
static void inRec(const TreeNode* n, std::vector<int>& o) {
    if (!n) return;
    inRec(n->left, o); o.push_back(n->id); inRec(n->right, o);
}
static void postRec(const TreeNode* n, std::vector<int>& o) {
    if (!n) return;
    postRec(n->left, o); postRec(n->right, o); o.push_back(n->id);
}
static void levelRec(const TreeNode* n, int level, std::vector<int>& o) {
    if (!n) return;
    if (level == 1) { o.push_back(n->id); return; }
    levelRec(n->left, level - 1, o);
    levelRec(n->right, level - 1, o);
}

std::vector<int> BinaryTree::preorder() const { std::vector<int> o; preRec(root_, o); return o; }
std::vector<int> BinaryTree::inorder() const { std::vector<int> o; inRec(root_, o); return o; }
std::vector<int> BinaryTree::postorder() const { std::vector<int> o; postRec(root_, o); return o; }
std::vector<int> BinaryTree::levelOrderRecursive() const {
    std::vector<int> o;
    int h = height();
    for (int l = 1; l <= h; ++l) levelRec(root_, l, o);
    return o;
}

// ============================================================================
// traversals - iterative (explicit stack / queue built on std::vector)
// ============================================================================
std::vector<int> BinaryTree::preorderIterative() const {
    std::vector<int> o;
    std::vector<TreeNode*> st;
    if (root_) st.push_back(root_);
    while (!st.empty()) {
        TreeNode* n = st.back();
        st.pop_back();
        o.push_back(n->id);
        if (n->right) st.push_back(n->right);
        if (n->left) st.push_back(n->left);
    }
    return o;
}

std::vector<int> BinaryTree::inorderIterative() const {
    std::vector<int> o;
    std::vector<TreeNode*> st;
    TreeNode* cur = root_;
    while (cur || !st.empty()) {
        while (cur) { st.push_back(cur); cur = cur->left; }
        cur = st.back();
        st.pop_back();
        o.push_back(cur->id);
        cur = cur->right;
    }
    return o;
}

std::vector<int> BinaryTree::postorderIterative() const {
    std::vector<int> o;
    std::vector<TreeNode*> st;
    TreeNode* cur = root_;
    TreeNode* lastVisited = nullptr;
    while (cur || !st.empty()) {
        if (cur) { st.push_back(cur); cur = cur->left; continue; }
        TreeNode* top = st.back();
        if (top->right && lastVisited != top->right) {
            cur = top->right;
        } else {
            o.push_back(top->id);
            lastVisited = top;
            st.pop_back();
        }
    }
    return o;
}

std::vector<int> BinaryTree::levelOrder() const {
    std::vector<int> o;
    std::vector<TreeNode*> q;        // queue = vector + head index
    size_t head = 0;
    if (root_) q.push_back(root_);
    while (head < q.size()) {
        TreeNode* n = q[head++];
        o.push_back(n->id);
        if (n->left) q.push_back(n->left);
        if (n->right) q.push_back(n->right);
    }
    return o;
}

std::vector<int> BinaryTree::traversal(const std::string& name) const {
    if (name == "preorder") return preorder();
    if (name == "inorder") return inorder();
    if (name == "postorder") return postorder();
    if (name == "levelorder") return levelOrder();
    throw std::invalid_argument("unknown traversal " + name);
}

// ============================================================================
// reconstruction
// ============================================================================
static void checkInputs(const std::vector<int>& a, const std::vector<int>& in,
                        std::unordered_map<int, int>& pos) {
    if (a.size() != in.size()) throw std::invalid_argument("traversal lengths differ");
    for (int i = 0; i < (int)in.size(); ++i) {
        if (pos.count(in[i])) throw std::invalid_argument("values must be distinct");
        pos[in[i]] = i;
    }
    for (int v : a)
        if (!pos.count(v)) throw std::invalid_argument("traversals contain different values");
}

// pre[preL..] with inorder window [inL, inR]
static TreeNode* buildPI(const std::vector<int>& pre, int& preIdx, int inL, int inR,
                         std::unordered_map<int, int>& pos, int& nextId, TreeNode* parent) {
    if (inL > inR) return nullptr;
    int v = pre[preIdx++];
    int m = pos[v];
    if (m < inL || m > inR) throw std::invalid_argument("traversals are inconsistent");
    TreeNode* n = new TreeNode(nextId++, v);
    n->parent = parent;
    n->left = buildPI(pre, preIdx, inL, m - 1, pos, nextId, n);
    n->right = buildPI(pre, preIdx, m + 1, inR, pos, nextId, n);
    return n;
}

// post consumed from the back: root, then RIGHT subtree, then left
static TreeNode* buildPostI(const std::vector<int>& post, int& postIdx, int inL, int inR,
                            std::unordered_map<int, int>& pos, int& nextId, TreeNode* parent) {
    if (inL > inR) return nullptr;
    int v = post[postIdx--];
    int m = pos[v];
    if (m < inL || m > inR) throw std::invalid_argument("traversals are inconsistent");
    TreeNode* n = new TreeNode(nextId++, v);
    n->parent = parent;
    n->right = buildPostI(post, postIdx, m + 1, inR, pos, nextId, n);
    n->left = buildPostI(post, postIdx, inL, m - 1, pos, nextId, n);
    return n;
}

BinaryTree BinaryTree::buildFromPreIn(const std::vector<int>& pre, const std::vector<int>& in) {
    std::unordered_map<int, int> pos;
    checkInputs(pre, in, pos);
    BinaryTree t;
    int idx = 0, nid = 0;
    TreeNode* r = buildPI(pre, idx, 0, (int)in.size() - 1, pos, nid, nullptr);
    t.adopt(r, nid);
    return t;
}

BinaryTree BinaryTree::buildFromPostIn(const std::vector<int>& post, const std::vector<int>& in) {
    std::unordered_map<int, int> pos;
    checkInputs(post, in, pos);
    BinaryTree t;
    int idx = (int)post.size() - 1, nid = 0;
    TreeNode* r = buildPostI(post, idx, 0, (int)in.size() - 1, pos, nid, nullptr);
    t.adopt(r, nid);
    return t;
}

// ============================================================================
// measures
// ============================================================================
int BinaryTree::heightOf(const TreeNode* n) {
    if (!n) return 0;
    int l = heightOf(n->left), r = heightOf(n->right);
    return 1 + (l > r ? l : r);
}

// postorder: returns height (nodes), updates best path length in EDGES
static int diamRec(const TreeNode* n, int& best) {
    if (!n) return 0;
    int l = diamRec(n->left, best), r = diamRec(n->right, best);
    if (l + r > best) best = l + r;   // l + r nodes below => l + r edges through n
    return 1 + (l > r ? l : r);
}

int BinaryTree::diameter() const {
    int best = 0;
    diamRec(root_, best);
    return best;
}

int BinaryTree::depthOf(int id) const {
    auto p = pathTo(id);
    return p.empty() ? -1 : (int)p.size() - 1;
}

// ============================================================================
// LCA and paths
// ============================================================================
static const TreeNode* lcaRec(const TreeNode* n, int a, int b) {
    if (!n || n->id == a || n->id == b) return n;
    const TreeNode* l = lcaRec(n->left, a, b);
    const TreeNode* r = lcaRec(n->right, a, b);
    if (l && r) return n;
    return l ? l : r;
}

int BinaryTree::lca(int a, int b) const {
    if (!find(a) || !find(b)) return -1;
    const TreeNode* n = lcaRec(root_, a, b);
    return n ? n->id : -1;
}

std::vector<int> BinaryTree::pathTo(int id) const {
    std::vector<int> p;
    TreeNode* n = find(id);
    for (; n; n = n->parent) p.push_back(n->id);
    // reverse into root..id order
    for (size_t i = 0, j = p.size(); i + 1 < j; ++i, --j) std::swap(p[i], p[j - 1]);
    return p;
}

std::vector<int> BinaryTree::pathBetween(int a, int b) const {
    int l = lca(a, b);
    if (l < 0) return {};
    std::vector<int> pa = pathTo(a), pb = pathTo(b);
    std::vector<int> out;
    // a up to lca
    for (size_t i = pa.size(); i-- > 0;) {
        out.push_back(pa[i]);
        if (pa[i] == l) break;
    }
    // below lca down to b
    bool after = false;
    for (int id : pb) {
        if (after) out.push_back(id);
        if (id == l) after = true;
    }
    return out;
}

// ============================================================================
// mirror / comparison
// ============================================================================
static void mirrorRec(TreeNode* n, const BinaryTree& t, std::vector<TreeNode*>& order) {
    if (!n) return;
    mirrorRec(n->left, t, order);
    mirrorRec(n->right, t, order);
    order.push_back(n);
}

void BinaryTree::mirror() {
    std::vector<TreeNode*> order;          // postorder = bottom-up
    mirrorRec(root_, *this, order);
    for (TreeNode* n : order) {
        std::swap(n->left, n->right);
        emit({EventType::SWAP_CHILDREN, n->id});
    }
}

bool BinaryTree::swapChildren(int id) {
    TreeNode* n = find(id);
    if (!n) return false;
    std::swap(n->left, n->right);
    emit({EventType::SWAP_CHILDREN, n->id});
    return true;
}

bool BinaryTree::sameTree(const TreeNode* a, const TreeNode* b) {
    if (!a || !b) return a == b;
    return a->value == b->value && sameTree(a->left, b->left) && sameTree(a->right, b->right);
}

bool BinaryTree::isSameTree(const BinaryTree& o) const { return sameTree(root_, o.root_); }

static bool mirrorEq(const TreeNode* a, const TreeNode* b) {
    if (!a || !b) return a == b;
    return a->value == b->value && mirrorEq(a->left, b->right) && mirrorEq(a->right, b->left);
}

bool BinaryTree::isSymmetric() const { return !root_ || mirrorEq(root_->left, root_->right); }
bool BinaryTree::isMirrorOf(const BinaryTree& o) const { return mirrorEq(root_, o.root_); }

// ============================================================================
// augmentation
// ============================================================================
void BinaryTree::recomputeRec(TreeNode* n) {
    if (!n) return;
    recomputeRec(n->left);
    recomputeRec(n->right);
    int l = nodeHeight(n->left), r = nodeHeight(n->right);
    n->height = 1 + (l > r ? l : r);
    n->size = 1 + nodeSize(n->left) + nodeSize(n->right);
}

void BinaryTree::recomputeAugmentation() { recomputeRec(root_); }
