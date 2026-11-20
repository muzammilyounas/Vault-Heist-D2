#include "../core/Algo.h"
#include "../core/Box.h"
#include "Serializer.h"
#include <sstream>
#include <stdexcept>

namespace Serializer {

List<std::string> split(const std::string& s) {
    List<std::string> out;
    std::istringstream in(s);
    std::string tok;
    while (in >> tok) out.push_back(tok);
    return out;
}

static void serVals(const TreeNode* n, std::string& out) {
    if (!out.empty()) out += ' ';
    if (!n) { out += '#'; return; }
    out += std::to_string(n->value);
    serVals(n->left, out);
    serVals(n->right, out);
}

static void serIds(const TreeNode* n, std::string& out) {
    if (!out.empty()) out += ' ';
    if (!n) { out += '#'; return; }
    out += std::to_string(n->id) + ":" + std::to_string(n->value);
    serIds(n->left, out);
    serIds(n->right, out);
}

std::string serializeValues(const TreeNode* root) { std::string s; serVals(root, s); return s; }
std::string serializeIds(const TreeNode* root) { std::string s; serIds(root, s); return s; }

static void freeAll(TreeNode* n) {
    if (!n) return;
    freeAll(n->left); freeAll(n->right); delete n;
}

static int toInt(const std::string& t) {
    size_t pos = 0;
    int v = std::stoi(t, &pos);
    if (pos != t.size()) throw std::invalid_argument("bad token: " + t);
    return v;
}

// Recursive descent over the token list. withIds selects the token format.
static TreeNode* build(const List<std::string>& tok, size_t& i, bool withIds, int& idCounter,
                       TreeNode* parent) {
    if (i >= tok.size()) throw std::invalid_argument("serialisation ended early");
    const std::string& t = tok[i++];
    if (t == "#") return nullptr;
    TreeNode* n;
    if (withIds) {
        size_t colon = t.find(':');
        if (colon == std::string::npos) throw std::invalid_argument("expected id:value, got " + t);
        int id = toInt(t.substr(0, colon));
        int v = toInt(t.substr(colon + 1));
        n = new TreeNode(id, v);
        if (id > idCounter) idCounter = id;
    } else {
        n = new TreeNode(idCounter++, toInt(t));
    }
    n->parent = parent;
    try {
        n->left = build(tok, i, withIds, idCounter, n);
        n->right = build(tok, i, withIds, idCounter, n);
    } catch (...) {
        freeAll(n);
        throw;
    }
    return n;
}

TreeNode* deserializeValues(const std::string& s, int& nextId) {
    auto tok = split(s);
    if (tok.empty()) return nullptr;
    size_t i = 0;
    TreeNode* r = build(tok, i, false, nextId, nullptr);
    if (i != tok.size()) { freeAll(r); throw std::invalid_argument("extra tokens after tree"); }
    return r;
}

TreeNode* deserializeIds(const std::string& s, int& maxId) {
    auto tok = split(s);
    maxId = -1;
    if (tok.empty()) return nullptr;
    size_t i = 0;
    TreeNode* r = build(tok, i, true, maxId, nullptr);
    if (i != tok.size()) { freeAll(r); throw std::invalid_argument("extra tokens after tree"); }
    return r;
}

std::string serializeHeap(const List<int>& arr, int heapSize) {
    std::string s = std::to_string(arr.size()) + " " + std::to_string(heapSize);
    for (int v : arr) s += " " + std::to_string(v);
    return s;
}

bool deserializeHeap(const std::string& s, List<int>& arr, int& heapSize) {
    auto tok = split(s);
    try {
        if (tok.size() < 2) return false;
        int n = toInt(tok[0]);
        int h = toInt(tok[1]);
        if (n < 0 || h < 0 || h > n || (int)tok.size() != n + 2) return false;
        List<int> a(n);
        for (int i = 0; i < n; ++i) a[i] = toInt(tok[i + 2]);
        arr = a;
        heapSize = h;
        return true;
    } catch (...) {
        return false;
    }
}

} // namespace Serializer
