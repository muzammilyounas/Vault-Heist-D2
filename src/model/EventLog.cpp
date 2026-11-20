#include "../core/Algo.h"
#include "../core/Box.h"
#include "EventLog.h"

const char* eventTypeName(int t) {
    switch (t) {
        case EventType::VISIT: return "VISIT";
        case EventType::COMPARE: return "COMPARE";
        case EventType::INSERT: return "INSERT";
        case EventType::UNLINK: return "UNLINK";
        case EventType::SWAP_VALUE: return "SWAP_VALUE";
        case EventType::SWAP_CHILDREN: return "SWAP_CHILDREN";
        case EventType::ROTATE: return "ROTATE";
        case EventType::UPDATE_HEIGHT: return "UPDATE_HEIGHT";
        case EventType::UPDATE_SIZE: return "UPDATE_SIZE";
        case EventType::BALANCE_ALERT: return "BALANCE_ALERT";
        case EventType::HIGHLIGHT_SUBTREE: return "HIGHLIGHT_SUBTREE";
        case EventType::HEAP_BUILD: return "HEAP_BUILD";
        case EventType::HEAP_SWAP: return "HEAP_SWAP";
        case EventType::HEAPIFY_START: return "HEAPIFY_START";
        case EventType::HEAPIFY_DONE: return "HEAPIFY_DONE";
        case EventType::EXTRACT_MAX: return "EXTRACT_MAX";
        case EventType::MARK_SORTED: return "MARK_SORTED";
        case EventType::HEAP_SIZE_CHANGE: return "HEAP_SIZE_CHANGE";
        case EventType::HEAP_SORT_COMPLETE: return "HEAP_SORT_COMPLETE";
        case EventType::DONE: return "DONE";
    }
    return "?";
}

static std::string side(int s) { return s == 0 ? "left" : (s == 1 ? "right" : "root"); }

std::string EventLog::describe(const Event& e) {
    std::string n = eventTypeName(e.type);
    std::string s;
    switch (e.type) {
        case EventType::VISIT: s = "visit room #" + std::to_string(e.a); break;
        case EventType::COMPARE:
            if (e.text == "heap")
                s = "compare [" + std::to_string(e.a) + "] with [" + std::to_string(e.b) + "]";
            else
                s = "compare key " + std::to_string(e.c) + (e.d < 0 ? " < " : e.d > 0 ? " > " : " = ") +
                    "room #" + std::to_string(e.a);
            break;
        case EventType::INSERT:
            s = "insert room #" + std::to_string(e.a) + " as " + side(e.c) +
                (e.b >= 0 ? " child of #" + std::to_string(e.b) : "");
            break;
        case EventType::UNLINK: s = "unlink room #" + std::to_string(e.a) + " (" + e.text + ")"; break;
        case EventType::SWAP_VALUE:
            s = "swap values " + std::to_string(e.c) + " <-> " + std::to_string(e.d); break;
        case EventType::SWAP_CHILDREN: s = "swap children of room #" + std::to_string(e.a); break;
        case EventType::ROTATE: s = e.text + " rotation at room #" + std::to_string(e.a); break;
        case EventType::UPDATE_HEIGHT:
            s = "height of #" + std::to_string(e.a) + ": " + std::to_string(e.c) + " -> " + std::to_string(e.d); break;
        case EventType::UPDATE_SIZE:
            s = "size of #" + std::to_string(e.a) + ": " + std::to_string(e.c) + " -> " + std::to_string(e.d); break;
        case EventType::BALANCE_ALERT:
            s = "room #" + std::to_string(e.a) + " unbalanced (bf " + std::to_string(e.c) + ")"; break;
        case EventType::HIGHLIGHT_SUBTREE: s = e.text + " subtree at #" + std::to_string(e.a); break;
        case EventType::HEAP_BUILD: s = "build max heap (start at index " + std::to_string(e.c) + ")"; break;
        case EventType::HEAP_SWAP:
            s = "swap [" + std::to_string(e.a) + "]=" + std::to_string(e.c) + " with [" + std::to_string(e.b) +
                "]=" + std::to_string(e.d) + (e.text.empty() ? "" : " (" + e.text + ")");
            break;
        case EventType::HEAPIFY_START:
            s = "heapify from index " + std::to_string(e.a) + ", heap size " + std::to_string(e.c); break;
        case EventType::HEAPIFY_DONE: s = "heap property restored at index " + std::to_string(e.a); break;
        case EventType::EXTRACT_MAX: s = "extract max " + std::to_string(e.c); break;
        case EventType::MARK_SORTED:
            s = "value " + std::to_string(e.c) + " placed in sorted region at [" + std::to_string(e.a) + "]"; break;
        case EventType::HEAP_SIZE_CHANGE:
            s = "heap size " + std::to_string(e.c) + " -> " + std::to_string(e.d); break;
        case EventType::HEAP_SORT_COMPLETE: s = "heap sort complete - vault unlocked"; break;
        case EventType::DONE: s = e.text; break;
    }
    return n + ": " + s;
}

List<Event> EventLog::reversed() const {
    List<Event> r;
    for (size_t i = events_.size(); i-- > 0;) r.push_back(events_[i]);
    return r;
}
