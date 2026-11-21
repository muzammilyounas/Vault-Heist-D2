// Game-layer tests: level files, every level completable (auto-play), scoring,
// undo snapshots, save/load, leaderboard. Still no GUI code.
#include "../src/core/Algo.h"
#include "../src/core/Box.h"
#include "TestFramework.h"
#include "../src/game/LevelManager.h"
#include "../src/game/SaveManager.h"
#include "../src/model/Serializer.h"
#include "../src/model/Validator.h"
#include <cstdio>
#include <fstream>

#ifndef VH_LEVEL_DIR
#define VH_LEVEL_DIR "levels"
#endif

// The level manager is created once per run by test_main and handed over in
// vt::Ctx::shared (no static / global object).
static LevelManager& mgrOf(vt::Ctx& c) { return *static_cast<LevelManager*>(c.shared); }

// play until the level ends; small time steps keep timed levels honest
static void autoplay(Level& l, int maxSteps = 5000) {
    for (int i = 0; i < maxSteps && l.status == LevelStatus::Playing; ++i) {
        l.update(0.05);
        if (!l.autoStep()) break;
    }
}

TEST("Levels", "20 campaign levels in 4 acts load from JSON", t01) {
    auto& m = mgrOf(vt_ctx);
    CHECK_EQ((int)m.campaign().size(), 20);
    CHECK_EQ((int)m.acts().size(), 4);
    for (int a : m.acts()) CHECK_EQ((int)m.levelsOfAct(a).size(), 5);
    CHECK(m.endless() != nullptr);
    CHECK_EQ(m.next("1.5")->id, std::string("2.1"));
    CHECK(m.next("4.5") == nullptr);
}

TEST("Levels", "every level is completable with 3 stars by perfect play", t02) {
    for (auto& d : mgrOf(vt_ctx).campaign()) {
        auto l = createLevel(d);
        CHECK(l != nullptr);
        CHECK(l->score.optimal > 0);
        CHECK_EQ(l->score.capacity, ScoreState::capacityFor(l->score.optimal));
        autoplay(*l);
        if (l->status != LevelStatus::Won)
            throw vt::Failure{"level " + d.id + " not won: " + l->message};
        if (l->stars() != 3 || l->score.steps != l->score.optimal)
            throw vt::Failure{"level " + d.id + " perfect play gave " + std::to_string(l->stars()) + " stars, steps " +
                              std::to_string(l->score.steps) + " vs optimal " + std::to_string(l->score.optimal)};
    }
}

