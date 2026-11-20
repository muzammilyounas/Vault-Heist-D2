#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "TreeNode.h"

// ---------------------------------------------------------------------------
// Serialisation (Section 8)
//  Trees  : preorder with '#' null markers, e.g. "50 30 # # 70 60 # # #"
//  Ids    : same, but each token is "id:value" (used for GUI snapshots & saves
//           where node identity must survive, e.g. "3:50 1:30 # # #")
//  Heaps  : "<arraySize> <heapSize> v0 v1 ... vn-1"
// ---------------------------------------------------------------------------
namespace Serializer {
    std::string serializeValues(const TreeNode* root);
    std::string serializeIds(const TreeNode* root);

    // Builds new nodes. Ids are assigned in preorder starting at nextId
    // (nextId is advanced). Throws std::invalid_argument on malformed input.
    TreeNode* deserializeValues(const std::string& s, int& nextId);
    // Keeps the stored ids. maxId receives the largest id seen (-1 if empty).
    TreeNode* deserializeIds(const std::string& s, int& maxId);

    std::string serializeHeap(const List<int>& arr, int heapSize);
    // Returns false on malformed input.
    bool deserializeHeap(const std::string& s, List<int>& arr, int& heapSize);

    List<std::string> split(const std::string& s);
    std::string restAfter(const std::string& s, int skipTokens);   // the text after the first tokens
    bool toInt(const std::string& token, int& out);                // false if not a whole integer
    bool toDouble(const std::string& token, double& out);
}
