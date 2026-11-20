#pragma once
#include "List.h"

// ---------------------------------------------------------------------------
// Small helpers written from scratch (replacements for <algorithm> / <random>).
// ---------------------------------------------------------------------------

template <class T> T maxOf(T a, T b) { return a < b ? b : a; }
template <class T> T minOf(T a, T b) { return b < a ? b : a; }
template <class T> void swapVals(T& a, T& b) {
    T t = static_cast<T&&>(a);
    a = static_cast<T&&>(b);
    b = static_cast<T&&>(t);
}

// largest / smallest element of a non-empty list
template <class T> T maxElement(const List<T>& v) {
    T m = v[0];
    for (size_t i = 1; i < v.size(); ++i) if (m < v[i]) m = v[i];
    return m;
}
template <class T> T minElement(const List<T>& v) {
    T m = v[0];
    for (size_t i = 1; i < v.size(); ++i) if (v[i] < m) m = v[i];
    return m;
}

// index of the first element equal to x, or -1
template <class T> int indexOf(const List<T>& v, const T& x) {
    for (size_t i = 0; i < v.size(); ++i) if (v[i] == x) return (int)i;
    return -1;
}
template <class T> int countOf(const List<T>& v, const T& x) {
    int c = 0;
    for (size_t i = 0; i < v.size(); ++i) if (v[i] == x) ++c;
    return c;
}
template <class T> void reverseList(List<T>& v) {
    for (size_t i = 0, j = v.size(); i + 1 < j; ++i, --j) swapVals(v[i], v[j - 1]);
}
template <class T> bool isSortedAsc(const List<T>& v) {
    for (size_t i = 1; i < v.size(); ++i) if (v[i] < v[i - 1]) return false;
    return true;
}

// stable merge sort, ascending, O(n log n)
template <class T>
void mergeSortRange(List<T>& a, List<T>& tmp, size_t lo, size_t hi) {
    if (hi - lo < 2) return;
    size_t mid = lo + (hi - lo) / 2;
    mergeSortRange(a, tmp, lo, mid);
    mergeSortRange(a, tmp, mid, hi);
    size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) tmp[k++] = (a[j] < a[i]) ? a[j++] : a[i++];
    while (i < mid) tmp[k++] = a[i++];
    while (j < hi) tmp[k++] = a[j++];
    for (size_t t = lo; t < hi; ++t) a[t] = tmp[t];
}
template <class T> void sortAsc(List<T>& a) {
    List<T> tmp;
    tmp.resize(a.size());
    mergeSortRange(a, tmp, 0, a.size());
}
template <class T> void sortDesc(List<T>& a) {
    sortAsc(a);
    reverseList(a);
}

// number of elements < x / <= x in a sorted list (binary search)
template <class T> size_t lowerBound(const List<T>& v, const T& x) {
    size_t lo = 0, hi = v.size();
    while (lo < hi) {
        size_t m = (lo + hi) / 2;
        if (v[m] < x) lo = m + 1; else hi = m;
    }
    return lo;
}
template <class T> size_t upperBound(const List<T>& v, const T& x) {
    size_t lo = 0, hi = v.size();
    while (lo < hi) {
        size_t m = (lo + hi) / 2;
        if (x < v[m]) hi = m; else lo = m + 1;
    }
    return lo;
}

// ---------------------------------------------------------------------------
// Rng - deterministic pseudo-random generator (xorshift64*), seeded per level
// so every vault is reproducible.  rng() returns a 32-bit unsigned value.
// ---------------------------------------------------------------------------
class Rng {
public:
    explicit Rng(unsigned long long seed = 1) { reseed(seed); }
    void reseed(unsigned long long seed) {
        state_ = seed * 0x9E3779B97F4A7C15ULL + 0x632BE59BD9B4E019ULL;
        if (state_ == 0) state_ = 0x2545F4914F6CDD1DULL;
        for (int i = 0; i < 4; ++i) next64();          // mix the seed
    }
    unsigned operator()() { return (unsigned)(next64() >> 32); }
    // uniform integer in [lo, hi]
    int range(int lo, int hi) { return lo + (int)((*this)() % (unsigned)(hi - lo + 1)); }

private:
    unsigned long long state_;
    unsigned long long next64() {
        state_ ^= state_ >> 12;
        state_ ^= state_ << 25;
        state_ ^= state_ >> 27;
        return state_ * 0x2545F4914F6CDD1DULL;
    }
};

// Fisher-Yates shuffle
template <class T> void shuffleList(List<T>& v, Rng& rng) {
    for (size_t i = v.size(); i > 1; --i) {
        size_t j = rng() % i;
        swapVals(v[i - 1], v[j]);
    }
}

// ---------------------------------------------------------------------------
// IntMap - hash table int -> int with open addressing (linear probing).
// Used by tree reconstruction to find a value's inorder index in O(1) average.
// ---------------------------------------------------------------------------
class IntMap {
public:
    explicit IntMap(size_t expected = 8) {
        size_t cap = 16;
        while (cap < expected * 2) cap *= 2;
        keys_.resize(cap, 0);
        vals_.resize(cap, 0);
        used_.resize(cap, 0);
    }
    bool contains(int key) const { return slotOf(key) >= 0; }
    int get(int key) const { int s = slotOf(key); return s >= 0 ? vals_[s] : -1; }
    void put(int key, int value) {
        if ((count_ + 1) * 2 > keys_.size()) rehash(keys_.size() * 2);
        size_t i = hash(key) & (keys_.size() - 1);
        while (used_[i] && keys_[i] != key) i = (i + 1) & (keys_.size() - 1);
        if (!used_[i]) { used_[i] = 1; keys_[i] = key; ++count_; }
        vals_[i] = value;
    }
    size_t size() const { return count_; }

private:
    List<int> keys_, vals_;
    List<char> used_;
    size_t count_ = 0;
    static size_t hash(int k) {
        unsigned long long x = (unsigned long long)(long long)k * 0x9E3779B97F4A7C15ULL;
        return (size_t)(x >> 17);
    }
    int slotOf(int key) const {
        size_t i = hash(key) & (keys_.size() - 1);
        while (used_[i]) {
            if (keys_[i] == key) return (int)i;
            i = (i + 1) & (keys_.size() - 1);
        }
        return -1;
    }
    void rehash(size_t cap) {
        List<int> k = keys_, v = vals_;
        List<char> u = used_;
        keys_.assign(cap, 0);
        vals_.assign(cap, 0);
        used_.assign(cap, 0);
        count_ = 0;
        for (size_t i = 0; i < k.size(); ++i) if (u[i]) put(k[i], v[i]);
    }
};
