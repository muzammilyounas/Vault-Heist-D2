// Unit tests for the model layer (Section 9.1). No GUI code is linked.
#include "../src/core/Algo.h"
#include "../src/core/Box.h"
#include <cmath>
#include "TestFramework.h"
#include "../src/model/AVLTree.h"
#include "../src/model/BST.h"
#include "../src/model/BinaryTree.h"
#include "../src/model/MaxHeap.h"
#include "../src/model/Serializer.h"
#include "../src/model/Validator.h"

// --- helpers ---------------------------------------------------------------
static BinaryTree sampleTree() {
    //         1
    //       /   \ .
    //      2     3
    //     / \     \ .
    //    4   5     6
    BinaryTree t;
    int r = t.addRoot(1);
    int a = t.addChild(r, 0, 2);
    int b = t.addChild(r, 1, 3);
    t.addChild(a, 0, 4);
    t.addChild(a, 1, 5);
    t.addChild(b, 1, 6);
    return t;
}

static List<int> vals(const BinaryTree& t, const List<int>& ids) { return t.valuesOf(ids); }

static List<int> shuffled(int n, unsigned seed) {
    List<int> v;
    for (int i = 1; i <= n; ++i) v.push_back(i);
    Rng rng(seed);
    shuffleList(v, rng);
    return v;
}

// ============================================================================
// Traversals
// ============================================================================
TEST("Traversals", "empty tree gives empty lists", t01) {
    BinaryTree t;
    CHECK(t.preorder().empty());
    CHECK(t.inorderIterative().empty());
    CHECK(t.postorderIterative().empty());
    CHECK(t.levelOrder().empty());
    CHECK_EQ(t.height(), 0);
    CHECK_EQ(t.diameter(), 0);
}

TEST("Traversals", "single node", t02) {
    BinaryTree t;
    t.addRoot(42);
    for (const std::string& name : List<std::string>{"preorder", "inorder", "postorder", "levelorder"})
        CHECK_EQ(vals(t, t.traversal(name)), List<int>{42});
    CHECK_EQ(t.height(), 1);
}

TEST("Traversals", "sample tree orders", t03) {
    BinaryTree t = sampleTree();
    CHECK_EQ(vals(t, t.preorder()), (List<int>{1, 2, 4, 5, 3, 6}));
    CHECK_EQ(vals(t, t.inorder()), (List<int>{4, 2, 5, 1, 3, 6}));
    CHECK_EQ(vals(t, t.postorder()), (List<int>{4, 5, 2, 6, 3, 1}));
    CHECK_EQ(vals(t, t.levelOrder()), (List<int>{1, 2, 3, 4, 5, 6}));
}

TEST("Traversals", "recursive equals iterative (random, skewed, full)", t04) {
    List<BinaryTree> trees;
    for (unsigned s = 1; s <= 20; ++s) trees.push_back(BinaryTree::randomTree(1 + s % 15, s, 1, 99));
    trees.push_back(BST::fromKeys({1, 2, 3, 4, 5, 6, 7, 8}));       // right skewed
    trees.push_back(BST::fromKeys({8, 7, 6, 5, 4, 3, 2, 1}));       // left skewed
    trees.push_back(BST::fromKeys({4, 2, 6, 1, 3, 5, 7}));          // full
    for (auto& t : trees) {
        CHECK_EQ(t.preorder(), t.preorderIterative());
        CHECK_EQ(t.inorder(), t.inorderIterative());
        CHECK_EQ(t.postorder(), t.postorderIterative());
        CHECK_EQ(t.levelOrder(), t.levelOrderRecursive());
        CHECK(Validator::checkStructure(t).ok);
    }
}

TEST("Traversals", "height, diameter, LCA, paths", t05) {
    BinaryTree t = sampleTree();
    CHECK_EQ(t.height(), 3);
    CHECK_EQ(t.diameter(), 4);   // 4-2-1-3-6
    int n4 = t.findByValue(4)->id, n5 = t.findByValue(5)->id, n6 = t.findByValue(6)->id;
    CHECK_EQ(t.lca(n4, n5), t.findByValue(2)->id);
    CHECK_EQ(t.lca(n4, n6), t.root()->id);
    CHECK_EQ(t.lca(n4, 999), -1);
    CHECK_EQ(vals(t, t.pathTo(n6)), (List<int>{1, 3, 6}));
    CHECK_EQ(vals(t, t.pathBetween(n4, n6)), (List<int>{4, 2, 1, 3, 6}));
    CHECK_EQ(t.depthOf(n5), 2);
}

