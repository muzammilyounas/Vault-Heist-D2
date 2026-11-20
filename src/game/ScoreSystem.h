#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>

// ---------------------------------------------------------------------------
// ScoreSystem (Section 2.2 / 2.4)
//   capacity  = ceil(1.5 * optimalSteps) + 2
//   alarm     = player steps + alarm added by penalties
//   stars     : 3 = steps <= optimal and no penalties
//               2 = steps <= 1.25 * optimal and at most 1 penalty
//               1 = completed within the alarm capacity
//               0 = alarm full (retry)
//               using a hint caps the result at 2 stars
//   score     = max(0, 1000 - 10 * alarm - penaltyPoints + bonus)
//   bonus     = 10 points per unused alarm slot (rewards efficient play)
// ---------------------------------------------------------------------------
struct ScoreState {
    int optimal = 0;
    int capacity = 0;
    int steps = 0;          // player actions that cost an alarm step
    int alarm = 0;          // steps + penalty alarm
    int penalties = 0;      // number of penalty events
    int penaltyPoints = 0;  // points deducted (e.g. 50 per wrong rotation)
    int bonus = 0;
    bool hintUsed = false;
    int undos = 0;

    static int capacityFor(int optimal);
    void setOptimal(int opt) { optimal = opt; capacity = capacityFor(opt); }
    bool alarmFull() const { return alarm >= capacity; }
    int stars(bool completed) const;
    int score(bool completed) const;
};

// Local leaderboard for Endless mode (top 10, insertion-sorted, plain file).
struct LeaderEntry {
    std::string name;
    int score = 0;
    double seconds = 0;
};

class Leaderboard {
public:
    explicit Leaderboard(const std::string& path) : path_(path) {}
    void load();
    void save() const;
    // returns the 1-based rank the entry got, or 0 if it did not make the list
    int add(const LeaderEntry& e);
    const List<LeaderEntry>& entries() const { return entries_; }
    static constexpr int kMax = 10;

private:
    std::string path_;
    List<LeaderEntry> entries_;
};
