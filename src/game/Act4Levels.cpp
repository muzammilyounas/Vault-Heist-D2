// Act 4 - The Heap Fortress (Max Heap & Heap Sort)
#include "../core/Algo.h"
#include "../core/Box.h"
#include "LevelTypes.h"
#include "../model/Validator.h"

namespace {

List<int> makeInput(const LevelDef& d) {
    int n = d.params.getInt("size", 9);
    std::string kind = d.params.getString("input", "random");
    List<int> a;
    if (d.params.has("array")) return d.params["array"].asIntList();
    Rng rng(d.seed);
    if (kind == "dups") {
        for (int i = 0; i < n; ++i) a.push_back(10 * (1 + (int)(rng() % 4)));
    } else {
        List<int> p = seededPermutation(1, 99, d.seed);
        p.resize(n);
        a = p;
        if (kind == "sorted") sortAsc(a);
        if (kind == "reverse") sortDesc(a);
    }
    return a;
}

class HeapLevel : public LevelImpl<HeapLevel> {
    MaxHeap h;
    std::string mode;          // build | repair | extract | race | boss
    int sel = -1;
    int extracted = 0, extractTarget = 0;
    int repairRound = 0, repairRounds = 0;
    double tick = 0, tickAcc = 0;
    bool completeFired = false;

    // the next swap a perfect player makes: highest-index parent that violates
    // the heap property, with its larger child (= bottom-up siftDown / siftUp)
    bool nextSwap(int& p, int& c) const {
        const auto& a = h.data();
        int n = h.heapSize();
        for (int i = n / 2 - 1; i >= 0; --i) {
            int l = 2 * i + 1, r = l + 1, big = l;
            if (r < n && a[r] > a[l]) big = r;
            if (a[big] > a[i]) { p = i; c = big; return true; }
        }
        return false;
    }
    bool needsExtract() const {
        return (mode == "extract" && extracted < extractTarget) ||
               ((mode == "race" || mode == "boss") && h.heapSize() > 0);
    }
    void disturb() {
        // round 0: raise a deep value (needs sift-up); round 1: sink the root (needs sift-down)
        List<int> a = h.data();
        int n = (int)a.size();
        if (repairRound % 2 == 0) a[n - 1] = maxElement(a) + 3;
        else a[0] = minElement(a) - 3;
        h.load(a);
        addEvent(EventType::DONE, -1, -1, 0, 0, "the security lock was tampered with!");
    }

public:
    explicit HeapLevel(const LevelDef& d) {
        def = d;
        mode = d.params.getString("mode", "build");
        List<int> a = makeInput(d);
        MaxHeap sim;
        int opt = 0;
        if (mode == "build") {
            h.load(a);
            sim.load(a);
            sim.buildMaxHeap();
            opt = (int)sim.swaps;
        } else if (mode == "repair") {
            h.buildMaxHeap(a);
            repairRounds = d.params.getInt("rounds", 2);
            // optimal = swaps of siftUp / siftDown for each disturbance
            MaxHeap s2 = h;
            for (int r = 0; r < repairRounds; ++r) {
                List<int> b = s2.data();
                int n = (int)b.size();
                if (r % 2 == 0) { b[n - 1] = maxElement(b) + 3; s2.load(b); s2.swaps = 0; s2.siftUp(n - 1); }
                else { b[0] = minElement(b) - 3; s2.load(b); s2.swaps = 0; s2.siftDown(0); }
                opt += (int)s2.swaps;
            }
            h.swaps = 0;
            disturb();
        } else {
            if (mode == "boss") h.load(a);
            else h.buildMaxHeap(a);
            extractTarget = mode == "extract" ? d.params.getInt("extractions", 3) : (int)a.size();
            sim = h;
            sim.swaps = 0;
            if (mode == "boss") sim.buildMaxHeap();
            int ex = 0;
            while (sim.heapSize() > 1 && ex < extractTarget) { sim.extractMax(); ++ex; }
            opt = (int)sim.swaps;     // build swaps + (1 root/last swap + sift swaps) per extraction
        }
        h.swaps = h.comparisons = 0;
        if (mode == "boss") hintsAllowed = false;
        if (mode == "race") { tick = d.params.getDouble("tick", 8.0); timed = true; }
        score.setOptimal(maxOf(1, opt));
        relink();
    }
    void relink() override { h.setLog(&log); }
    int view() const override { return ViewKind::Heap; }
    const MaxHeap* heap() const override { return &h; }
    int selected() const override { return sel; }

