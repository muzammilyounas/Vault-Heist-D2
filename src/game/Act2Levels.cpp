// Act 2 - The Sorted Wing (BST)
#include <algorithm>
#include "LevelTypes.h"

namespace {

BST makeBST(const LevelDef& d, int defNodes) {
    int n = d.params.getInt("nodes", defNodes);
    std::vector<int> perm = seededPermutation(1, 99, d.seed);
    perm.resize(n);
    return BST::fromKeys(perm);
}

// ----------------------------------------------------------------------------
// Shared "walk down the BST" mechanic: the player starts outside the vault,
// clicks the root, and then must always click the child in the direction of
// the key. Each room entered is one comparison = one alarm step.
// ----------------------------------------------------------------------------
struct Walker {
    int cur = -1;
    std::vector<int> trail;
    void reset() { cur = -1; trail.clear(); }
};

// returns: 1 moved correctly, 0 ignored (not adjacent), -1 wrong direction
int walk(const BST& t, Walker& w, int id, int key) {
    if (w.cur < 0) {
        if (!t.root() || id != t.root()->id) return 0;
        w.cur = id;
        w.trail.push_back(id);
        return 1;
    }
    TreeNode* c = t.find(w.cur);
    if (!c) return 0;
    TreeNode* want = key < c->value ? c->left : c->right;
    if (c->left && c->left->id == id) {
        if (want != c->left) return -1;
    } else if (c->right && c->right->id == id) {
        if (want != c->right) return -1;
    } else {
        return 0;
    }
    w.cur = id;
    w.trail.push_back(id);
    return 1;
}

int nextOnPath(const BST& t, const Walker& w, int key) {
    if (w.cur < 0) return t.root() ? t.root()->id : -1;
    TreeNode* c = t.find(w.cur);
    TreeNode* nx = key < c->value ? c->left : c->right;
    return nx ? nx->id : -1;
}

NodeDecor walkDecor(const Walker& w, int id) {
    NodeDecor d;
    for (int x : w.trail) if (x == id) d.mark = Mark::Visited;
    if (id == w.cur) d.mark = Mark::Current;
    return d;
}

// ============================================================================
// 2.1 Search heist  /  2.5 Boss: The Lazy Architect (sorted = true)
// ============================================================================
class BstSearchLevel : public LevelImpl<BstSearchLevel> {
    BST t;
    std::vector<int> targets;
    size_t ti = 0;
    Walker w;
    bool boss = false;
    double shrinkEvery = 0, shrinkDelay = 0, acc = 0;

public:
    explicit BstSearchLevel(const LevelDef& d) {
        def = d;
        boss = d.params.getBool("sorted", false);
        if (boss) {
            // deliveries arrive in sorted order -> corridor of height n
            int n = d.params.getInt("nodes", 12);
            t.setLog(&log);
            for (int i = 1; i <= n; ++i) t.insert(i * 5);
            targets = {d.params.getInt("target", (n - 1) * 5)};
            shrinkEvery = d.params.getDouble("shrinkEvery", 4.0);
            shrinkDelay = d.params.getDouble("shrinkDelay", 4.0);
            timed = true;
        } else {
            t = makeBST(d, 10);
            int rounds = d.params.getInt("targets", 3);
            // prefer deep rooms as targets
            std::vector<int> ids = t.preorder();
            std::mt19937 rng(d.seed + 17);
            int h = t.height();
            for (int r = 0; r < rounds; ++r) {
                for (int tries = 0; tries < 200; ++tries) {
                    int id = ids[rng() % ids.size()];
                    int k = t.find(id)->value;
                    bool dup = std::find(targets.begin(), targets.end(), k) != targets.end();
                    if (!dup && t.depthOf(id) + 1 >= (h + 1) / 2) { targets.push_back(k); break; }
                }
                if ((int)targets.size() <= r) targets.push_back(t.find(ids[r % ids.size()])->value);
            }
        }
        int opt = 0;
        for (int k : targets) opt += (int)t.searchPath(k).size();
        score.setOptimal(opt);
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }

    std::string objective() const override {
        return "Find the room holding treasure " + std::to_string(targets[std::min(ti, targets.size() - 1)]) +
               (boss ? " before the guards arrive!" : "");
    }
    std::vector<std::string> info() const override {
        std::vector<std::string> v = {
            "Target " + std::to_string(std::min(ti + 1, targets.size())) + "/" + std::to_string(targets.size()) +
                ": key " + std::to_string(targets[std::min(ti, targets.size() - 1)]),
            "Start at the entrance (root). Smaller keys are to the LEFT, larger to the RIGHT.",
            "Every room you enter is one comparison = +1 alarm."};
        if (boss) {
            v.push_back("Vault height: " + std::to_string(t.height()) + " rooms for " + std::to_string(t.count()) +
                        " keys (a corridor!)");
            v.push_back("Alarm capacity shrinks by 1 every " + std::to_string((int)shrinkEvery) + " s.");
        }
        return v;
    }
    NodeDecor decorate(int id) const override { return walkDecor(w, id); }

    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        int key = targets[ti];
        int r = walk(t, w, id, key);
        if (r == 0) { note(w.cur < 0 ? "Enter through the entrance (the root) first." : "You can only move to a child of your current room."); return; }
        if (r < 0) { penalty(1, 0, "Wrong way - compare the keys again."); return; }
        TreeNode* n = t.find(id);
        int res = key < n->value ? -1 : key > n->value ? 1 : 0;
        Event e;
        e.type = EventType::COMPARE; e.a = id; e.c = key; e.d = res;
        log.add(e);
        step();
        if (status != LevelStatus::Playing) return;
        if (res == 0) {
            addEvent(EventType::HIGHLIGHT_SUBTREE, id, -1, 0, 0, "result");
            if (++ti == targets.size()) {
                win(boss ? "You made it - barely. Inserting keys in sorted order turned the vault into a corridor "
                           "of height n, so every search costs O(n). The Architect's Wing fixes this with "
                           "self-balancing AVL trees: height stays O(log n)."
                         : "Every target found with BST search.");
                return;
            }
            note("Treasure " + std::to_string(key) + " stolen! Next target: " + std::to_string(targets[ti]));
            w.reset();
        } else if (!(res < 0 ? n->left : n->right)) {
            lose("Key " + std::to_string(key) + " is not in the vault.");
        }
    }
    void update(double dt) override {
        Level::update(dt);
        if (!boss || status != LevelStatus::Playing) return;
        if (elapsed < shrinkDelay) return;
        acc += dt;
        while (acc >= shrinkEvery) {
            acc -= shrinkEvery;
            score.capacity--;
            if (score.alarmFull()) lose("The alarm capacity ran out - the corridor was too long!");
        }
    }
    Hint hint() const override {
        int nx = nextOnPath(t, w, targets[ti]);
        return {nx >= 0 ? "Go to room " + std::to_string(t.find(nx)->value) + "." : "", {nx}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        int nx = nextOnPath(t, w, targets[ti]);
        if (nx < 0) return false;
        clickNode(nx);
        return true;
    }
};

// ============================================================================
// 2.2 Stash loot - BST insert
// ============================================================================
class BstInsertLevel : public LevelImpl<BstInsertLevel> {
    BST t;
    std::vector<int> keys;
    size_t ki = 0;
    Walker w;

public:
    explicit BstInsertLevel(const LevelDef& d) {
        def = d;
        t = makeBST(d, 8);
        int count = d.params.getInt("inserts", 3);
        std::vector<int> perm = seededPermutation(1, 99, d.seed + 99);
        BST sim = t;
        int opt = 0;
        for (int k : perm) {
            if ((int)keys.size() == count) break;
            if (sim.findKey(k)) continue;
            opt += (int)sim.searchPath(k).size();
            sim.insert(k);
            keys.push_back(k);
        }
        score.setOptimal(opt);
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    std::string objective() const override {
        return "Stash treasure " + std::to_string(keys[std::min(ki, keys.size() - 1)]) +
               ": walk down and click the empty slot where it belongs";
    }
    std::vector<std::string> info() const override {
        std::string q;
        for (size_t i = ki; i < keys.size(); ++i) q += std::to_string(keys[i]) + " ";
        return {"Loot to stash: " + q,
                "Walk from the root: go left if the key is smaller, right if larger.",
                "When the way is blocked by an empty slot, click that dashed slot."};
    }
    NodeDecor decorate(int id) const override { return walkDecor(w, id); }
    std::vector<GhostSlot> ghosts() const override {
        std::vector<GhostSlot> g;
        if (w.cur < 0 || status != LevelStatus::Playing) return g;
        TreeNode* c = t.find(w.cur);
        if (!c->left) g.push_back({c->id, 0});
        if (!c->right) g.push_back({c->id, 1});
        return g;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        int key = keys[ki];
        int r = walk(t, w, id, key);
        if (r == 0) { note(w.cur < 0 ? "Enter through the root first." : "Move to a child of your current room."); return; }
        if (r < 0) { penalty(1, 0, "Wrong way - compare the keys again."); return; }
        TreeNode* n = t.find(id);
        Event e;
        e.type = EventType::COMPARE; e.a = id; e.c = key; e.d = key < n->value ? -1 : 1;
        log.add(e);
        step();
    }
    void clickGhost(int pid, int side) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        if (pid != w.cur) { note("Walk to that room first."); return; }
        int key = keys[ki];
        int want = key < t.find(pid)->value ? 0 : 1;
        if (side != want) { penalty(1, 0, std::string("Key ") + std::to_string(key) + " belongs on the " + (want ? "right." : "left.")); return; }
        log.clear();
        t.insert(key);      // the model places it - must agree with the player's slot
        w.reset();
        if (++ki == keys.size()) { win("All loot stashed in sorted order."); return; }
        note("Stashed! Next: " + std::to_string(keys[ki]));
    }
    Hint hint() const override {
        int nx = nextOnPath(t, w, keys[ki]);
        if (nx >= 0) return {"Go to room " + std::to_string(t.find(nx)->value) + ".", {nx}};
        int want = keys[ki] < t.find(w.cur)->value ? 0 : 1;
        return {std::string("Click the empty ") + (want ? "right" : "left") + " slot of your room.", {w.cur}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        int nx = nextOnPath(t, w, keys[ki]);
        if (nx >= 0) { clickNode(nx); return true; }
        clickGhost(w.cur, keys[ki] < t.find(w.cur)->value ? 0 : 1);
        return true;
    }
};

// ============================================================================
// 2.3 Steal and collapse - BST delete (3 cases)
// ============================================================================
class BstDeleteLevel : public LevelImpl<BstDeleteLevel> {
    BST t;
    std::vector<int> keys;
    size_t ki = 0;
    Walker w;
    bool choosing = false;

public:
    explicit BstDeleteLevel(const LevelDef& d) {
        def = d;
        t = makeBST(d, 11);
        std::vector<int> cases = d.params["cases"].asIntList();
        if (cases.empty()) cases = {3, 1, 2};
        BST sim = t;
        std::mt19937 rng(d.seed + 5);
        int opt = 0;
        for (int c : cases) {
            std::vector<int> cand;
            for (int k : sim.sortedKeys()) if (sim.deleteCase(k) == c) cand.push_back(k);
            if (cand.empty()) for (int k : sim.sortedKeys()) cand.push_back(k);
            int k = cand[rng() % cand.size()];
            opt += (int)sim.searchPath(k).size() + 1;
            sim.remove(k);
            keys.push_back(k);
        }
        score.setOptimal(opt);
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    std::string objective() const override {
        return choosing ? "Which delete case applies to this room?"
                        : "Find treasure " + std::to_string(keys[std::min(ki, keys.size() - 1)]) + " and remove its room";
    }
    std::vector<std::string> info() const override {
        return {"Leaf: just unlink it.  One child: link the parent straight to the child.",
                "Two children: copy the inorder SUCCESSOR (min of right subtree) into the room,",
                "then delete the successor's old room."};
    }
    std::vector<std::string> buttons() const override {
        if (choosing) return {"Leaf", "One child", "Two children"};
        return {};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d = walkDecor(w, id);
        if (choosing && id == w.cur) { d.mark = Mark::Target; d.badge = "delete?"; d.badgeMark = Mark::Target; }
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing || choosing) return;
        int key = keys[ki];
        int r = walk(t, w, id, key);
        if (r == 0) { note(w.cur < 0 ? "Enter through the root first." : "Move to a child of your current room."); return; }
        if (r < 0) { penalty(1, 0, "Wrong way - compare the keys again."); return; }
        TreeNode* n = t.find(id);
        Event e;
        e.type = EventType::COMPARE; e.a = id; e.c = key; e.d = key < n->value ? -1 : key > n->value ? 1 : 0;
        log.add(e);
        step();
        if (n->value == key && status == LevelStatus::Playing) { choosing = true; note("Found it. Which case is this?"); }
    }
    void pressButton(const std::string& b) override {
        beginAction();
        if (!choosing || status != LevelStatus::Playing) return;
        int pick = b == "Leaf" ? 1 : b == "One child" ? 2 : b == "Two children" ? 3 : 0;
        if (!pick) return;
        int real = t.deleteCase(keys[ki]);
        if (pick != real) { penalty(1, 0, "That is not the right case - look at the room's children."); return; }
        step();
        if (status != LevelStatus::Playing) return;
        t.remove(keys[ki]);        // model emits COMPARE path, successor, SWAP_VALUE, UNLINK
        choosing = false;
        w.reset();
        if (++ki == keys.size()) { win("Three rooms collapsed, vault order intact."); return; }
        note("Room removed. Next: " + std::to_string(keys[ki]));
    }
    Hint hint() const override {
        if (choosing) {
            const char* names[] = {"", "Leaf", "One child", "Two children"};
            return {std::string("The case is: ") + names[t.deleteCase(keys[ki])], {w.cur}};
        }
        int nx = nextOnPath(t, w, keys[ki]);
        return {nx >= 0 ? "Go to room " + std::to_string(t.find(nx)->value) + "." : "", {nx}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        if (choosing) {
            const char* names[] = {"", "Leaf", "One child", "Two children"};
            pressButton(names[t.deleteCase(keys[ki])]);
            return true;
        }
        int nx = nextOnPath(t, w, keys[ki]);
        if (nx < 0) return false;
        clickNode(nx);
        return true;
    }
};

// ============================================================================
// 2.4 Range raid - range query with pruning
// ============================================================================
class RangeLevel : public LevelImpl<RangeLevel> {
    BST t;
    int lo = 0, hi = 0;
    std::vector<char> visited;
    std::vector<int> modelVisitOrder;

public:
    explicit RangeLevel(const LevelDef& d) {
        def = d;
        t = makeBST(d, 13);
        std::vector<int> keys = t.sortedKeys();
        int n = (int)keys.size();
        int a = d.params.getInt("fromRank", n / 3), b = d.params.getInt("toRank", n / 3 + 3);
        a = std::max(0, std::min(a, n - 1));
        b = std::max(a, std::min(b, n - 1));
        lo = keys[a] - (a > 0 ? std::max(1, (keys[a] - keys[a - 1]) / 2) : 1);
        hi = keys[b] + (b + 1 < n ? std::max(1, (keys[b + 1] - keys[b]) / 2) : 1);
        // model's pruned visit order = optimal number of rooms entered
        BST sim = t;
        EventLog l;
        sim.setLog(&l);
        int vis = 0;
        sim.rangeQuery(lo, hi, &vis);
        for (auto& e : l.events()) if (e.type == EventType::VISIT) modelVisitOrder.push_back(e.a);
        visited.assign(t.nextId(), 0);
        score.setOptimal(vis);
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    std::vector<std::string> buttons() const override { return {"Done"}; }
    std::string objective() const override {
        return "Steal every treasure in [" + std::to_string(lo) + ", " + std::to_string(hi) + "], then press Done";
    }
    std::vector<std::string> info() const override {
        int found = 0;
        for (int id : t.preorder()) if (visited[id] && t.find(id)->value >= lo && t.find(id)->value <= hi) ++found;
        return {"Values are hidden until you enter a room (enter from a visited room).",
                "Prune! If a room is < lo, its left subtree cannot hold loot; if > hi, its right cannot.",
                "Loot collected: " + std::to_string(found)};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        if (id >= (int)visited.size() || !visited[id]) {
            d.hideValue = true;
            d.mark = Mark::Hidden;
            if (status != LevelStatus::Playing) d.hideValue = false;
            return d;
        }
        int v = t.find(id)->value;
        d.mark = (v >= lo && v <= hi) ? Mark::Result : Mark::Visited;
        if (d.mark == Mark::Result) { d.badge = "loot"; d.badgeMark = Mark::Result; }
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        TreeNode* n = t.find(id);
        if (!n) return;
        if (visited[id]) { note("Already searched."); return; }
        if (n->parent && !visited[n->parent->id]) { note("You can only enter a room next to one you've visited."); return; }
        visited[id] = 1;
        step();
        addEvent(EventType::VISIT, id);
    }
    void pressButton(const std::string& b) override {
        if (b != "Done") return;
        beginAction();
        if (status != LevelStatus::Playing) return;
        for (int id : t.preorder()) {
            int v = t.find(id)->value;
            if (v >= lo && v <= hi && !visited[id]) { penalty(1, 0, "There is still loot in range you haven't found."); return; }
        }
        t.rangeQuery(lo, hi);      // model animation: greys out pruned subtrees
        win("Range raid complete. Grey rooms were safely skipped by pruning.");
    }
    Hint hint() const override {
        for (int id : modelVisitOrder)
            if (!visited[id]) return {"Search room highlighted next.", {id}};
        return {"All loot found - press Done.", {}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        for (int id : modelVisitOrder)
            if (!visited[id]) { clickNode(id); return true; }
        pressButton("Done");
        return true;
    }
};

} // namespace

std::unique_ptr<Level> createAct2Level(const LevelDef& d) {
    if (d.type == "bst_search") return std::make_unique<BstSearchLevel>(d);
    if (d.type == "bst_insert") return std::make_unique<BstInsertLevel>(d);
    if (d.type == "bst_delete") return std::make_unique<BstDeleteLevel>(d);
    if (d.type == "bst_range") return std::make_unique<RangeLevel>(d);
    return nullptr;
}