TEST("Levels", "every level can be failed (alarm full) and retried", t03) {
    for (auto& d : mgrOf(vt_ctx).campaign()) {
        auto l = createLevel(d);
        // spam an invalid action until the alarm fills, then retry from a fresh level
        for (int i = 0; i < 500 && l->status == LevelStatus::Playing; ++i) {
            const BinaryTree* t = l->tree();
            Hint h = l->hint();
            if (l->timed) l->update(5.0);   // waiting also fails timed levels (shrinking capacity / guards)
            if (d.type == "avl_rotate") {        // wrong case, or the opposite rotation at the right pivot
                if (l->buttons()[0] == "LL") { l->pressButton(h.text.find("LL") != std::string::npos ? "RR" : "LL"); continue; }
                l->clickNode(h.nodes[0]);
                l->pressButton(h.text.find("LEFT") != std::string::npos ? "Rotate Right" : "Rotate Left");
                continue;
            }
            if (d.type == "bst_range") { l->pressButton("Done"); continue; }   // claim done too early
            if (l->view() == ViewKind::Heap) {
                l->clickCell(0);
                l->clickCell(l->heap()->heapSize() - 1);   // never parent/child for n >= 7 -> invalid swap
                if (l->status == LevelStatus::Playing && l->heap()->isMaxHeap()) l->pressButton("Extract Maximum");
                if (l->status == LevelStatus::Playing && l->heap()->isMaxHeap()) { l->update(1000); }
            } else if (!l->buttons().empty() && (l->buttons()[0] == "LL" || l->buttons()[0] == "None" || l->buttons()[0] == "Leaf")) {
                // pick a wrong answer button
                std::string right = l->hint().text;
                for (auto& b : l->buttons())
                    if (right.find(": " + b) == std::string::npos && right.find("is " + b) == std::string::npos) { l->pressButton(b); break; }
            } else if (t) {
                // click a node that is not the hinted one; if no suitable one, drop a wrong token
                int target = h.nodes.empty() ? -1 : h.nodes[0];
                List<int> ids = t->postorder();
                int pick = -1;
                for (int id : ids) if (id != target) { pick = id; break; }
                if (target >= 0 && t->find(target) && t->find(target)->parent) {   // prefer the wrong sibling
                    TreeNode* p = t->find(target)->parent;
                    TreeNode* sib = p->left && p->left->id == target ? p->right : p->left;
                    if (sib) pick = sib->id;
                }
                if (!l->tokens().empty()) {
                    // wrong token into first slot
                    int slot = target >= 0 ? target : ids[0];
                    int want = t->find(slot)->value;
                    for (size_t k = 0; k < l->tokens().size(); ++k)
                        if (l->tokens()[k] != want) { l->dropToken((int)k, slot); break; }
                } else if (l->wantsNumber()) {
                    l->enterNumber(-1);
                } else if (pick >= 0) {
                    int pen0 = l->score.penalties;
                    l->clickNode(pick);
                    l->dragNode(pick, t->root()->id);
                    if (!l->wantsNumber() && target >= 0 && l->score.penalties == pen0) l->clickNode(target);   // e.g. 1.3: select a valid room
                    if (l->wantsNumber()) l->enterNumber(-1);
                }
            }
        }
        if (l->status != LevelStatus::Lost) throw vt::Failure{"level " + d.id + " could not be failed"};
        CHECK_EQ(l->stars(), 0);
        auto retry = createLevel(d);
        autoplay(*retry);
        CHECK(retry->status == LevelStatus::Won);
    }
}

TEST("Levels", "levels are reproducible from their seed", t04) {
    for (auto& d : mgrOf(vt_ctx).campaign()) {
        auto a = createLevel(d), b = createLevel(d);
        CHECK_EQ(a->score.optimal, b->score.optimal);
        if (a->tree()) CHECK_EQ(Serializer::serializeValues(a->tree()->root()), Serializer::serializeValues(b->tree()->root()));
        if (a->heap()) CHECK_EQ(a->heap()->data(), b->heap()->data());
    }
}

TEST("Levels", "undo snapshots (clone) are independent deep copies", t05) {
    for (auto& d : mgrOf(vt_ctx).campaign()) {
        auto l = createLevel(d);
        l->autoStep();
        auto snap = l->clone();
        std::string before = snap->tree() ? Serializer::serializeIds(snap->tree()->root())
                                          : Serializer::serializeHeap(snap->heap()->data(), snap->heap()->heapSize());
        autoplay(*l);
        std::string after = snap->tree() ? Serializer::serializeIds(snap->tree()->root())
                                         : Serializer::serializeHeap(snap->heap()->data(), snap->heap()->heapSize());
        CHECK_EQ(before, after);               // playing on did not touch the snapshot
        autoplay(*snap);                       // and the snapshot is still playable
        CHECK(snap->status == LevelStatus::Won);
    }
}

TEST("Levels", "events carry snapshots for the animator", t06) {
    auto l = mgrOf(vt_ctx).create("3.4");
    l->autoStep();
    bool rotate = false;
    for (int i = 0; i < 20 && l->status == LevelStatus::Playing; ++i) {
        for (auto& e : l->log.events()) {
            if (e.type == EventType::ROTATE) { rotate = true; CHECK(!e.snapshot.empty()); }
        }
        l->autoStep();
    }
    CHECK(rotate);
    auto h = mgrOf(vt_ctx).create("4.5");
    h->autoStep();
    for (auto& e : h->log.events()) if (e.type == EventType::HEAP_SWAP) CHECK(!e.heapState.empty());
}

