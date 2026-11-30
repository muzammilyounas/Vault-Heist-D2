#include "SaveManager.h"
#include <fstream>

bool SaveManager::load() {
    reset();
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
        else if (word == "acts") { int mask = 0; if (in >> mask) actsSeen_ = mask & 31; }
        else if (word == "shop") {
            int ss = 0, gs = 0, mask = 0, of = 0, tc = 0;
            if (in >> ss >> gs >> mask >> of >> tc) {
                starsSpent_ = ss < 0 ? 0 : ss;
                gemsSpent_ = gs < 0 ? 0 : gs;
                for (int i = 0; i < ShopItem::Count; ++i) owned_[i] = ((mask >> i) & 1) != 0;
                outfit_ = (owned_[ShopItem::Outfit] && of >= 0 && of < ShopItem::OutfitStyles) ? of : 0;     // a bad or unowned style falls back to classic
                torch_ = (owned_[ShopItem::Torch] && tc >= 0 && tc < ShopItem::TorchStyles) ? tc : 0;
            }
        }
    }
    return true;
}

bool SaveManager::save() const {
    std::ofstream out(path_);
    if (!out) return false;
    out << "VAULT_ESCAPE_SAVE 1\n";
    for (size_t i = 0; i < progress_.size(); ++i) out << "level " << progress_[i].id << " " << progress_[i].stars << "\n";
    out << "acts " << actsSeen_ << "\n";
    int mask = 0;
    for (int i = 0; i < ShopItem::Count; ++i) if (owned_[i]) mask |= 1 << i;
    out << "shop " << starsSpent_ << " " << gemsSpent_ << " " << mask << " " << outfit_ << " " << torch_ << "\n";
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

// ---------------------------------------------------------------------------
// Cosmetic gem shop
// ---------------------------------------------------------------------------
int SaveManager::price(int item) {
    switch (item) {
        case ShopItem::CityPass: return 15;
        case ShopItem::Outfit: return 5;
        case ShopItem::Torch: return 10;
        default: return 0;
    }
}

int SaveManager::starsAvailable() const { int v = totalStars() - starsSpent_; return v < 0 ? 0 : v; }
int SaveManager::gems() const { int v = totalStars() - gemsSpent_; return v < 0 ? 0 : v; }

bool SaveManager::canBuy(int item) const {
    if (item < 0 || item >= ShopItem::Count || owned_[item]) return false;
    return (paysInStars(item) ? starsAvailable() : gems()) >= price(item);
}

bool SaveManager::buy(int item) {
    if (!canBuy(item)) return false;
    if (paysInStars(item)) starsSpent_ += price(item); else gemsSpent_ += price(item);
    owned_[item] = true;
    return true;
}

void SaveManager::equipOutfit(int style) { if (owned_[ShopItem::Outfit] && style >= 0 && style < ShopItem::OutfitStyles) outfit_ = style; }
void SaveManager::equipTorch(int style) { if (owned_[ShopItem::Torch] && style >= 0 && style < ShopItem::TorchStyles) torch_ = style; }