TEST("Traversals", "mirror and symmetry", t06) {
    BinaryTree t = sampleTree();
    BinaryTree m = t;
    m.mirror();
    CHECK(m.isMirrorOf(t));
    CHECK_EQ(vals(m, m.inorder()), (List<int>{6, 3, 1, 5, 2, 4}));
    m.mirror();
    CHECK(m.isSameTree(t));
    BinaryTree s;
    int r = s.addRoot(1);
    s.addChild(r, 0, 2);
    s.addChild(r, 1, 2);
    CHECK(s.isSymmetric());
    CHECK(!t.isSymmetric());
}

// ============================================================================
// Reconstruction
// ============================================================================
TEST("Reconstruction", "round trip pre+in and post+in on random trees", t07) {
    for (unsigned seed = 1; seed <= 50; ++seed) {
        BinaryTree t = BinaryTree::randomTree(1 + seed % 15, seed, 1, 200);
        auto pre = vals(t, t.preorder()), in = vals(t, t.inorder()), post = vals(t, t.postorder());
        BinaryTree a = BinaryTree::buildFromPreIn(pre, in);
        BinaryTree b = BinaryTree::buildFromPostIn(post, in);
        CHECK(a.isSameTree(t));
        CHECK(b.isSameTree(t));
        CHECK(Validator::checkStructure(a).ok);
        CHECK(Validator::checkStructure(b).ok);
    }
}

TEST("Reconstruction", "empty input and invalid input", t08) {
    BinaryTree e = BinaryTree::buildFromPreIn({}, {});
    CHECK(e.empty());
    CHECK_THROWS(BinaryTree::buildFromPreIn({1, 2}, {1}));
    CHECK_THROWS(BinaryTree::buildFromPreIn({1, 1}, {1, 1}));
    CHECK_THROWS(BinaryTree::buildFromPreIn({1, 2}, {1, 3}));
}

// ============================================================================
// BST
// ============================================================================
TEST("BST", "insert keeps ordering, search counts comparisons", t09) {
    BST t = BST::fromKeys({50, 30, 70, 20, 40, 60, 80});
    CHECK(Validator::checkBST(t).ok);
    CHECK(Validator::checkAugmentation(t).ok);
    CHECK_EQ(t.sortedKeys(), (List<int>{20, 30, 40, 50, 60, 70, 80}));
    t.comparisons = 0;
    CHECK(t.search(60) >= 0);
    CHECK_EQ(t.comparisons, 3);
    CHECK_EQ(t.search(65), -1);
}

TEST("BST", "delete leaf", t10) {
    BST t = BST::fromKeys({50, 30, 70, 20});
    CHECK_EQ(t.deleteCase(20), 1);
    CHECK(t.remove(20));
    CHECK_EQ(t.sortedKeys(), (List<int>{30, 50, 70}));
    CHECK(Validator::checkBST(t).ok && Validator::checkAugmentation(t).ok);
}

TEST("BST", "delete node with one left child", t11) {
    BST t = BST::fromKeys({50, 30, 70, 20});
    CHECK_EQ(t.deleteCase(30), 2);
    CHECK(t.remove(30));
    CHECK_EQ(t.root()->left->value, 20);
    CHECK(Validator::checkBST(t).ok && Validator::checkAugmentation(t).ok);
}

TEST("BST", "delete node with one right child", t12) {
    BST t = BST::fromKeys({50, 30, 70, 80});
    CHECK_EQ(t.deleteCase(70), 2);
    CHECK(t.remove(70));
    CHECK_EQ(t.root()->right->value, 80);
    CHECK(Validator::checkBST(t).ok && Validator::checkAugmentation(t).ok);
}