    std::string objective() const override {
        if (mode == "build") return "Organise the treasure: swap parents and children until it is a Max Heap";
        if (mode == "repair") return "Repair the security lock: restore the Max Heap property";
        if (!h.isMaxHeap()) return "Restore the heap property (swap with the larger child)";
        if (mode == "extract") return "Extract the maximum (" + std::to_string(extracted) + "/" + std::to_string(extractTarget) + ")";
        return "Heap Sort: extract the maximum until the whole array is sorted";
    }
    List<std::string> info() const override {
        List<std::string> v = {
            "Click two connected rooms (or array cells) to swap them.",
            "Valid swap: a parent with its LARGER child, when that child is bigger.",
            "Extract Maximum = swap root with the last active cell, shrink the heap, then sift down.",
            "Active heap: " + std::to_string(h.heapSize()) + " cells   Sorted region: " +
                std::to_string(h.arraySize() - h.heapSize()) + " cells"};
        if (mode == "race") v.push_back("The guards approach: +1 alarm every " + std::to_string((int)tick) + " s");
        if (mode == "boss") v.push_back("Final vault: no hints, no autopilot.");
        return v;
    }
    // Operation panel (spec 6.2 item 5). All four are always shown; the ones a
    // level does not allow explain why when pressed (Undo/Replay/Reset are in the toolbar).
    List<std::string> buttons() const override {
        List<std::string> b;
        b.push_back("Build Max Heap");
        b.push_back("Heapify");
        b.push_back("Extract Maximum");
        b.push_back("Heap Sort");
        return b;
    }
    NodeDecor decorate(int i) const override {
        NodeDecor d;
        const auto& a = h.data();
        if (i >= h.heapSize()) { d.mark = Mark::Done; d.badge = "sorted"; d.badgeMark = Mark::Done; return d; }
        if (i == sel) d.mark = Mark::Selected;
        if (i > 0 && a[i] > a[(i - 1) / 2]) { d.mark = i == sel ? Mark::Selected : Mark::Violation; d.badge = "> parent!"; d.badgeMark = Mark::Violation; }
        if (i == 0 && h.isMaxHeap() && h.heapSize() > 0) { d.badge = "MAX"; d.badgeMark = Mark::Target; if (d.mark == Mark::None) d.mark = Mark::Target; }
        return d;
    }

