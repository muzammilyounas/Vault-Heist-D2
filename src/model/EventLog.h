#pragma once
#include <string>
#include <vector>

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
enum class EventType {
    VISIT, COMPARE, INSERT, UNLINK, SWAP_VALUE, SWAP_CHILDREN, ROTATE,
    UPDATE_HEIGHT, UPDATE_SIZE, BALANCE_ALERT, HIGHLIGHT_SUBTREE,
    HEAP_BUILD, HEAP_SWAP, HEAPIFY_START, HEAPIFY_DONE, EXTRACT_MAX,
    MARK_SORTED, HEAP_SIZE_CHANGE, HEAP_SORT_COMPLETE, DONE
};

struct Event {
    EventType type = EventType::DONE;
    int a = -1, b = -1, c = 0, d = 0;
    std::string text;
    std::string snapshot;            // tree state after this event (optional)
    std::vector<int> heapState;      // heap array after this event (optional)
    int heapSize = -1;               // active heap size after this event (optional)
};

const char* eventTypeName(EventType t);

class EventLog {
public:
    bool enabled = true;             // false => operations record nothing (benchmarks)
    bool captureSnapshots = false;   // GUI turns this on

    void add(const Event& e) { if (enabled) events_.push_back(e); }
    void clear() { events_.clear(); }
    const std::vector<Event>& events() const { return events_; }
    std::vector<Event>& events() { return events_; }
    size_t size() const { return events_.size(); }
    bool empty() const { return events_.empty(); }

    // Human-readable line for the Event Log panel.
    static std::string describe(const Event& e);
    // Events in reverse order (used to undo with inverse events).
    std::vector<Event> reversed() const;

private:
    std::vector<Event> events_;
};