TEST("BST", "delete node with two children uses inorder successor", t13) {
    BST t = BST::fromKeys({50, 30, 70, 60, 80, 65});
    EventLog log;
    t.setLog(&log);
    CHECK_EQ(t.deleteCase(50), 3);
    int rootId = t.root()->id;
    CHECK(t.remove(50));
    CHECK_EQ(t.root()->id, rootId);          // node kept, value replaced
    CHECK_EQ(t.root()->value, 60);
    bool sawSwap = false;
    for (auto& e : log.events()) if (e.type == EventType::SWAP_VALUE) sawSwap = true;
    CHECK(sawSwap);
    CHECK(Validator::checkBST(t).ok && Validator::checkAugmentation(t).ok);
}

TEST("BST", "delete root repeatedly and delete missing key", t14) {
    BST t = BST::fromKeys(shuffled(30, 7));
    CHECK(!t.remove(1000));
    for (int i = 0; i < 30; ++i) {
        CHECK(t.remove(t.root()->value));
        CHECK(Validator::checkBST(t).ok);
        CHECK(Validator::checkAugmentation(t).ok);
    }
    CHECK(t.empty());
}

TEST("BST", "min, max, successor, predecessor, range, kth, lca", t15) {
    BST t = BST::fromKeys({50, 30, 70, 20, 40, 60, 80, 35});
    CHECK_EQ(t.find(t.findMin())->value, 20);
    CHECK_EQ(t.find(t.findMax())->value, 80);
    CHECK_EQ(t.find(t.successor(t.findKey(40)->id))->value, 50);
    CHECK_EQ(t.find(t.predecessor(t.findKey(35)->id))->value, 30);
    CHECK_EQ(t.successor(t.findKey(80)->id), -1);
    int visited = 0;
    auto r = t.rangeQuery(33, 62, &visited);
    CHECK_EQ(t.valuesOf(r), (List<int>{35, 40, 50, 60}));
    CHECK(visited < t.count());              // pruning skipped something
    for (int k = 1; k <= 8; ++k) CHECK_EQ(t.find(t.kthSmallest(k))->value, t.sortedKeys()[k - 1]);
    CHECK_EQ(t.find(t.lcaBST(20, 40))->value, 30);
    CHECK_EQ(t.find(t.lcaBST(35, 80))->value, 50);
}

TEST("BST", "sorted inserts degenerate to height n (Lazy Architect)", t16) {
    List<int> keys;
    for (int i = 1; i <= 50; ++i) keys.push_back(i);
    BST t = BST::fromKeys(keys);
    CHECK_EQ(t.height(), 50);
    CHECK(Validator::checkBST(t).ok);
}

// ============================================================================
// Duplicates
// ============================================================================
TEST("Duplicates", "rejected consistently by BST and AVL", t17) {
    BST b = BST::fromKeys({5, 3, 8});
    CHECK_EQ(b.insert(3), -1);
    CHECK_EQ(b.count(), 3);
    AVLTree a = AVLTree::fromKeys({5, 3, 8});
    CHECK_EQ(a.insert(8), -1);
    CHECK_EQ(a.count(), 3);
    EventLog log;
    a.setLog(&log);
    a.insert(5);
    CHECK(log.events().back().text.find("rejected") != std::string::npos);
}

// ============================================================================
// AVL rotations
// ============================================================================
static AVLTree avlWithLog(const List<int>& keys, EventLog& log) {
    AVLTree t;
    t.setLog(&log);
    for (int k : keys) t.insert(k);
    return t;
}

static List<std::string> rotationLabels(const EventLog& log) {
    List<std::string> out;
    for (auto& e : log.events()) if (e.type == EventType::ROTATE) out.push_back(e.text);
    return out;
}

TEST("AVL rotations", "LL case (single right rotation)", t18) {
    EventLog log;
    AVLTree t = avlWithLog({30, 20, 10}, log);
    CHECK_EQ(t.lastCase, std::string("LL"));
    CHECK_EQ(t.root()->value, 20);
    CHECK_EQ(rotationLabels(log).size(), (size_t)1);
    CHECK(Validator::checkAVL(t).ok);
}

TEST("AVL rotations", "RR case (single left rotation)", t19) {
    EventLog log;
    AVLTree t = avlWithLog({10, 20, 30}, log);
    CHECK_EQ(t.lastCase, std::string("RR"));
    CHECK_EQ(t.root()->value, 20);
    CHECK(Validator::checkAVL(t).ok);
}

