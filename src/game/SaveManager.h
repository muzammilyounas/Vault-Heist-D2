#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>
#include "LevelTypes.h"

// ---------------------------------------------------------------------------
// SaveManager (Section 8). Plain-text save file:
//   VAULTHEIST_SAVE 1
//   level <id> <stars> <bestScore>
//   setting speed <x>
//   endless_seed <seed>
//   endless_state <ops> <elapsed> <interval>
//   endless_tree <preorder with # null markers>
//   sandbox_type <Binary|BST|AVL|MaxHeap>
//   sandbox_tree <preorder with # null markers>
//   sandbox_heap <arraySize> <heapSize> v0 v1 ...
//   shop <starsSpent> <gemsSpent> <ownedMask> <outfit> <torch>      (cosmetic gem shop, optional line)
// AVL height / size are never stored: they are recomputed on load and the
// validator runs before a loaded game starts.
// ---------------------------------------------------------------------------
// Gem shop items (int constants: the course forbids enums).
//   MasterKey: unlocks every campaign level for good. Costs 15 STARS.
//   Outfit:    unlocks the robber outfits (equip any of them). Costs 5 GEMS.
//   Torch:     unlocks the torch flame colours (equip any of them). Costs 10 GEMS.
// Gems = 1 per star earned. Both currencies are derived from totalStars() minus what was spent, so spending
// never touches a level's own stars (unlocking, campaign completion and the star badge stay unchanged).
struct ShopItem {
    static constexpr int MasterKey = 0, Outfit = 1, Torch = 2, Count = 3;
    static constexpr int OutfitStyles = 4, TorchStyles = 5;     // style 0 is always the classic look
};

struct LevelProgress {
    std::string id;
    int stars = 0;
    int best = 0;
};

class SaveManager {
public:
    explicit SaveManager(const std::string& path) : path_(path) {}

    bool load();               // false if missing / corrupt (progress stays empty)
    bool save() const;

    int stars(const std::string& id) const;
    int best(const std::string& id) const;
    // keeps the best stars / score
    void record(const std::string& id, int stars, int score);
    int totalStars() const;
    const List<LevelProgress>& progress() const { return progress_; }

    // ---- cosmetic gem shop
    static int price(int item);                 // 15 / 5 / 10, or 0 for an unknown item
    static bool paysInStars(int item) { return item == ShopItem::MasterKey; }
    int starsAvailable() const;                 // totalStars() - starsSpent (never below 0)
    int gems() const;                           // totalStars() - gemsSpent (1 gem per star earned, never below 0)
    bool owns(int item) const { return item >= 0 && item < ShopItem::Count && owned_[item]; }
    bool canBuy(int item) const;                // known item, not owned yet, and enough of its currency
    bool buy(int item);                         // spends the price and marks it owned; false if it cannot
    void equipOutfit(int style);                // ignored unless the outfits are owned and the style exists
    void equipTorch(int style);
    int outfit() const { return outfit_; }      // 0 = classic robber
    int torch() const { return torch_; }        // 0 = classic orange flame

    double speed = 1.0;
    bool hasEndless = false;
    EndlessSave endless;
    std::string sandboxType = "BST";
    std::string sandboxTree;
    std::string sandboxHeap;
    std::string lastError;

private:
    std::string path_;
    List<LevelProgress> progress_;
    int starsSpent_ = 0, gemsSpent_ = 0;
    bool owned_[ShopItem::Count] = {false, false, false};
    int outfit_ = 0, torch_ = 0;
};
