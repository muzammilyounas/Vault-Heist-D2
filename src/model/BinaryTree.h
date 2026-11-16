#pragma once
#include <string>
#include <vector>
#include "TreeNode.h"
#include "EventLog.h"

// ---------------------------------------------------------------------------
// BinaryTree - general (unordered) binary tree used by Act 1, and the base
// class of BST and AVLTree. Owns its nodes (deep copy on copy/assign).
//
// Conventions
//  * Traversals return lists of node IDS (use valuesOf() to map to values).
//  * height(): number of NODES on the longest root-to-leaf path (empty = 0).
//  * diameter(): number of EDGES on the longest path between any two nodes.
// ---------------------------------------------------------------------------
class BinaryTree {
public:
    BinaryTree() = default;
    virtual ~BinaryTree();
    BinaryTree(const BinaryTree& other);
    BinaryTree& operator=(const BinaryTree& other);
    BinaryTree(BinaryTree&& other) noexcept;
    BinaryTree& operator=(BinaryTree&& other) noexcept;

    // --- basic access ------------------------------------------------------
    TreeNode* root() const { return root_; }
    void setLog(EventLog* log) { log_ = log; }
    EventLog* log() const { return log_; }
    void clear();
    bool empty() const { return root_ == nullptr; }
    int count() const;                         // number of nodes, O(n)
    int nextId() const { return nextId_; }
    TreeNode* find(int id) const;              // by id, O(n)
    TreeNode* findByValue(int value) const;    // first match in preorder, O(n)
    std::vector<int> valuesOf(const std::vector<int>& ids) const;

    // --- manual construction (Act 1 / Sandbox) -----------------------------
    int addRoot(int value);                    // returns id (or -1 if a root exists)
    int addChild(int parentId, int side, int value);   // side 0=left 1=right; -1 if slot taken
    // Takes ownership of an already linked node structure.
    void adopt(TreeNode* root, int nextId);
    static BinaryTree randomTree(int n, unsigned seed, int minValue, int maxValue);

    // --- traversals --------------------------------------------------------
    std::vector<int> preorder() const;
    std::vector<int> inorder() const;
    std::vector<int> postorder() const;
    std::vector<int> levelOrder() const;
    std::vector<int> preorderIterative() const;
    std::vector<int> inorderIterative() const;
    std::vector<int> postorderIterative() const;
    std::vector<int> levelOrderRecursive() const;
    // Traversal by name ("preorder", "inorder", "postorder", "levelorder")
    std::vector<int> traversal(const std::string& name) const;

    // --- reconstruction (values must be distinct; throws invalid_argument) --
    static BinaryTree buildFromPreIn(const std::vector<int>& pre, const std::vector<int>& in);
    static BinaryTree buildFromPostIn(const std::vector<int>& post, const std::vector<int>& in);

    // --- measures ----------------------------------------------------------
    int height() const { return heightOf(root_); }
    static int heightOf(const TreeNode* n);
    int heightOfId(int id) const { return heightOf(find(id)); }
    int diameter() const;
    int depthOf(int id) const;                 // root depth = 0, -1 if missing

    // --- paths / LCA ---------------------------------------------------------
    int lca(int a, int b) const;               // ids; -1 if either is missing
    std::vector<int> pathTo(int id) const;     // root .. id (empty if missing)
    std::vector<int> pathBetween(int a, int b) const;  // a .. lca .. b

    // --- mirror / comparison --------------------------------------------------
    void mirror();                             // emits SWAP_CHILDREN bottom-up
    bool swapChildren(int id);                 // single node
    bool isSameTree(const BinaryTree& other) const;  // structure and values
    static bool sameTree(const TreeNode* a, const TreeNode* b);
    bool isSymmetric() const;
    bool isMirrorOf(const BinaryTree& other) const;

    // Recompute stored height/size for every node (after loading / manual edits)
    void recomputeAugmentation();

protected:
    TreeNode* root_ = nullptr;
    int nextId_ = 0;
    EventLog* log_ = nullptr;

    TreeNode* newNode(int value) { return new TreeNode(nextId_++, value); }
    void emit(Event e) const;                  // attaches snapshot if requested
    bool logging() const { return log_ && log_->enabled; }
    static void destroy(TreeNode* n);
    static TreeNode* cloneRec(const TreeNode* n, TreeNode* parent);
    static void recomputeRec(TreeNode* n);
};