TEST("AVL rotations", "LR case (left then right)", t20) {
    EventLog log;
    AVLTree t = avlWithLog({30, 10, 20}, log);
    CHECK_EQ(t.lastCase, std::string("LR"));
    CHECK_EQ(t.root()->value, 20);
    CHECK_EQ(rotationLabels(log).size(), (size_t)2);
    CHECK(Validator::checkAVL(t).ok);
}

TEST("AVL rotations", "RL case (right then left)", t21) {
    EventLog log;
    AVLTree t = avlWithLog({10, 30, 20}, log);
    CHECK_EQ(t.lastCase, std::string("RL"));
    CHECK_EQ(t.root()->value, 20);
    CHECK(Validator::checkAVL(t).ok);
}

TEST("AVL rotations", "delete with balance factor 0 on heavy child uses single rotation", t22) {
    //        20
    //       /  \ .
    //     10    30
    //    /  \ .
    //   5   15        delete 30 -> node 20 bf=+2, left child bf=0 -> LL
    AVLTree t = AVLTree::fromKeys({20, 10, 30, 5, 15});
    CHECK(t.remove(30));
    CHECK_EQ(t.lastCase, std::string("LL"));
    CHECK_EQ(t.root()->value, 10);
    CHECK(Validator::checkAVL(t).ok);
    AVLTree u = AVLTree::fromKeys({20, 10, 30, 25, 35});
    CHECK(u.remove(10));
    CHECK_EQ(u.lastCase, std::string("RR"));
    CHECK(Validator::checkAVL(u).ok);
}

TEST("AVL rotations", "deletion LR / RL cases", t23) {
    AVLTree t = AVLTree::fromKeys({20, 10, 30, 15});
    CHECK(t.remove(30));
    CHECK_EQ(t.lastCase, std::string("LR"));
    CHECK(Validator::checkAVL(t).ok);
    AVLTree u = AVLTree::fromKeys({20, 10, 30, 25});
    CHECK(u.remove(10));
    CHECK_EQ(u.lastCase, std::string("RL"));
    CHECK(Validator::checkAVL(u).ok);
}

TEST("AVL rotations", "random inserts/deletes keep every invariant", t24) {
    Rng rng(123);
    AVLTree t;
    List<int> present;
    for (int step = 0; step < 2000; ++step) {
        int k = (int)(rng() % 500);
        if (rng() % 3 == 0 && !present.empty()) {
            int idx = (int)(rng() % present.size());
            CHECK(t.remove(present[idx]));
            present.erase(present.begin() + idx);
        } else if (t.insert(k) >= 0) {
            present.push_back(k);
        }
        if (step % 50 == 0) {
            auto v = Validator::checkAVL(t);
            if (!v.ok) throw vt::Failure{v.summary()};
        }
    }
    CHECK(Validator::checkAVL(t).ok);
    CHECK(t.height() <= 1.45 * std::log2(t.count() + 2));
}

TEST("AVL rotations", "manual rotations and prediction", t25) {
    AVLTree t;
    t.autoBalance = false;
    for (int k : List<int>{10, 20, 30}) t.insert(k);
    CHECK(!t.isBalanced());
    CHECK_EQ(t.caseAt(t.root()->id), std::string("RR"));
    CHECK_EQ(AVLTree::fromKeys({10, 20}).predictInsert(30), std::string("RR"));
    CHECK_EQ(AVLTree::fromKeys({10, 20}).predictInsert(5), std::string("None"));
    CHECK(t.rotateLeftAt(t.root()->id));
    CHECK(t.isBalanced());
    CHECK(Validator::checkAVL(t).ok);
    CHECK(!t.rotateLeftAt(t.findKey(30)->id));   // no right child
}

