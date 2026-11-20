#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include "BST.h"

// ---------------------------------------------------------------------------
// AVLTree - self-balancing BST with order-statistic augmentation (Act 3).
//   balanceFactor(n) = height(left) - height(right), must stay in {-1, 0, 1}
//   size(n)          = 1 + size(left) + size(right)   (used by kth / rank)
//
// autoBalance = false turns the tree into a plain BST that still maintains
// heights and sizes. Acts 3.1-3.3 and Endless mode use this so the PLAYER
// has to perform the rotations (rotateLeftAt / rotateRightAt).
// ---------------------------------------------------------------------------
class AVLTree : public BST {
public:
    bool autoBalance = true;
    long long rotations = 0;     // primitive rotations performed (benchmark)
    long long rebalances = 0;    // LL/RR/LR/RL cases fixed (benchmark)
    std::string lastCase = "None";  // first rebalance case seen in the last insert/remove

    static AVLTree fromKeys(const List<int>& keys, bool autoBalance = true, EventLog* log = nullptr);

    int insert(int key) override;
    bool remove(int key) override;

    // Manual primitive rotations around node id. Ancestors' height/size are
    // refreshed afterwards (no automatic rebalancing). Return false if the
    // rotation is impossible (missing node or missing child).
    bool rotateLeftAt(int id, const std::string& label = "L");
    bool rotateRightAt(int id, const std::string& label = "R");

    int balanceFactor(int id) const;
    static int bf(const TreeNode* n) { return n ? nodeHeight(n->left) - nodeHeight(n->right) : 0; }
    // Which case would repair node id: "LL", "RR", "LR", "RL", or "" if balanced.
    std::string caseAt(int id) const;
    // Lowest unbalanced node (the one a rebalancing pass would fix first), -1 if none.
    int lowestUnbalanced() const;
    List<int> unbalancedNodes() const;
    bool isBalanced() const;
    // Rotation case the next insert of key would trigger ("None" if none).
    std::string predictInsert(int key) const;

    // order statistics, O(log n)
    int kth(int k) const;                       // id of k-th smallest (1-based), -1
    List<int> kthPath(int k) const;      // rooms visited by kth
    int rank(int key) const;                    // number of keys <= key
    int countInRange(int lo, int hi) const { return lo > hi ? 0 : rank(hi) - rank(lo - 1); }

protected:
    void fixUpFrom(TreeNode* n) override;
    TreeNode* rotateLeft(TreeNode* x, const std::string& label);
    TreeNode* rotateRight(TreeNode* y, const std::string& label);
    TreeNode* rebalance(TreeNode* n);   // returns the new subtree root
};