TEST("Levels", "hint caps stars at 2, penalties reduce stars", t07) {
    auto l = mgrOf(vt_ctx).create("1.1");
    l->useHint();
    autoplay(*l);
    CHECK_EQ(l->stars(), 2);
    auto m = mgrOf(vt_ctx).create("3.2");
    m->dragNode(m->tree()->root()->id, m->tree()->root()->id);   // ignored (not parent)
    // wrong rotation: rotate somewhere else
    Hint h = m->hint();
    int pivot = h.nodes[0];
    m->clickNode(pivot);
    m->pressButton(h.text.find("LEFT") != std::string::npos ? "Rotate Right" : "Rotate Left");
    CHECK_EQ(m->score.penalties, 1);
    CHECK_EQ(m->score.penaltyPoints, 50);
    autoplay(*m);
    CHECK(m->status == LevelStatus::Won);
    CHECK(m->stars() <= 2);
    auto f = mgrOf(vt_ctx).create("4.5");
    CHECK(!f->hintsAllowed);
}

TEST("Levels", "endless mode: survives while repaired, collapses when ignored", t08) {
    auto l = createLevel(*mgrOf(vt_ctx).endless());
    for (int i = 0; i < 4000 && l->status == LevelStatus::Playing; ++i) {   // 200 s of play
        l->update(0.05);
        while (l->autoStep()) {}
        if (l->tree()) CHECK(Validator::checkBST(*static_cast<const BST*>(l->tree())).ok);
    }
    CHECK(l->status == LevelStatus::Playing);
    CHECK(l->finalScore() > 0);
    auto idle = createLevel(*mgrOf(vt_ctx).endless());
    for (int i = 0; i < 20000 && idle->status == LevelStatus::Playing; ++i) idle->update(0.05);
    CHECK(idle->status == LevelStatus::Lost);
}

TEST("Save/Load", "progress, settings, endless tree and sandbox round trip", t09) {
    const char* path = "test_save.tmp";
    SaveManager s(path);
    s.record("1.1", 2, 700);
    s.record("1.1", 3, 650);      // keeps best of each
    s.record("2.3", 1, 300);
    s.speed = 1.5;
    auto e = createLevel(*mgrOf(vt_ctx).endless());
    for (int i = 0; i < 400; ++i) { e->update(0.05); while (e->autoStep()) {} }
    CHECK(endlessState(*e, s.endless));
    s.hasEndless = true;
    s.sandboxType = "MaxHeap";
    s.sandboxHeap = Serializer::serializeHeap({9, 4, 7}, 3);
    CHECK(s.save());
    SaveManager t(path);
    CHECK(t.load());
    CHECK_EQ(t.stars("1.1"), 3);
    CHECK_EQ(t.best("1.1"), 700);
    CHECK_EQ(t.totalStars(), 4);
    CHECK(t.speed > 1.4 && t.speed < 1.6);
    CHECK(t.hasEndless);
    CHECK_EQ(t.endless.tree, s.endless.tree);
    CHECK_EQ(t.sandboxType, std::string("MaxHeap"));
    auto resumed = createEndlessFromSave(*mgrOf(vt_ctx).endless(), t.endless);
    CHECK_EQ(Serializer::serializeValues(resumed->tree()->root()), s.endless.tree);
    CHECK(Validator::checkAugmentation(*resumed->tree()).ok);   // recomputed on load
    std::remove(path);
    SaveManager missing("does_not_exist.sav");
    CHECK(!missing.load());
}

