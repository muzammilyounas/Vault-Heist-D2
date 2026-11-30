#pragma once
#include "Box.h"
#include "List.h"

// ---------------------------------------------------------------------------
// Data structures needed by the graph algorithms, written from scratch (no STL):
//   Queue<T>    FIFO circular buffer   - push / pop are O(1) amortised   (BFS, Kahn, Edmonds-Karp)
//   Stack<T>    LIFO on top of List    - push / pop are O(1) amortised   (DFS)
//   MinHeap<T>  binary min-heap        - push / pop are O(log n)         (Dijkstra, Prim)
//   UnionFind   disjoint sets with path compression + union by rank      (Kruskal)
// T must be default-constructible and assignable; MinHeap<T> also needs operator<.
// ---------------------------------------------------------------------------
template <class T>
class Queue {
public:
    bool empty() const { return count_ == 0; }
    size_t size() const { return count_; }
    void push(const T& v) {
        if (count_ == buf_.size()) grow();
        buf_[(head_ + count_) % buf_.size()] = v;
        ++count_;
    }
    T pop() {
        T v = buf_[head_];
        head_ = (head_ + 1) % buf_.size();
        --count_;
        return v;
    }
    const T& front() const { return buf_[head_]; }
    const T& at(size_t i) const { return buf_[(head_ + i) % buf_.size()]; }   // i-th element counted from the front
    void clear() { head_ = 0; count_ = 0; }

private:
    List<T> buf_;
    size_t head_ = 0, count_ = 0;
    void grow() {
        List<T> nb;
        nb.resize(buf_.size() ? buf_.size() * 2 : 8);
        for (size_t i = 0; i < count_; ++i) nb[i] = at(i);
        buf_ = static_cast<List<T>&&>(nb);
        head_ = 0;
    }
};

template <class T>
class Stack {
public:
    bool empty() const { return items_.empty(); }
    size_t size() const { return items_.size(); }
    void push(const T& v) { items_.push_back(v); }
    T pop() { T v = items_.back(); items_.pop_back(); return v; }
    T& top() { return items_.back(); }
    const T& top() const { return items_.back(); }
    const T& at(size_t i) const { return items_[i]; }     // i = 0 is the bottom
    void clear() { items_.clear(); }

private:
    List<T> items_;
};

template <class T>
class MinHeap {
public:
    bool empty() const { return a_.empty(); }
    size_t size() const { return a_.size(); }
    const T& top() const { return a_[0]; }
    const T& at(size_t i) const { return a_[i]; }          // heap array order (for display only)
    void push(const T& v) {
        a_.push_back(v);
        size_t i = a_.size() - 1;
        while (i > 0) {
            size_t p = (i - 1) / 2;
            if (!(a_[i] < a_[p])) break;
            swapItems(i, p);
            i = p;
        }
    }
    T pop() {
        T best = a_[0];
        size_t last = a_.size() - 1;
        a_[0] = a_[last];
        a_.pop_back();
        size_t n = a_.size(), i = 0;
        while (true) {
            size_t l = 2 * i + 1, r = l + 1, m = i;
            if (l < n && a_[l] < a_[m]) m = l;
            if (r < n && a_[r] < a_[m]) m = r;
            if (m == i) break;
            swapItems(i, m);
            i = m;
        }
        return best;
    }
    void clear() { a_.clear(); }

private:
    List<T> a_;
    void swapItems(size_t i, size_t j) { T t = a_[i]; a_[i] = a_[j]; a_[j] = t; }
};

class UnionFind {
public:
    explicit UnionFind(int n = 0) { reset(n); }
    void reset(int n) {
        parent_.resize(n);
        rank_.assign(n, 0);
        for (int i = 0; i < n; ++i) parent_[i] = i;
        sets_ = n;
    }
    int find(int x) {
        while (parent_[x] != x) {            // path compression (iterative)
            parent_[x] = parent_[parent_[x]];
            x = parent_[x];
        }
        return x;
    }
    int findConst(int x) const {              // no compression: used by the GUI to show the sets
        while (parent_[x] != x) x = parent_[x];
        return x;
    }
    // true if a and b were in different sets (and are merged now)
    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (rank_[a] < rank_[b]) { int t = a; a = b; b = t; }
        parent_[b] = a;
        if (rank_[a] == rank_[b]) ++rank_[a];
        --sets_;
        return true;
    }
    bool same(int a, int b) { return find(a) == find(b); }
    int sets() const { return sets_; }
    int size() const { return (int)parent_.size(); }

private:
    List<int> parent_, rank_;
    int sets_ = 0;
};
