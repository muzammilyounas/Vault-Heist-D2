#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>

// ---------------------------------------------------------------------------
// Event model (Section 4.3). The data structures never draw anything: every
// operation appends Events to an EventLog and the GUI plays them back.
//
// Generic payload slots and their meaning per type:
//   VISIT              a = nodeId
//   COMPARE            a = nodeId, c = key searched, d = result (-1 '<', 0 '=', 1 '>')
//                      (heap version: a = indexA, b = indexB, text = "heap")
//   INSERT             a = nodeId, b = parentId (-1 root), c = side (0 left, 1 right, -1 root)
//   UNLINK             a = nodeId, b = parentId, c = side, text = "leaf"/"bypass"
//   SWAP_VALUE         a = nodeA, b = nodeB, c = oldA, d = oldB
//   SWAP_CHILDREN      a = nodeId (mirror operation)
//   ROTATE             a = pivotId, b = new subtree root id, text = LL/RR/LR/RL/L/R
//   UPDATE_HEIGHT      a = nodeId, c = old, d = new
//   UPDATE_SIZE        a = nodeId, c = old, d = new
//   BALANCE_ALERT      a = nodeId, c = balance factor
//   HIGHLIGHT_SUBTREE  a = nodeId, text = visited / skipped / result / successor
//   HEAP_BUILD         c = first internal index, heapState = array before build
//   HEAP_SWAP          a = indexA, b = indexB, c = old value at A, d = old value at B, text = reason
//   HEAPIFY_START/DONE a = startIndex, c = heapSize
//   EXTRACT_MAX        a = rootIndex, c = value, d = heapSize
//   MARK_SORTED        a = index, c = value
//   HEAP_SIZE_CHANGE   c = oldSize, d = newSize
//   HEAP_SORT_COMPLETE heapState = final array
//   DONE               text = summary
//
// Every event carries enough data to be undone (old values, old links are
// recoverable from the snapshot of the previous event).
// When captureSnapshots is on, tree events carry `snapshot` (preorder id:value
// serialisation AFTER the event) and heap events carry heapState/heapSize, so
// the GUI can replay/scrub/undo without touching the model.
// ---------------------------------------------------------------------------
// Event types as named integer constants (no enums: course rule).
struct EventType {
    static constexpr int VISIT = 0, COMPARE = 1, INSERT = 2, UNLINK = 3, SWAP_VALUE = 4, SWAP_CHILDREN = 5,
                         ROTATE = 6, UPDATE_HEIGHT = 7, UPDATE_SIZE = 8, BALANCE_ALERT = 9,
                         HIGHLIGHT_SUBTREE = 10, HEAP_BUILD = 11, HEAP_SWAP = 12, HEAPIFY_START = 13,
                         HEAPIFY_DONE = 14, EXTRACT_MAX = 15, MARK_SORTED = 16, HEAP_SIZE_CHANGE = 17,
                         HEAP_SORT_COMPLETE = 18, DONE = 19;
};

struct Event {
    int type = EventType::DONE;          // one of the EventType constants
    int a = -1, b = -1, c = 0, d = 0;
    std::string text;
    std::string snapshot;            // tree state after this event (optional)
    List<int> heapState;      // heap array after this event (optional)
    int heapSize = -1;               // active heap size after this event (optional)
};

const char* eventTypeName(int t);

class EventLog {
public:
    bool enabled = true;             // false => operations record nothing (benchmarks)
    bool captureSnapshots = false;   // GUI turns this on

    void add(const Event& e) { if (enabled) events_.push_back(e); }
    void clear() { events_.clear(); }
    const List<Event>& events() const { return events_; }
    List<Event>& events() { return events_; }
    size_t size() const { return events_.size(); }
    bool empty() const { return events_.empty(); }

    // Human-readable line for the Event Log panel.
    static std::string describe(const Event& e);
    // Events in reverse order (used to undo with inverse events).
    List<Event> reversed() const;

private:
    List<Event> events_;
};