TEST("Save/Load", "corrupt saved endless tree is rejected by the validator", t10) {
    EndlessSave bad;
    bad.tree = "10 20 # # 5 # #";          // 20 on the left of 10 -> not a BST
    CHECK_THROWS(createEndlessFromSave(*mgrOf(vt_ctx).endless(), bad));
}

TEST("Shop", "prices, currencies, equip rules, and save/load keep stars untouched", t27) {
    const char* path = "test_shop.tmp";
    SaveManager s(path);
    CHECK_EQ(SaveManager::price(ShopItem::MasterKey), 15);
    CHECK_EQ(SaveManager::price(ShopItem::Outfit), 5);
    CHECK_EQ(SaveManager::price(ShopItem::Torch), 10);
    CHECK(SaveManager::paysInStars(ShopItem::MasterKey) && !SaveManager::paysInStars(ShopItem::Outfit));
    CHECK(!s.canBuy(ShopItem::Outfit));                       // no stars yet -> no gems
    CHECK(!s.buy(ShopItem::Outfit));
    // 7 levels x 3 stars = 21 stars = 21 gems
    const char* ids[7] = {"1.1", "1.2", "1.3", "1.4", "1.5", "2.1", "2.2"};
    for (int i = 0; i < 7; ++i) s.record(ids[i], 3, 800);
    CHECK_EQ(s.totalStars(), 21);
    CHECK_EQ(s.gems(), 21);
    CHECK_EQ(s.starsAvailable(), 21);
    CHECK(s.buy(ShopItem::MasterKey));                        // 15 stars
    CHECK(!s.buy(ShopItem::MasterKey));                       // no double buy
    CHECK_EQ(s.starsAvailable(), 6);
    CHECK_EQ(s.gems(), 21);                                   // paying stars does not cost gems
    CHECK_EQ(s.totalStars(), 21);                             // ... and never touches the earned stars
    CHECK_EQ(s.stars("1.1"), 3);
    CHECK(s.buy(ShopItem::Outfit));                           // 5 gems
    CHECK_EQ(s.gems(), 16);
    CHECK_EQ(s.starsAvailable(), 6);                          // paying gems does not cost stars
    CHECK(s.buy(ShopItem::Torch));                            // 10 gems
    CHECK_EQ(s.gems(), 6);
    CHECK(!s.canBuy(ShopItem::Torch));
    s.equipOutfit(2);
    s.equipTorch(4);
    s.equipOutfit(99);                                        // out of range: ignored
    CHECK_EQ(s.outfit(), 2);
    CHECK_EQ(s.torch(), 4);
    CHECK(s.save());
    SaveManager t(path);
    CHECK(t.load());
    CHECK(t.owns(ShopItem::MasterKey) && t.owns(ShopItem::Outfit) && t.owns(ShopItem::Torch));
    CHECK_EQ(t.outfit(), 2);
    CHECK_EQ(t.torch(), 4);
    CHECK_EQ(t.starsAvailable(), 6);
    CHECK_EQ(t.gems(), 6);
    CHECK_EQ(t.totalStars(), 21);
    // equipping before owning does nothing
    SaveManager fresh("does_not_exist.sav");
    fresh.equipOutfit(1);
    fresh.equipTorch(1);
    CHECK_EQ(fresh.outfit(), 0);
    CHECK_EQ(fresh.torch(), 0);
    // an old save without a shop line loads with defaults; a corrupt shop line falls back to classic looks
    {
        std::ofstream old(path);
        old << "VAULTHEIST_SAVE 1\nlevel 1.1 3 900\nsetting speed 1\n";
    }
    SaveManager o(path);
    CHECK(o.load());
    CHECK(!o.owns(ShopItem::MasterKey) && !o.owns(ShopItem::Outfit) && !o.owns(ShopItem::Torch));
    CHECK_EQ(o.gems(), 3);
    {
        std::ofstream bad(path);
        bad << "VAULTHEIST_SAVE 1\nlevel 1.1 3 900\nshop 0 0 2 77 -4\n";      // outfits owned, but styles out of range
    }
    SaveManager b(path);
    CHECK(b.load());
    CHECK(b.owns(ShopItem::Outfit) && !b.owns(ShopItem::Torch));
    CHECK_EQ(b.outfit(), 0);
    CHECK_EQ(b.torch(), 0);
    std::remove(path);
}