// ============================================================================
// Order statistics
// ============================================================================
TEST("Order statistics", "kth and rank agree with a sorted array after every operation", t26) {
    Rng rng(99);
    AVLTree t;
    List<int> ref;
    for (int step = 0; step < 400; ++step) {
        int k = (int)(rng() % 300);
        bool del = rng() % 4 == 0 && !ref.empty();
        if (del) {
            int key = ref[rng() % ref.size()];
            t.remove(key);
            ref.erase(ref.begin() + indexOf(ref, key));
        } else if (t.insert(k) >= 0) {
            ref.insert(ref.begin() + lowerBound(ref, k), k);
        }
        for (int i = 1; i <= (int)ref.size(); i += 7) CHECK_EQ(t.find(t.kth(i))->value, ref[i - 1]);
        int probe = (int)(rng() % 300);
        int expectRank = (int)upperBound(ref, probe);
        CHECK_EQ(t.rank(probe), expectRank);
    }
    CHECK_EQ(t.kth(0), -1);
    CHECK_EQ(t.kth((int)ref.size() + 1), -1);
    CHECK_EQ(t.countInRange(50, 150),
             (int)(upperBound(ref, 150) - lowerBound(ref, 50)));
}

// ============================================================================
// Max Heap
// ============================================================================
static List<List<int>> heapInputs() {
    List<List<int>> v;
    v.push_back(List<int>());                                   // empty
    v.push_back(List<int>{7});                                  // one element
    v.push_back(List<int>{5, 5, 5, 5});                         // all duplicates
    v.push_back(List<int>{9, 7, 8, 3, 6, 2});                   // already a heap
    v.push_back(List<int>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10});      // sorted
    v.push_back(List<int>{10, 9, 8, 7, 6, 5, 4, 3, 2, 1});      // reverse-sorted
    v.push_back(List<int>{3, -1, -7, 4, 0, -2});                // negatives
    v.push_back(List<int>{2, 2, 1, 1, 3, 3, 2, 1});             // duplicate-heavy
    Rng rng(5);
    for (int t = 0; t < 30; ++t) {
        List<int> a;
        a.resize(rng() % 40);
        for (int& x : a) x = (int)(rng() % 50) - 10;
        v.push_back(a);
    }
    return v;
}

TEST("Heap property", "after build, insertion, extraction and heapify", t27) {
    for (auto& in : heapInputs()) {
        MaxHeap h;
        h.buildMaxHeap(in);
        CHECK(h.isMaxHeap());
        CHECK(Validator::checkHeap(h).ok);
        h.insert(25);
        CHECK(Validator::checkHeap(h).ok);
        if (!h.empty()) {
            h.extractMax();
            CHECK(Validator::checkHeap(h).ok);
        }
        // disturb then heapify
        MaxHeap g;
        g.load(in);
        g.heapify();
        CHECK(Validator::checkHeap(g).ok);
    }
}

TEST("Build Max Heap", "empty, one, duplicates, already-heap, reverse-sorted, random", t28) {
    for (auto& in : heapInputs()) {
        MaxHeap h;
        h.buildMaxHeap(in);
        CHECK(h.isMaxHeap());
        CHECK_EQ(h.heapSize(), (int)in.size());
        auto a = h.data(), b = in;
        sortAsc(a);
        sortAsc(b);
        CHECK_EQ(a, b);                      // same multiset
    }
    MaxHeap already;
    already.load({9, 7, 8, 3, 6, 2});
    already.buildMaxHeap();
    CHECK_EQ(already.swaps, 0);            // a valid heap needs no swaps
}

TEST("Build Max Heap", "bottom-up construction is linear (swaps <= n)", t29) {
    List<int> a;
    for (int i = 0; i < 10000; ++i) a.push_back(i);   // worst case: sorted ascending
    MaxHeap h;
    h.buildMaxHeap(a);
    CHECK(h.swaps <= 10000);
    CHECK(h.comparisons <= 2 * 10000);
}

TEST("Extract maximum", "returns the maximum, rest stays a valid heap", t30) {
    for (auto& in : heapInputs()) {
        if (in.empty()) continue;
        MaxHeap h;
        h.buildMaxHeap(in);
        List<int> sorted = in;
        sortDesc(sorted);
        for (size_t i = 0; i < in.size(); ++i) {
            CHECK_EQ(h.extractMax(), sorted[i]);
            CHECK(Validator::checkHeap(h).ok);
        }
        CHECK_THROWS(h.extractMax());
    }
}

