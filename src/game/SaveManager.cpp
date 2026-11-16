#include "SaveManager.h"
#include <fstream>
#include <sstream>

bool SaveManager::load() {
    progress_.clear();
    hasEndless = false;
    std::ifstream f(path_);
    if (!f) { lastError = "no save file"; return false; }
    std::string line;
    if (!std::getline(f, line) || line.rfind("VAULTHEIST_SAVE", 0) != 0) { lastError = "not a save file"; return false; }
    while (std::getline(f, line)) {
        std::istringstream in(line);
        std::string key;
        in >> key;
        std::string rest;
        std::getline(in, rest);
        if (!rest.empty() && rest[0] == ' ') rest.erase(0, 1);
        std::istringstream r(rest);
        if (key == "level") {
            LevelProgress p;
            if (r >> p.id >> p.stars >> p.best) progress_.push_back(p);
        } else if (key == "setting") {
            std::string name;
            r >> name;
            if (name == "speed") r >> speed;
        } else if (key == "endless_seed") {
            r >> endless.seed;
        } else if (key == "endless_state") {
            r >> endless.ops >> endless.elapsed >> endless.interval;
        } else if (key == "endless_tree") {
            endless.tree = rest;
            hasEndless = !rest.empty();
        } else if (key == "sandbox_type") {
            sandboxType = rest;
        } else if (key == "sandbox_tree") {
            sandboxTree = rest;
        } else if (key == "sandbox_heap") {
            sandboxHeap = rest;
        }
    }
    return true;
}

bool SaveManager::save() const {
    std::ofstream f(path_);
    if (!f) return false;
    f << "VAULTHEIST_SAVE 1\n";
    for (auto& p : progress_) f << "level " << p.id << " " << p.stars << " " << p.best << "\n";
    f << "setting speed " << speed << "\n";
    if (hasEndless) {
        f << "endless_seed " << endless.seed << "\n";
        f << "endless_state " << endless.ops << " " << endless.elapsed << " " << endless.interval << "\n";
        f << "endless_tree " << endless.tree << "\n";
    }
    f << "sandbox_type " << sandboxType << "\n";
    if (!sandboxTree.empty()) f << "sandbox_tree " << sandboxTree << "\n";
    if (!sandboxHeap.empty()) f << "sandbox_heap " << sandboxHeap << "\n";
    return true;
}

int SaveManager::stars(const std::string& id) const {
    for (auto& p : progress_) if (p.id == id) return p.stars;
    return 0;
}

int SaveManager::best(const std::string& id) const {
    for (auto& p : progress_) if (p.id == id) return p.best;
    return 0;
}

void SaveManager::record(const std::string& id, int s, int score) {
    for (auto& p : progress_)
        if (p.id == id) {
            if (s > p.stars) p.stars = s;
            if (score > p.best) p.best = score;
            return;
        }
    progress_.push_back({id, s, score});
}

int SaveManager::totalStars() const {
    int t = 0;
    for (auto& p : progress_) t += p.stars;
    return t;
}