TEST("Leaderboard", "keeps top 10 sorted by score", t11) {
    Leaderboard lb("lb_test.tmp");
    for (int i = 0; i < 15; ++i) lb.add({"p" + std::to_string(i), (i * 37) % 100, (double)i});
    CHECK_EQ((int)lb.entries().size(), 10);
    for (size_t i = 1; i < lb.entries().size(); ++i) CHECK(lb.entries()[i - 1].score >= lb.entries()[i].score);
    lb.save();
    Leaderboard lb2("lb_test.tmp");
    lb2.load();
    CHECK_EQ(lb2.entries().size(), lb.entries().size());
    CHECK_EQ(lb2.entries()[0].name, lb.entries()[0].name);
    std::remove("lb_test.tmp");
}

TEST("Scoring", "capacity, stars and score formula", t12) {
    CHECK_EQ(ScoreState::capacityFor(10), 17);   // ceil(15) + 2
    CHECK_EQ(ScoreState::capacityFor(7), 13);    // ceil(10.5) + 2
    ScoreState s;
    s.setOptimal(8);
    s.steps = s.alarm = 8;
    CHECK_EQ(s.stars(true), 3);
    s.steps = s.alarm = 10;
    CHECK_EQ(s.stars(true), 2);                  // 10 <= 1.25 * 8
    s.penalties = 2;
    CHECK_EQ(s.stars(true), 1);
    CHECK_EQ(s.stars(false), 0);
    ScoreState z;
    z.setOptimal(1);
    z.alarm = 200;
    CHECK_EQ(z.score(true), 0);                  // floored at 0
}

TEST("JSON", "parser handles nesting, escapes, comments and errors", t13) {
    Json j = Json::parse("// level\n{\"a\": [1, 2, -3.5], \"s\": \"x\\\"y\", \"o\": {\"t\": true, \"n\": null}}");
    CHECK_EQ(j["a"].size(), (size_t)3);
    CHECK(j["a"][2].asDouble() < -3.4);
    CHECK_EQ(j["s"].asString(), std::string("x\"y"));
    CHECK(j["o"]["t"].asBool());
    CHECK(j["o"]["n"].isNull());
    CHECK(j["missing"].isNull());
    CHECK_THROWS(Json::parse("{\"a\": [1, 2}"));
    CHECK_THROWS(Json::parse("{\"a\": 1} extra"));
}

// ============================================================================
// Spec conformance of individual levels (Section 3 / 7)
// ============================================================================
TEST("Spec conformance", "Act 3 uses every rotation type at least twice (3.2, 3.3)", t20) {
    int ll = 0, rr = 0, lr = 0, rl = 0;
    const char* rotLevels[] = {"3.2", "3.3"};
    for (const char* id : rotLevels) {
        Box<Level> l = mgrOf(vt_ctx).create(id);
        for (int i = 0; i < 100 && l->status == LevelStatus::Playing; ++i) {
            l->autoStep();
            for (auto& e : l->log.events()) {
                if (e.type != EventType::ROTATE) continue;
                if (e.text == "LL") ++ll;
                if (e.text == "RR") ++rr;
                if (e.text == "LR") ++lr;
                if (e.text == "RL") ++rl;
            }
        }
    }
    CHECK(ll >= 2);
    CHECK(rr >= 2);
    CHECK(lr >= 4);   // a double rotation emits two ROTATE events
    CHECK(rl >= 4);
}

