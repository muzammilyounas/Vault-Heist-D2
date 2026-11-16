#pragma once
// ---------------------------------------------------------------------------
// TreeNode - the single node type shared by BinaryTree, BST and AVLTree.
//
//  * id      : unique, never re-used inside one tree. The GUI tracks nodes by id
//              across rotations and value swaps.
//  * value   : the room's treasure value. For BST / AVL this is the KEY.
//  * height  : HEIGHT CONVENTION = number of NODES on the longest downward path
//              (leaf = 1, empty = 0). Maintained by BST/AVL, recomputed on demand
//              for a general BinaryTree.
//  * size    : number of nodes in the subtree (leaf = 1). Used for the AVL
//              order-statistic augmentation (kth / rank).
//  * parent  : parent pointer (nullptr for the root). Checked by Validator.
// ---------------------------------------------------------------------------
struct TreeNode {
    int id;
    int value;
    TreeNode* left = nullptr;
    TreeNode* right = nullptr;
    TreeNode* parent = nullptr;
    int height = 1;
    int size = 1;

    TreeNode(int id_, int value_) : id(id_), value(value_) {}
    int key() const { return value; }          // BSTNode view: key == value
    bool isLeaf() const { return !left && !right; }
};

// helpers that treat nullptr as an empty subtree
inline int nodeHeight(const TreeNode* n) { return n ? n->height : 0; }
inline int nodeSize(const TreeNode* n) { return n ? n->size : 0; }
