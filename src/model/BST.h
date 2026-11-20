#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include "BinaryTree.h"

// ---------------------------------------------------------------------------
// BST - binary search tree (Act 2). Smaller keys left, larger keys right,
// duplicates rejected. Node::value is the key. Height and size are kept up to
// date along the modified path (O(h) per update) so Act 3 can build on it.
// ---------------------------------------------------------------------------
class BST : public BinaryTree {
public:
    long long comparisons = 0;      // benchmark counter (key comparisons)

    static BST fromKeys(const List<int>& keys, EventLog* log = nullptr);

    // returns id of the new node, or -1 if the key is a duplicate
    virtual int insert(int key);
    // returns id of the node holding key, or -1. Emits one COMPARE per room.
    int search(int key);
    // true if the key existed. Three cases: leaf / one child / two children.
    virtual bool remove(int key);
    // which delete case applies: 0 = missing, 1 = leaf, 2 = one child, 3 = two children
    int deleteCase(int key) const;

    int findMin() const;                        // ids, -1 if empty
    int findMax() const;
    int successor(int id) const;                // inorder successor via parent pointers
    int predecessor(int id) const;
    // in-range ids (inorder). visitedOut (optional) receives the number of rooms
    // actually visited thanks to pruning. Emits VISIT and HIGHLIGHT_SUBTREE(skipped).
    List<int> rangeQuery(int lo, int hi, int* visitedOut = nullptr);
    int kthSmallest(int k);                     // plain O(n) inorder counter, id or -1
    int lcaBST(int keyA, int keyB) const;       // uses ordering, id or -1
    List<int> searchPath(int key) const; // ids compared while searching key
    TreeNode* findKey(int key) const;           // O(h), no events
    List<int> sortedKeys() const;        // inorder keys

protected:
    // Called after a structural change, starting at the lowest affected node.
    // BST: refresh height/size up to the root. AVL: also rebalance.
    virtual void fixUpFrom(TreeNode* n);
    // Recompute height/size of n from its children; emits UPDATE_* if changed.
    void updateNode(TreeNode* n);
    void replaceChild(TreeNode* parent, TreeNode* oldChild, TreeNode* newChild);
    // physically removes a node with at most one child; returns its parent
    TreeNode* spliceOut(TreeNode* n);
    void rangeRec(TreeNode* n, int lo, int hi, List<int>& out, int& visited);
};