TEST("Spec conformance", "3.4 asks for every case listed in its level file, in order", t21) {
    Box<Level> l = mgrOf(vt_ctx).create("3.4");
    List<std::string> wanted = mgrOf(vt_ctx).find("3.4")->params["cases"].asStringList();
    List<std::string> asked;
    for (int i = 0; i < 100 && l->status == LevelStatus::Playing; ++i) {
        std::string h = l->hint().text;                 // "It will be: XX"
        asked.push_back(h.substr(h.find(": ") + 2));
        l->autoStep();
    }
    size_t j = 0;                                       // wanted must be a subsequence of asked
    for (size_t i = 0; i < asked.size() && j < wanted.size(); ++i)
        if (asked[i] == wanted[j]) ++j;
    CHECK_EQ((long long)j, (long long)wanted.size());
}

TEST("Spec conformance", "2.5 inserts keys 1..n in sorted order: corridor of height n", t22) {
    Box<Level> l = mgrOf(vt_ctx).create("2.5");
    const BinaryTree* t = l->tree();
    int n = t->count();
    CHECK_EQ((long long)t->height(), (long long)n);
    List<int> keys = t->valuesOf(t->inorder());
    for (int i = 0; i < n; ++i) CHECK_EQ((long long)keys[i], (long long)(i + 1));
}

TEST("Spec conformance", "3.5 steals exactly the k-th most valuable treasure each round", t23) {
    Box<Level> l = mgrOf(vt_ctx).create("3.5");
    List<int> ks = mgrOf(vt_ctx).find("3.5")->params["ks"].asIntList();
    size_t round = 0;
    for (int i = 0; i < 200 && l->status == LevelStatus::Playing; ++i) {
        bool steal = l->hint().text.find("Steal here") != std::string::npos;
        if (steal) {
            List<int> sorted = l->tree()->valuesOf(l->tree()->inorder());   // ascending
            int expected = sorted[sorted.size() - ks[round]];
            int at = l->tree()->find(l->hint().nodes[0])->value;
            CHECK_EQ((long long)at, (long long)expected);
            ++round;
        }
        l->autoStep();
    }
    CHECK(l->status == LevelStatus::Won);
    CHECK_EQ((long long)round, (long long)ks.size());
}

TEST("Spec conformance", "Act 1 trees have 6 to 15 rooms; reconstruction values are distinct", t24) {
    const char* act1[] = {"1.1", "1.2", "1.3", "1.4", "1.5"};
    for (const char* id : act1) {
        Box<Level> l = mgrOf(vt_ctx).create(id);
        int n = l->tree()->count();
        CHECK(n >= 6 && n <= 15);
    }
    Box<Level> r = mgrOf(vt_ctx).create("1.2");
    List<int> v = r->tree()->valuesOf(r->tree()->preorder());
    sortAsc(v);
    for (size_t i = 1; i < v.size(); ++i) CHECK(v[i] != v[i - 1]);
}

TEST("Spec conformance", "Act 4 inputs cover random, sorted, reverse/already-heap and duplicates", t25) {
    bool sortedIn = false, heapIn = false, dupIn = false, randomIn = false;
    const char* act4[] = {"4.1", "4.2", "4.3", "4.4", "4.5"};
    for (const char* id : act4) {
        std::string kind = mgrOf(vt_ctx).find(id)->params.getString("input", "random");
        if (kind == "sorted") sortedIn = true;
        if (kind == "reverse") heapIn = true;
        if (kind == "dups") dupIn = true;
        if (kind == "random") randomIn = true;
    }
    CHECK(sortedIn && heapIn && dupIn && randomIn);
    Box<Level> f = mgrOf(vt_ctx).create("4.5");          // final door opens only when sorted ascending
    for (int i = 0; i < 500 && f->status == LevelStatus::Playing; ++i) f->autoStep();
    CHECK(f->status == LevelStatus::Won);
    CHECK(isSortedAsc(f->heap()->data()));
}

