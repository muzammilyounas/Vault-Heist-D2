#include "SaveManager.h"
#include <fstream>
#include "../model/Serializer.h"

bool SaveManager::load() {
    progress_.clear();
    hasEndless = false;
    starsSpent_ = gemsSpent_ = 0;                       // shop state is reset too, so a missing file never leaves stale purchases
    for (int i = 0; i < ShopItem::Count; ++i) owned_[i] = false;
    outfit_ = torch_ = 0;
    std::ifstream f(path_);
    if (!f) { lastError = "no save file"; return false; }
    std::string line;
    if (!std::getline(f, line) || line.rfind("VAULTHEIST_SAVE", 0) != 0) { lastError = "not a save file"; return false; }
    while (std::getline(f, line)) {
        List<std::string> tok = Serializer::split(line);
        if (tok.empty()) continue;
        const std::string& key = tok[0];
        std::string rest = Serializer::restAfter(line, 1);
        if (key == "level" && tok.size() >= 4) {
            LevelProgress p;
            p.id = tok[1];
            if (Serializer::toInt(tok[2], p.stars) && Serializer::toInt(tok[3], p.best)) progress_.push_back(p);
        } else if (key == "setting" && tok.size() >= 3) {
            if (tok[1] == "speed") Serializer::toDouble(tok[2], speed);
        } else if (key == "endless_seed" && tok.size() >= 2) {
            int s = 0;
            if (Serializer::toInt(tok[1], s)) endless.seed = (unsigned)s;
        } else if (key == "endless_state" && tok.size() >= 4) {
            Serializer::toInt(tok[1], endless.ops);
            Serializer::toDouble(tok[2], endless.elapsed);
            Serializer::toDouble(tok[3], endless.interval);
        } else if (key == "endless_tree") {
            endless.tree = rest;
            hasEndless = !rest.empty();
        } else if (key == "sandbox_type") {
            sandboxType = rest;
        } else if (key == "sandbox_tree") {
            sandboxTree = rest;
        } else if (key == "sandbox_heap") {
            sandboxHeap = rest;
        } else if (key == "shop" && tok.size() >= 6) {
            int ss = 0, gs = 0, mask = 0, of = 0, tc = 0;
            if (Serializer::toInt(tok[1], ss) && Serializer::toInt(tok[2], gs) && Serializer::toInt(tok[3], mask) &&
                Serializer::toInt(tok[4], of) && Serializer::toInt(tok[5], tc)) {
                starsSpent_ = ss < 0 ? 0 : ss;
                gemsSpent_ = gs < 0 ? 0 : gs;
                for (int i = 0; i < ShopItem::Count; ++i) owned_[i] = ((mask >> i) & 1) != 0;
                outfit_ = (owned_[ShopItem::Outfit] && of >= 0 && of < ShopItem::OutfitStyles) ? of : 0;   // a bad / unowned style falls back to classic
                torch_ = (owned_[ShopItem::Torch] && tc >= 0 && tc < ShopItem::TorchStyles) ? tc : 0;
            }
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
    int mask = 0;
    for (int i = 0; i < ShopItem::Count; ++i) if (owned_[i]) mask |= 1 << i;
    f << "shop " << starsSpent_ << " " << gemsSpent_ << " " << mask << " " << outfit_ << " " << torch_ << "\n";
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

// ---------------------------------------------------------------------------
// Cosmetic gem shop
// ---------------------------------------------------------------------------
int SaveManager::price(int item) {
    switch (item) {
        case ShopItem::MasterKey: return 15;
        case ShopItem::Outfit: return 5;
        case ShopItem::Torch: return 10;
        default: return 0;
    }
}

int SaveManager::starsAvailable() const {
    int v = totalStars() - starsSpent_;
    return v < 0 ? 0 : v;
}

int SaveManager::gems() const {
    int v = totalStars() - gemsSpent_;
    return v < 0 ? 0 : v;
}

bool SaveManager::canBuy(int item) const {
    if (item < 0 || item >= ShopItem::Count || owned_[item]) return false;
    int have = paysInStars(item) ? starsAvailable() : gems();
    return have >= price(item);
}

bool SaveManager::buy(int item) {
    if (!canBuy(item)) return false;
    if (paysInStars(item)) starsSpent_ += price(item);
    else gemsSpent_ += price(item);
    owned_[item] = true;
    return true;
}

void SaveManager::equipOutfit(int style) {
    if (owned_[ShopItem::Outfit] && style >= 0 && style < ShopItem::OutfitStyles) outfit_ = style;
}

void SaveManager::equipTorch(int style) {
    if (owned_[ShopItem::Torch] && style >= 0 && style < ShopItem::TorchStyles) torch_ = style;
}
