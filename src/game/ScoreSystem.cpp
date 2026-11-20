#include "ScoreSystem.h"
#include <fstream>
#include "../model/Serializer.h"

int ScoreState::capacityFor(int opt) {
    // ceil(1.5 * opt) + 2 using integer arithmetic
    return (3 * opt + 1) / 2 + 2;
}

int ScoreState::stars(bool completed) const {
    if (!completed) return 0;
    int s = 1;
    if (steps <= optimal && penalties == 0) s = 3;
    else if (steps * 4 <= optimal * 5 && penalties <= 1) s = 2;   // steps <= 1.25 * optimal
    if (hintUsed && s > 2) s = 2;
    return s;
}

int ScoreState::score(bool completed) const {
    int b = bonus;
    if (completed && capacity > alarm) b += 10 * (capacity - alarm);
    int v = 1000 - 10 * alarm - penaltyPoints + b;
    return v < 0 ? 0 : v;
}

// ----------------------------------------------------------------------------
void Leaderboard::load() {
    entries_.clear();
    std::ifstream f(path_);
    std::string line;
    while (std::getline(f, line)) {
        List<std::string> tok = Serializer::split(line);
        LeaderEntry e;
        if (tok.size() >= 2 && Serializer::toInt(tok[0], e.score) && Serializer::toDouble(tok[1], e.seconds)) {
            e.name = Serializer::restAfter(line, 2);
            add(e);
        }
    }
}

void Leaderboard::save() const {
    std::ofstream f(path_);
    for (auto& e : entries_) f << e.score << " " << e.seconds << " " << e.name << "\n";
}

int Leaderboard::add(const LeaderEntry& e) {
    // insertion into a vector kept sorted by score (descending)
    size_t pos = entries_.size();
    for (size_t i = 0; i < entries_.size(); ++i)
        if (e.score > entries_[i].score) { pos = i; break; }
    if (pos >= (size_t)kMax) return 0;
    entries_.insert(entries_.begin() + pos, e);
    if (entries_.size() > (size_t)kMax) entries_.pop_back();
    return (int)pos + 1;
}