TEST("Spec conformance", "leaf height is 1 everywhere (model, AVL, snapshots)", t26) {
    BinaryTree t;
    t.addRoot(5);
    CHECK_EQ((long long)t.height(), 1LL);
    AVLTree a = AVLTree::fromKeys(List<int>{2, 1, 3});
    CHECK_EQ((long long)a.root()->left->height, 1LL);
    CHECK_EQ((long long)a.root()->height, 2LL);
    CHECK_EQ((long long)a.root()->left->size, 1LL);
}

// ---- registration (called from test_main.cpp) ----
// ---------------------------------------------------------------------------
// Cheat codes (game-layer effects; typing and visuals are GUI code and are checked with the GUI driver)
// ---------------------------------------------------------------------------
TEST("Cheats", "GHOSTMODE adds no alarm: steps, penalties and guard ticks", t40) {
    auto& m = mgrOf(vt_ctx);
    auto l = createLevel(*m.find("1.1"));
    l->activateCheat(CheatCode::Ghost);
    CHECK(l->ghost());
    autoplay(*l);                                   // perfect play still costs steps ...
    CHECK(l->status == LevelStatus::Won);
    CHECK(l->score.steps > 0);
    CHECK_EQ(l->score.alarm, 0);                    // ... but not one alarm point
    auto race = createLevel(*m.find("4.4"));        // the approaching guards of the race level
    race->activateCheat(CheatCode::Ghost);
    race->update(1000.0);
    CHECK_EQ(race->score.alarm, 0);
    CHECK(race->status == LevelStatus::Playing);
    auto control = createLevel(*m.find("4.4"));     // same wait without the cheat: the guards arrive
    control->update(1000.0);
    CHECK(control->status == LevelStatus::Lost);
    auto boss = createLevel(*m.find("2.5"));        // the shrinking alarm capacity of the Lazy Architect
    int cap = boss->score.capacity;
    boss->activateCheat(CheatCode::Ghost);
    boss->update(100.0);
    CHECK_EQ(boss->score.capacity, cap);
}

TEST("Cheats", "TIMEFREEZE stops every level timer for its duration and then lets time run again", t41) {
    auto& m = mgrOf(vt_ctx);
    const LevelDef* defs[3] = {m.find("4.4"), m.find("2.5"), m.endless()};
    for (const LevelDef* d : defs) {
        auto frozen = createLevel(*d);
        auto control = createLevel(*d);
        frozen->activateCheat(CheatCode::Freeze);
        CHECK_EQ(frozen->timeScale(), 0.0);
        for (int i = 0; i < 200; ++i) {             // 20 s of real time, inside the 30 s freeze
            frozen->tickCheats(0.1);
            frozen->update(0.1 * frozen->timeScale());
            control->update(0.1);
        }
        CHECK_EQ(frozen->elapsed, 0.0);
        CHECK(control->elapsed > 5.0);
        CHECK(frozen->status == LevelStatus::Playing);
    }
    auto race = createLevel(*m.find("4.4"));
    race->activateCheat(CheatCode::Freeze);
    for (int i = 0; i < 350; ++i) {                 // 35 s: the freeze ends after 30 s and time resumes
        race->tickCheats(0.1);
        race->update(0.1 * race->timeScale());
    }
    CHECK_EQ(race->timeScale(), 1.0);
    CHECK(race->elapsed > 3.0 && race->elapsed < 6.5);
}

