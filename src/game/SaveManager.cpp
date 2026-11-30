#include "SaveManager.h"
#include <fstream>

bool SaveManager::load() {
    progress_.clear();
    std::ifstream in(path_);
    if (!in) return false;
    std::string magic;
    int version = 0;
    in >> magic >> version;
    if (magic != "VAULT_ESCAPE_SAVE" || version != 1) return false;
    std::string word, id;
    int st = 0;
    while (in >> word) {
        if (word == "level" && (in >> id >> st)) record(id, st);
    }
    return true;
}

bool SaveManager::save() const {
    std::ofstream out(path_);
    if (!out) return false;
    out << "VAULT_ESCAPE_SAVE 1\n";
    for (size_t i = 0; i < progress_.size(); ++i) out << "level " << progress_[i].id << " " << progress_[i].stars << "\n";
    return true;
}

int SaveManager::stars(const std::string& id) const {
    for (size_t i = 0; i < progress_.size(); ++i) if (progress_[i].id == id) return progress_[i].stars;
    return 0;
}

void SaveManager::record(const std::string& id, int stars) {
    for (size_t i = 0; i < progress_.size(); ++i)
        if (progress_[i].id == id) { if (stars > progress_[i].stars) progress_[i].stars = stars; return; }
    LevelProgress p;
    p.id = id;
    p.stars = stars;
    progress_.push_back(p);
}

int SaveManager::totalStars() const {
    int t = 0;
    for (size_t i = 0; i < progress_.size(); ++i) t += progress_[i].stars;
    return t;
}
