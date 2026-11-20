#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "BinaryTree.h"
#include "BST.h"
#include "AVLTree.h"
#include "MaxHeap.h"

// ---------------------------------------------------------------------------
// Validator (Section 5.6) - invariant checks run after every operation in debug
// mode, in every unit test, and before a loaded game starts.
// All checks are iterative so they also work on degenerate trees of 10,000+.
// ---------------------------------------------------------------------------
struct ValidationResult {
    bool ok = true;
    List<std::string> errors;
    void fail(const std::string& m) { ok = false; errors.push_back(m); }
    void merge(const ValidationResult& o) {
        if (!o.ok) ok = false;
        for (auto& e : o.errors) errors.push_back(e);
    }
    std::string summary() const;
};

namespace Validator {
    // parent pointers consistent, no cycles, no shared nodes, unique ids
    ValidationResult checkStructure(const BinaryTree& t);
    // strict BST ordering (left < node < right for whole subtrees) + structure
    ValidationResult checkBST(const BST& t);
    // stored height / size equal recomputed values
    ValidationResult checkAugmentation(const BinaryTree& t);
    // BST + augmentation + |bf| <= 1 everywhere
    ValidationResult checkAVL(const AVLTree& t);
    // heap property on the active region, sorted region consistent
    ValidationResult checkHeap(const MaxHeap& h);
}