TEST("Cheats", "MASTERKEY opens the locked hint and the Heap Sort autopilot", t42) {
    auto& m = mgrOf(vt_ctx);
    auto boss = createLevel(*m.find("4.5"));
    CHECK(!boss->hintsAllowed);
    boss->pressButton("Heap Sort");                 // locked in the final vault
    CHECK(boss->status == LevelStatus::Playing);
    boss->activateCheat(CheatCode::Master);
    CHECK(boss->hintsAllowed);
    boss->pressButton("Heap Sort");
    CHECK(boss->status == LevelStatus::Won);
    auto extract = createLevel(*m.find("4.3"));     // autopilot is normally only offered in the race level
    extract->pressButton("Heap Sort");
    CHECK(extract->message.find("only available") != std::string::npos);
    auto keyed = createLevel(*m.find("4.3"));
    keyed->activateCheat(CheatCode::Master);
    keyed->pressButton("Heap Sort");
    CHECK(keyed->message.find("only available") == std::string::npos);
}

TEST("Cheats", "in-level cheats cap the stars at 1 and survive an undo snapshot", t43) {
    auto& m = mgrOf(vt_ctx);
    auto clean = createLevel(*m.find("1.1"));
    autoplay(*clean);
    CHECK_EQ(clean->stars(), 3);
    CHECK(!clean->cheat.used);
    auto cheated = createLevel(*m.find("1.1"));
    cheated->activateCheat(CheatCode::Eye);
    CHECK(cheated->cheat.eye && cheated->cheat.used);
    autoplay(*cheated);
    CHECK(cheated->status == LevelStatus::Won);
    CHECK_EQ(cheated->stars(), 1);
    auto live = createLevel(*m.find("4.5"));        // an undo restores an older copy: the screen re-applies the cheat
    auto snapshot = live->clone();
    live->activateCheat(CheatCode::Master);
    snapshot->restoreCheat(live->cheat);
    CHECK(snapshot->cheat.used && snapshot->cheat.master && snapshot->hintsAllowed);
}


void registerGameTests(vt::Runner& r) {
    r.add("Levels", "20 campaign levels in 4 acts load from JSON", t01);
    r.add("Levels", "every level is completable with 3 stars by perfect play", t02);
    r.add("Levels", "every level can be failed (alarm full) and retried", t03);
    r.add("Levels", "levels are reproducible from their seed", t04);
    r.add("Levels", "undo snapshots (clone) are independent deep copies", t05);
    r.add("Levels", "events carry snapshots for the animator", t06);
    r.add("Levels", "hint caps stars at 2, penalties reduce stars", t07);
    r.add("Levels", "endless mode: survives while repaired, collapses when ignored", t08);
    r.add("Save/Load", "progress, settings, endless tree and sandbox round trip", t09);
    r.add("Save/Load", "corrupt saved endless tree is rejected by the validator", t10);
    r.add("Shop", "prices, currencies, equip rules, and save/load keep stars untouched", t27);
    r.add("Leaderboard", "keeps top 10 sorted by score", t11);
    r.add("Scoring", "capacity, stars and score formula", t12);
    r.add("JSON", "parser handles nesting, escapes, comments and errors", t13);
    r.add("Spec conformance", "Act 3 uses every rotation type at least twice (3.2, 3.3)", t20);
    r.add("Spec conformance", "3.4 asks for every case listed in its level file, in order", t21);
    r.add("Spec conformance", "2.5 inserts keys 1..n in sorted order: corridor of height n", t22);
    r.add("Spec conformance", "3.5 steals exactly the k-th most valuable treasure each round", t23);
    r.add("Spec conformance", "Act 1 trees have 6 to 15 rooms; reconstruction values are distinct", t24);
    r.add("Spec conformance", "Act 4 inputs cover random, sorted, reverse/already-heap and duplicates", t25);
    r.add("Spec conformance", "leaf height is 1 everywhere (model, AVL, snapshots)", t26);
    r.add("Cheats", "GHOSTMODE adds no alarm: steps, penalties and guard ticks", t40);
    r.add("Cheats", "TIMEFREEZE stops every level timer, then lets time run again", t41);
    r.add("Cheats", "MASTERKEY opens the locked hint and the Heap Sort autopilot", t42);
    r.add("Cheats", "in-level cheats cap the stars at 1 and survive an undo snapshot", t43);
}
