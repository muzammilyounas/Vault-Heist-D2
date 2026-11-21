#include "../core/Algo.h"
#include "../core/Box.h"
#include "MaxHeap.h"
#include <stdexcept>

void MaxHeap::emit(Event e) const {
    if (!logging()) return;
    if (log_->captureSnapshots) {
        e.heapState = a_;
        e.heapSize = heapSize_;
    }
    log_->add(e);
}

void MaxHeap::load(const List<int>& raw, int hs) {
    a_ = raw;
    heapSize_ = (hs < 0 || hs > (int)raw.size()) ? (int)raw.size() : hs;
}

bool MaxHeap::greater(int i, int j) {
    ++comparisons;
    if (logging()) emit({EventType::COMPARE, i, j, a_[i], a_[j], "heap"});
    return a_[i] > a_[j];
}

void MaxHeap::doSwap(int i, int j, const char* reason) {
    int vi = a_[i], vj = a_[j];
    a_[i] = vj;
    a_[j] = vi;
    ++swaps;
    if (logging()) emit({EventType::HEAP_SWAP, i, j, vi, vj, reason});
}

void MaxHeap::swapIndices(int i, int j, const std::string& reason) {
    if (i < 0 || j < 0 || i >= (int)a_.size() || j >= (int)a_.size()) return;
    int vi = a_[i], vj = a_[j];
    a_[i] = vj;
    a_[j] = vi;
    ++swaps;
    emit({EventType::HEAP_SWAP, i, j, vi, vj, reason});
}

// ----------------------------------------------------------------------------
// siftDown: move a[i] down, always swapping with the LARGER child, until it is
// >= both children. O(log n).
void MaxHeap::siftDown(int i, int n) {
    if (logging()) emit({EventType::HEAPIFY_START, i, -1, n, 0});
    int start = i;
    while (true) {
        int l = left(i), r = right(i), big = i;
        if (l < n && greater(l, big)) big = l;
        if (r < n && greater(r, big)) big = r;
        if (big == i) break;
        doSwap(i, big, "sift down");
        i = big;
    }
    if (logging()) emit({EventType::HEAPIFY_DONE, start, -1, n, 0});
}

// siftUp: move a[i] up while it is larger than its parent. O(log n).
void MaxHeap::siftUp(int i) {
    while (i > 0 && greater(i, parent(i))) {
        doSwap(i, parent(i), "sift up");
        i = parent(i);
    }
}

// Bottom-up construction: sift down every internal node from the last one
// (n/2 - 1) to the root. Total work is O(n) (sum of node heights).
void MaxHeap::buildMaxHeap() {
    int n = heapSize_;
    if (logging()) {
        Event e{EventType::HEAP_BUILD, 0, n, n / 2 - 1, 0};
        e.heapState = a_;            // array before construction (always stored)
        e.heapSize = heapSize_;
        log_->add(e);
    }
    for (int i = n / 2 - 1; i >= 0; --i) siftDown(i, n);
    if (logging()) emit({EventType::DONE, -1, -1, 0, 0, "max heap built"});
}

void MaxHeap::buildMaxHeap(const List<int>& arr) {
    a_ = arr;
    heapSize_ = (int)arr.size();
    buildMaxHeap();
}

int MaxHeap::peekMax() const {
    if (heapSize_ == 0) throw std::out_of_range("heap is empty");
    return a_[0];
}

int MaxHeap::extractMax() {
    if (heapSize_ == 0) throw std::out_of_range("heap is empty");
    int mx = a_[0];
    int last = heapSize_ - 1;
    if (logging()) emit({EventType::EXTRACT_MAX, 0, -1, mx, heapSize_});
    if (last != 0) doSwap(0, last, "root <-> last");
    --heapSize_;
    if (logging()) {
        emit({EventType::HEAP_SIZE_CHANGE, -1, -1, heapSize_ + 1, heapSize_});
        emit({EventType::MARK_SORTED, last, -1, mx, 0});
    }
    if (heapSize_ > 1) siftDown(0, heapSize_);
    return mx;
}

bool MaxHeap::shrink() {
    if (heapSize_ == 0) return false;
    --heapSize_;
    emit({EventType::HEAP_SIZE_CHANGE, -1, -1, heapSize_ + 1, heapSize_});
    emit({EventType::MARK_SORTED, heapSize_, -1, a_[heapSize_], 0});
    return true;
}

