#pragma once
#include <string>
#include <vector>
#include "../model/EventLog.h"
#include "LayoutEngine.h"

// ---------------------------------------------------------------------------
// AnimationController - turns an EventLog into a list of frames and plays them
// with easing, pause, single-step, speed control and a scrubber.
//   frame 0      = state before the action
//   frame k (>0) = state after event k-1 (+ that event, for highlighting)
// Tree frames use the snapshot stored in the event (or the previous frame's
// structure when the event did not change the tree). Heap frames use the
// array state stored in the event.
// ---------------------------------------------------------------------------
struct Frame {
    bool heap = false;
    TreeSnap snap;
    std::vector<int> arr;
    int heapSize = 0;
    bool hasEvent = false;
    Event ev;
    std::string text;
};

class AnimationController {
public:
    double speed = 1.0;          // user multiplier (settings / slider)
    double baseDuration = 0.45;  // seconds per frame at speed 1

    void loadTree(const std::string& beforeSnapshot, const std::vector<Event>& events);
    void loadHeap(const std::vector<int>& beforeArr, int beforeSize, const std::vector<Event>& events);
    void clear() { frames_.clear(); idx_ = 0; t_ = 1; playing_ = false; }

    void update(double dt);
    void togglePlay() { playing_ = !playing_; if (playing_ && finished()) replay(); }
    void play() { playing_ = true; }
    void pause() { playing_ = false; }
    void replay() { idx_ = 0; t_ = 1; playing_ = true; }
    void stepForward();
    void stepBack();
    void seek(float fraction);   // scrubber 0..1

    bool active() const { return !frames_.empty(); }
    bool playing() const { return playing_; }
    bool finished() const { return frames_.empty() || (idx_ + 1 >= frames_.size() && t_ >= 1.0); }
    float progress() const;      // 0..1 for the scrubber
    size_t index() const { return idx_; }
    size_t count() const { return frames_.size(); }
    const Frame& current() const { return frames_[idx_]; }
    const Frame& previous() const { return frames_[idx_ > 0 ? idx_ - 1 : 0]; }
    double t() const { return t_; }       // 0..1 transition from previous() to current()
    double eased() const;                 // smoothstep(t)
    const std::vector<Frame>& frames() const { return frames_; }

private:
    std::vector<Frame> frames_;
    size_t idx_ = 0;
    double t_ = 1;
    bool playing_ = false;
    double durationOf(const Frame& f) const;
};
