#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>

// ---------------------------------------------------------------------------
// SaveManager - plain-text progress file:
//   VAULT_ESCAPE_SAVE 1
//   level <id> <stars>
//   acts <mask>                                                       (optional: bit n-1 set = the intro slide of act n was shown)
//   shop <starsSpent> <gemsSpent> <ownedMask> <outfit> <torch>     (optional line: the cosmetic gem shop)
// Only the best star count of every level is stored.  A level is unlocked when the level before it has at least one star.
// ---------------------------------------------------------------------------
// Cosmetic gem shop (Deliverable 1 had one too).  Gems = 1 per star earned; both currencies are totalStars() minus what was spent, so spending
// never edits the stars.  Nothing here changes the rules or the stars of a mission.
//   CityPass: every mission is open for good (paid in STARS).    Outfit: Bob's outfits (5 GEMS).    Torch: torch flame colours (10 GEMS).
struct ShopItem {
    static constexpr int CityPass = 0, Outfit = 1, Torch = 2, Count = 3;
    static constexpr int OutfitStyles = 4, TorchStyles = 5;     // style 0 is always the classic look
};

struct LevelProgress {
    std::string id;
    int stars = 0;
};

class SaveManager {
public:
    explicit SaveManager(const std::string& path) : path_(path) {}
    bool load();                       // false if missing / corrupt (progress stays empty)
    bool save() const;
    int stars(const std::string& id) const;
    void record(const std::string& id, int stars);       // keeps the best result
    int totalStars() const;
    const List<LevelProgress>& progress() const { return progress_; }
    // the intro slide of an act is shown once, on the first mission of the act that is started
    bool actSeen(int act) const { return act >= 1 && act <= 5 && ((actsSeen_ >> (act - 1)) & 1) != 0; }
    void markActSeen(int act) { if (act >= 1 && act <= 5) actsSeen_ |= 1 << (act - 1); }
    void reset() { actsSeen_ = 0; progress_.clear(); starsSpent_ = gemsSpent_ = 0; for (int i = 0; i < ShopItem::Count; ++i) owned_[i] = false; outfit_ = torch_ = 0; }

    // ---- cosmetic gem shop
    static int price(int item);
    static bool paysInStars(int item) { return item == ShopItem::CityPass; }
    int starsAvailable() const;                 // totalStars() - starsSpent (never below 0)
    int gems() const;                           // totalStars() - gemsSpent
    bool owns(int item) const { return item >= 0 && item < ShopItem::Count && owned_[item]; }
    bool canBuy(int item) const;
    bool buy(int item);                         // spends the price and marks it owned; false if it cannot
    void equipOutfit(int style);                // ignored unless the outfits are owned and the style exists
    void equipTorch(int style);
    int outfit() const { return outfit_; }      // 0 = classic Bob
    int torch() const { return torch_; }        // 0 = classic orange flame

private:
    std::string path_;
    List<LevelProgress> progress_;
    int actsSeen_ = 0;
    int starsSpent_ = 0, gemsSpent_ = 0;
    bool owned_[ShopItem::Count] = {false, false, false};
    int outfit_ = 0, torch_ = 0;
};
