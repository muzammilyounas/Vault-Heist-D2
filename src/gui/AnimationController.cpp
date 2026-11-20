#include "../core/Algo.h"
#include "../core/Box.h"
#include "AnimationController.h"

void AnimationController::loadTree(const std::string& before, const List<Event>& events) {
    frames_.clear();
    Frame f0;
    f0.snap = TreeSnap::fromString(before);
    f0.text = "start";
    frames_.push_back(f0);
    std::string last = before;
    for (auto& e : events) {
        Frame f;
        if (!e.snapshot.empty() && e.snapshot != last) {
            f.snap = TreeSnap::fromString(e.snapshot);
            last = e.snapshot;
        } else {
            f.snap = frames_.back().snap;
        }
        f.hasEvent = true;
        f.ev = e;
        f.ev.snapshot.clear();
        f.text = EventLog::describe(e);
        frames_.push_back(f);
    }
    idx_ = 0;
    t_ = 1;
    playing_ = frames_.size() > 1;
}

void AnimationController::loadHeap(const List<int>& beforeArr, int beforeSize, const List<Event>& events) {
    frames_.clear();
    Frame f0;
    f0.heap = true;
    f0.arr = beforeArr;
    f0.heapSize = beforeSize;
    f0.text = "start";
    frames_.push_back(f0);
    for (auto& e : events) {
        Frame f;
        f.heap = true;
        if (!e.heapState.empty()) {
            f.arr = e.heapState;
            f.heapSize = e.heapSize >= 0 ? e.heapSize : frames_.back().heapSize;
        } else {
            f.arr = frames_.back().arr;
            f.heapSize = frames_.back().heapSize;
        }
        // HEAP_BUILD stores the array BEFORE construction - keep previous state
        if (e.type == EventType::HEAP_BUILD) { f.arr = frames_.back().arr; f.heapSize = frames_.back().heapSize; }
        f.hasEvent = true;
        f.ev = e;
        f.text = EventLog::describe(e);
        frames_.push_back(f);
    }
    idx_ = 0;
    t_ = 1;
    playing_ = frames_.size() > 1;
}

double AnimationController::durationOf(const Frame& f) const {
    double d = baseDuration;
    if (f.hasEvent) {
        switch (f.ev.type) {
            case EventType::ROTATE:
            case EventType::HEAP_SWAP:
            case EventType::SWAP_VALUE:
            case EventType::INSERT:
            case EventType::UNLINK:
            case EventType::SWAP_CHILDREN: d *= 1.6; break;
            case EventType::UPDATE_HEIGHT:
            case EventType::UPDATE_SIZE:
            case EventType::HEAPIFY_START:
            case EventType::HEAPIFY_DONE: d *= 0.35; break;
            default: break;
        }
    }
    return d / (speed > 0.05 ? speed : 0.05);
}

void AnimationController::update(double dt) {
    if (!playing_ || frames_.empty()) return;
    while (dt > 0 && playing_) {
        if (t_ >= 1.0) {
            if (idx_ + 1 >= frames_.size()) { playing_ = false; return; }
            ++idx_;
            t_ = 0;
        }
        double dur = durationOf(frames_[idx_]);
        double need = (1.0 - t_) * dur;
        if (dt < need) { t_ += dt / dur; dt = 0; }
        else { dt -= need; t_ = 1.0; }
    }
}

void AnimationController::stepForward() {
    playing_ = false;
    if (frames_.empty()) return;
    if (t_ < 1.0) { t_ = 1.0; return; }
    if (idx_ + 1 < frames_.size()) { ++idx_; t_ = 1.0; }
}

void AnimationController::stepBack() {
    playing_ = false;
    if (idx_ > 0) --idx_;
    t_ = 1.0;
}

void AnimationController::seek(float f) {
    if (frames_.empty()) return;
    playing_ = false;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    idx_ = (size_t)(f * (frames_.size() - 1) + 0.5f);
    t_ = 1.0;
}

float AnimationController::progress() const {
    if (frames_.size() < 2) return 1.f;
    double p = ((double)idx_ - 1.0 + t_) / (double)(frames_.size() - 1);
    return (float)(p < 0 ? 0 : p);
}

double AnimationController::eased() const { return t_ * t_ * (3 - 2 * t_); }
