#pragma once
#include <string>
#include <vector>
#include "EventLog.h"

// ---------------------------------------------------------------------------
// MaxHeap - array based, zero indexed (Act 4).
//   parent(i) = (i - 1) / 2, left(i) = 2i + 1, right(i) = 2i + 2
//
// The array is split in two regions:
//   [0, heapSize)        active heap  (max-heap property holds)
//   [heapSize, n)        sorted region (filled by extractMax, ascending)
// extractMax() swaps the root with the last ACTIVE element, shrinks the heap
// and sifts down, so the extracted maximum lands in the sorted region exactly
// as in Heap Sort.
// ---------------------------------------------------------------------------
class MaxHeap {
public:
    long long comparisons = 0;   // benchmark counters
    long long swaps = 0;

    MaxHeap() = default;
    explicit MaxHeap(const std::vector<int>& raw) { load(raw); }

    void setLog(EventLog* log) { log_ = log; }
    EventLog* log() const { return log_; }

    const std::vector<int>& data() const { return a_; }
    int heapSize() const { return heapSize_; }
    int arraySize() const { return (int)a_.size(); }
    bool empty() const { return heapSize_ == 0; }

    static int parent(int i) { return (i - 1) / 2; }
    static int left(int i) { return 2 * i + 1; }
    static int right(int i) { return 2 * i + 2; }

    // raw load: no heapify, heapSize = n (used for puzzles and save/load)
    void load(const std::vector<int>& raw, int heapSize = -1);

    void buildMaxHeap(const std::vector<int>& arr);   // bottom-up, O(n)
    void buildMaxHeap();                               // on current contents
    void siftDown(int i, int heapSize);
    void siftDown(int i) { siftDown(i, heapSize_); }
    void siftUp(int i);
    void heapify() { buildMaxHeap(); }                 // restore the whole active region
    int extractMax();                                  // throws std::out_of_range if empty
    int peekMax() const;
    void insert(int value);                            // drops any sorted region first
    std::vector<int> heapSort(const std::vector<int>& arr);  // returns ascending copy
    void heapSortInPlace();

    bool isMaxHeap() const { return isMaxHeapArray(a_, heapSize_); }
    static bool isMaxHeapArray(const std::vector<int>& a, int n);
    bool sortedRegionValid() const;                    // ascending and >= every heap value
    bool isFullySorted() const;                        // heapSize <= 1 and ascending
    std::vector<int> violations() const;               // child indices with child > parent

    // --- primitive player moves (Act 4) ------------------------------------
    // swap two indices with a HEAP_SWAP event; no validity checks here
    void swapIndices(int i, int j, const std::string& reason);
    // heapSize-- after the player moved the root to the end (emits MARK_SORTED)
    bool shrink();

private:
    std::vector<int> a_;
    int heapSize_ = 0;
    EventLog* log_ = nullptr;

    void emit(Event e) const;
    bool logging() const { return log_ && log_->enabled; }
    void doSwap(int i, int j, const char* reason);
    bool greater(int i, int j);   // a[i] > a[j], counts + emits COMPARE
};
