#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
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
    explicit MaxHeap(const List<int>& raw) { load(raw); }

    void setLog(EventLog* log) { log_ = log; }
    EventLog* log() const { return log_; }

    const List<int>& data() const { return a_; }
    int heapSize() const { return heapSize_; }
    int arraySize() const { return (int)a_.size(); }
    bool empty() const { return heapSize_ == 0; }

    static int parent(int i) { return (i - 1) / 2; }
    static int left(int i) { return 2 * i + 1; }
    static int right(int i) { return 2 * i + 2; }

    // raw load: no heapify, heapSize = n (used for puzzles and save/load)
    void load(const List<int>& raw, int heapSize = -1);

    void buildMaxHeap(const List<int>& arr);   // bottom-up, O(n)
    void buildMaxHeap();                               // on current contents
    void siftDown(int i, int heapSize);
    void siftDown(int i) { siftDown(i, heapSize_); }
    void siftUp(int i);
    void heapify() { buildMaxHeap(); }                 // restore the whole active region
    int extractMax();                                  // throws std::out_of_range if empty
    int peekMax() const;
    void insert(int value);                            // drops any sorted region first
    List<int> heapSort(const List<int>& arr);  // returns ascending copy
    void heapSortInPlace();

    bool isMaxHeap() const { return isMaxHeapArray(a_, heapSize_); }
    static bool isMaxHeapArray(const List<int>& a, int n);
    bool sortedRegionValid() const;                    // ascending and >= every heap value
    bool isFullySorted() const;                        // heapSize <= 1 and ascending
    List<int> violations() const;               // child indices with child > parent

    // --- inverse-event undo (Section 4.4) ---------------------------------------------------------------------
    // Undoes the effect of the events one (or several) heap operations recorded, last event first: HEAP_SWAP is swapped back,
    // HEAP_SIZE_CHANGE restores the old size (and removes an inserted element, restoring a sorted region that insert dropped).
    // Needs the events of an EventLog that was enabled while the operations ran. Returns false (state possibly partly undone)
    // if the events do not match the current state. Loading a raw array (load / buildMaxHeap(arr)) is not an event.
    bool undoEvents(const List<Event>& events);

    // --- primitive player moves (Act 4) ------------------------------------
    // swap two indices with a HEAP_SWAP event; no validity checks here
    void swapIndices(int i, int j, const std::string& reason);
    // heapSize-- after the player moved the root to the end (emits MARK_SORTED)
    bool shrink();

private:
    List<int> a_;
    int heapSize_ = 0;
    EventLog* log_ = nullptr;

    void emit(Event e) const;
    bool logging() const { return log_ && log_->enabled; }
    void doSwap(int i, int j, const char* reason);
    bool greater(int i, int j);   // a[i] > a[j], counts + emits COMPARE
};