void MaxHeap::insert(int value) {
    std::string dropped;                                     // the sorted region that is dropped, remembered for undo
    if (heapSize_ < (int)a_.size()) {
        for (size_t i = (size_t)heapSize_; i < a_.size(); ++i) dropped += (i > (size_t)heapSize_ ? " " : "") + std::to_string(a_[i]);
        a_.resize(heapSize_);                                // a new PQ phase drops the sorted region
    }
    a_.push_back(value);
    ++heapSize_;
    if (logging()) emit({EventType::HEAP_SIZE_CHANGE, -1, -1, heapSize_ - 1, heapSize_, dropped});
    siftUp(heapSize_ - 1);
}

bool MaxHeap::undoEvents(const List<Event>& events) {
    for (size_t k = events.size(); k-- > 0;) {
        const Event& e = events[k];
        if (e.type == EventType::HEAP_SWAP) {
            if (e.a < 0 || e.b < 0 || e.a >= (int)a_.size() || e.b >= (int)a_.size()) return false;
            if (a_[(size_t)e.a] != e.d || a_[(size_t)e.b] != e.c) return false;      // the swap must be exactly what is in the array
            a_[(size_t)e.a] = e.c;
            a_[(size_t)e.b] = e.d;
        } else if (e.type == EventType::HEAP_SIZE_CHANGE) {
            int oldSize = e.c, newSize = e.d;
            if (heapSize_ != newSize) return false;
            if (newSize > oldSize) {                                                   // an insert: remove the appended element
                if ((int)a_.size() != newSize) return false;
                a_.pop_back();
                size_t i = 0;                                                          // restore the sorted region insert had dropped
                while (i < e.text.size()) {
                    while (i < e.text.size() && e.text[i] == ' ') ++i;
                    bool neg = i < e.text.size() && e.text[i] == '-';
                    if (neg) ++i;
                    int v = 0;
                    bool any = false;
                    while (i < e.text.size() && e.text[i] >= '0' && e.text[i] <= '9') { v = v * 10 + (e.text[i] - '0'); ++i; any = true; }
                    if (any) a_.push_back(neg ? -v : v);
                }
            }
            heapSize_ = oldSize;
        }
    }
    return true;
}

void MaxHeap::heapSortInPlace() {
    heapSize_ = (int)a_.size();
    buildMaxHeap();
    while (heapSize_ > 1) extractMax();
    if (heapSize_ == 1) {                       // the last element is trivially sorted
        --heapSize_;
        if (logging()) {
            emit({EventType::HEAP_SIZE_CHANGE, -1, -1, 1, 0});
            emit({EventType::MARK_SORTED, 0, -1, a_[0], 0});
        }
    }
    if (logging()) {
        Event e{EventType::HEAP_SORT_COMPLETE};
        e.heapState = a_;
        e.heapSize = 0;
        log_->add(e);
    }
}

List<int> MaxHeap::heapSort(const List<int>& arr) {
    a_ = arr;
    heapSortInPlace();
    return a_;
}

// ----------------------------------------------------------------------------
bool MaxHeap::isMaxHeapArray(const List<int>& a, int n) {
    for (int i = 1; i < n; ++i)
        if (a[i] > a[(i - 1) / 2]) return false;
    return true;
}

bool MaxHeap::sortedRegionValid() const {
    int n = (int)a_.size();
    for (int i = heapSize_ + 1; i < n; ++i)
        if (a_[i] < a_[i - 1]) return false;
    if (heapSize_ > 0 && heapSize_ < n) {
        // every heap value must be <= the smallest sorted value
        for (int i = 0; i < heapSize_; ++i)
            if (a_[i] > a_[heapSize_]) return false;
    }
    return true;
}

bool MaxHeap::isFullySorted() const {
    for (size_t i = 1; i < a_.size(); ++i)
        if (a_[i] < a_[i - 1]) return false;
    return true;
}

List<int> MaxHeap::violations() const {
    List<int> v;
    for (int i = 1; i < heapSize_; ++i)
        if (a_[i] > a_[parent(i)]) v.push_back(i);
    return v;
}