    void clickNode(int i) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        if (i < 0 || i >= h.arraySize()) return;
        if (i >= h.heapSize()) { note("That treasure is already in the sorted region."); return; }
        if (sel < 0) { sel = i; note("Selected [" + std::to_string(i) + "] - now click a parent or child to swap."); return; }
        if (sel == i) { sel = -1; return; }
        int p = minOf(sel, i), c = maxOf(sel, i);
        sel = -1;
        attemptSwap(p, c);
    }
    void attemptSwap(int p, int c) {
        const auto& a = h.data();
        if (MaxHeap::parent(c) != p) { penalty(1, 0, "Invalid swap - those rooms are not parent and child."); return; }
        if (a[c] <= a[p]) { penalty(1, 0, "Incorrect comparison - the parent is already >= that child."); return; }
        int sib = (c % 2 == 1) ? c + 1 : c - 1;
        if (sib < h.heapSize() && a[sib] > a[c]) { penalty(1, 0, "Swap with the LARGER child, or the heap breaks again."); return; }
        h.swapIndices(p, c, "player");
        step();
        progress();
    }
    void doExtract() {
        if (!needsExtract()) { note("No extraction needed here."); return; }
        if (!h.isMaxHeap()) { penalty(1, 0, "Invalid extraction - the root is not guaranteed to be the maximum yet."); return; }
        int last = h.heapSize() - 1;
        addEvent(EventType::EXTRACT_MAX, 0, -1, h.data()[0], h.heapSize());
        if (last > 0) h.swapIndices(0, last, "root <-> last");
        h.shrink();
        ++extracted;
        step();
        if (h.heapSize() == 1 && (mode == "race" || mode == "boss")) { h.shrink(); ++extracted; }  // one cell is sorted
        progress();
    }
    void progress() {
        if (status != LevelStatus::Playing) return;
        if (!Validator::checkHeap(h).ok && h.isMaxHeap()) { lose("Validator: sorted region inconsistent"); return; }
        if (mode == "build" && h.isMaxHeap()) { win("Every parent is at least as valuable as its children. The vault hums to life."); return; }
        if (mode == "repair" && h.isMaxHeap()) {
            if (++repairRound >= repairRounds) { win("All security locks repaired."); return; }
            note("Lock repaired! Another one was tampered with...");
            disturb();
            return;
        }
        if (mode == "extract" && extracted >= extractTarget && h.isMaxHeap()) {
            win("The greatest treasures are safely in the sorted region.");
            return;
        }
        if ((mode == "race" || mode == "boss") && h.heapSize() == 0 && h.isFullySorted()) {
            Event e;
            e.type = EventType::HEAP_SORT_COMPLETE;
            e.heapState = h.data();
            e.heapSize = 0;
            log.add(e);
            completeFired = true;
            win(mode == "boss" ? "FINAL VAULT UNLOCKED - the treasure is sorted in ascending order. Achievement: Final Vault Unlocked"
                               : "Heap Sort complete before the guards arrived!");
        }
    }
    void pressButton(const std::string& b) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        sel = -1;
        if (b == "Extract Maximum") { doExtract(); return; }
        if (!hintsAllowed) { note("No autopilot in the final vault - do it by hand."); return; }
        if (b == "Build Max Heap" && mode != "build" && h.isMaxHeap()) { note("The treasure is already a valid Max Heap."); return; }
        if (b == "Heap Sort" && mode != "race" && !cheat.master) { note("Heap Sort autopilot is only available in level 4.4."); return; }
        EventLog acc = log;
        auto run = [&](bool untilSorted) {
            useHint();
            int p, c;
            while (status == LevelStatus::Playing) {
                log.clear();
                if (nextSwap(p, c)) attemptSwap(p, c);
                else if (untilSorted && needsExtract()) doExtract();
                else break;
                for (auto& e : log.events()) acc.add(e);
            }
            log = acc;
        };
        if (b == "Build Max Heap" || b == "Heapify") run(false);
        else if (b == "Heap Sort") run(true);
    }
    void update(double dt) override {
        Level::update(dt);
        if (mode != "race" || status != LevelStatus::Playing) return;
        tickAcc += dt;
        while (tickAcc >= tick && status == LevelStatus::Playing) {
            tickAcc -= tick;
            if (ghost()) continue;                       // ghost mode: the approaching guards add no alarm
            score.alarm++;
            if (score.alarmFull()) lose("The guards arrived before the sort was finished!");
        }
    }
    Hint hint() const override {
        int p, c;
        if (nextSwap(p, c))
            return {"Swap [" + std::to_string(p) + "]=" + std::to_string(h.data()[p]) + " with its larger child [" +
                        std::to_string(c) + "]=" + std::to_string(h.data()[c]) + ".",
                    {p, c}};
        if (needsExtract()) return {"The heap is valid - Extract Maximum.", {0}};
        return {"", {}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        int p, c;
        beginAction();
        if (nextSwap(p, c)) { attemptSwap(p, c); return true; }
        if (needsExtract()) { doExtract(); return true; }
        return false;
    }
};

} // namespace

Box<Level> createAct4Level(const LevelDef& d) {
    if (d.type == "heap") return makeBox<HeapLevel>(d);
    return nullptr;
}