TEST("Heap Sort", "matches trusted reference on all input classes", t31) {
    for (auto& in : heapInputs()) {
        MaxHeap h;
        auto out = h.heapSort(in);
        auto ref = in;
        sortAsc(ref);
        CHECK_EQ(out, ref);
        CHECK_EQ(h.heapSize(), 0);
        CHECK(h.isFullySorted());
    }
}

TEST("Heap Sort", "events: HEAP_SORT_COMPLETE and MARK_SORTED for each element", t32) {
    EventLog log;
    log.captureSnapshots = true;
    MaxHeap h;
    h.setLog(&log);
    h.heapSort({4, 9, 1, 7, 3});
    int marks = 0;
    for (auto& e : log.events()) {
        if (e.type == EventType::MARK_SORTED) ++marks;
        if (e.type == EventType::HEAP_SWAP) CHECK(!e.heapState.empty());
    }
    CHECK_EQ(marks, 5);
    CHECK(log.events().back().type == EventType::HEAP_SORT_COMPLETE);
}

// ============================================================================
// Serialisation / Validator
// ============================================================================
TEST("Serialisation", "tree preorder with null markers round trip", t33) {
    BST t = BST::fromKeys({50, 30, 70, 60});
    std::string s = Serializer::serializeValues(t.root());
    CHECK_EQ(s, std::string("50 30 # # 70 60 # # #"));
    int nid = 0;
    BST u;
    TreeNode* built = Serializer::deserializeValues(s, nid);
    u.adopt(built, nid);
    CHECK(u.isSameTree(t));
    CHECK(Validator::checkBST(u).ok && Validator::checkAugmentation(u).ok);
    int maxId;
    TreeNode* r = Serializer::deserializeIds(Serializer::serializeIds(t.root()), maxId);
    BinaryTree w;
    w.adopt(r, maxId + 1);
    CHECK(w.isSameTree(t));
    CHECK_THROWS(Serializer::deserializeValues("50 30 #", nid));
    CHECK_THROWS(Serializer::deserializeValues("50 # # 7", nid));
}

TEST("Serialisation", "heap array plus active size", t34) {
    std::string s = Serializer::serializeHeap({9, 5, 7, 10}, 3);
    List<int> a;
    int hs;
    CHECK(Serializer::deserializeHeap(s, a, hs));
    CHECK_EQ(a, (List<int>{9, 5, 7, 10}));
    CHECK_EQ(hs, 3);
    CHECK(!Serializer::deserializeHeap("3 5 1 2 3", a, hs));
}

TEST("Validator", "detects broken invariants", t35) {
    BST t = BST::fromKeys({50, 30, 70});
    t.root()->left->value = 90;                       // break ordering
    CHECK(!Validator::checkBST(t).ok);
    AVLTree a = AVLTree::fromKeys({1, 2, 3});
    a.root()->height = 7;                             // wrong stored height
    CHECK(!Validator::checkAVL(a).ok);
    BST p = BST::fromKeys({2, 1, 3});
    p.root()->left->parent = p.root()->right;         // wrong parent pointer
    CHECK(!Validator::checkStructure(p).ok);
    AVLTree u;
    u.autoBalance = false;
    for (int k : List<int>{1, 2, 3}) u.insert(k);
    CHECK(!Validator::checkAVL(u).ok);                // |bf| = 2
    MaxHeap h;
    h.load({1, 5, 3});
    CHECK(!Validator::checkHeap(h).ok);
}

TEST("Undo", "inverse events undo heap operations exactly (single operations and a whole sequence)", t36) {
    Rng rng(2024);
    for (int round = 0; round < 60; ++round) {
        int n = rng.range(0, 24);
        List<int> raw;
        for (int i = 0; i < n; ++i) raw.push_back(rng.range(-20, 60));
        EventLog log;
        log.enabled = true;
        MaxHeap h;
        h.setLog(&log);
        h.load(raw);
        List<int> start = h.data();
        int startSize = h.heapSize();
        for (int step = 0; step < 14; ++step) {
            List<int> before = h.data();
            int sizeBefore = h.heapSize();
            size_t mark = log.size();
            int op = rng.range(0, 3);
            if (op == 0) h.buildMaxHeap();
            else if (op == 1 && !h.empty()) h.extractMax();
            else if (op == 2) h.insert(rng.range(-20, 60));
            else if (!h.empty()) h.shrink();
            // undo just this operation's events on a copy and compare with the state before it
            List<Event> mine;
            for (size_t i = mark; i < log.size(); ++i) mine.push_back(log.events()[i]);
            MaxHeap copy = h;
            copy.setLog(nullptr);
            CHECK(copy.undoEvents(mine));
            CHECK_EQ((long long)copy.heapSize(), (long long)sizeBefore);
            CHECK(copy.data().size() == before.size());
            for (size_t i = 0; i < before.size() && i < copy.data().size(); ++i) CHECK_EQ((long long)copy.data()[i], (long long)before[i]);
        }
        // undo the whole recorded sequence on the live heap: back to the loaded array
        CHECK(h.undoEvents(log.events()));
        CHECK_EQ((long long)h.heapSize(), (long long)startSize);
        CHECK(h.data().size() == start.size());
        for (size_t i = 0; i < start.size() && i < h.data().size(); ++i) CHECK_EQ((long long)h.data()[i], (long long)start[i]);
    }
    MaxHeap wrong;                                                     // events that do not match the state are rejected
    wrong.load({1, 2, 3});
    List<Event> bad;
    bad.push_back(Event{EventType::HEAP_SWAP, 0, 1, 7, 8, "x"});
    CHECK(!wrong.undoEvents(bad));
}

// ---- registration (called from test_main.cpp) ----
void registerModelTests(vt::Runner& r) {
    r.add("Traversals", "empty tree gives empty lists", t01);
    r.add("Traversals", "single node", t02);
    r.add("Traversals", "sample tree orders", t03);
    r.add("Traversals", "recursive equals iterative (random, skewed, full)", t04);
    r.add("Traversals", "height, diameter, LCA, paths", t05);
    r.add("Traversals", "mirror and symmetry", t06);
    r.add("Reconstruction", "round trip pre+in and post+in on random trees", t07);
    r.add("Reconstruction", "empty input and invalid input", t08);
    r.add("BST", "insert keeps ordering, search counts comparisons", t09);
    r.add("BST", "delete leaf", t10);
    r.add("BST", "delete node with one left child", t11);
    r.add("BST", "delete node with one right child", t12);
    r.add("BST", "delete node with two children uses inorder successor", t13);
    r.add("BST", "delete root repeatedly and delete missing key", t14);
    r.add("BST", "min, max, successor, predecessor, range, kth, lca", t15);
    r.add("BST", "sorted inserts degenerate to height n (Lazy Architect)", t16);
    r.add("Duplicates", "rejected consistently by BST and AVL", t17);
    r.add("AVL rotations", "LL case (single right rotation)", t18);
    r.add("AVL rotations", "RR case (single left rotation)", t19);
    r.add("AVL rotations", "LR case (left then right)", t20);
    r.add("AVL rotations", "RL case (right then left)", t21);
    r.add("AVL rotations", "delete with balance factor 0 on heavy child uses single rotation", t22);
    r.add("AVL rotations", "deletion LR / RL cases", t23);
    r.add("AVL rotations", "random inserts/deletes keep every invariant", t24);
    r.add("AVL rotations", "manual rotations and prediction", t25);
    r.add("Order statistics", "kth and rank agree with a sorted array after every operation", t26);
    r.add("Heap property", "after build, insertion, extraction and heapify", t27);
    r.add("Build Max Heap", "empty, one, duplicates, already-heap, reverse-sorted, random", t28);
    r.add("Build Max Heap", "bottom-up construction is linear (swaps <= n)", t29);
    r.add("Extract maximum", "returns the maximum, rest stays a valid heap", t30);
    r.add("Heap Sort", "matches trusted reference on all input classes", t31);
    r.add("Heap Sort", "events: HEAP_SORT_COMPLETE and MARK_SORTED for each element", t32);
    r.add("Serialisation", "tree preorder with null markers round trip", t33);
    r.add("Serialisation", "heap array plus active size", t34);
    r.add("Validator", "detects broken invariants", t35);
    r.add("Undo", "inverse events undo heap operations exactly (single operations and a whole sequence)", t36);
}
