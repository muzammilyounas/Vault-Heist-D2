// Act 3 - The Architect's Wing (AVL)
#include "../core/Algo.h"
#include "../core/Box.h"
#include <cmath>
#include <stdexcept>
#include "LevelTypes.h"
#include "../model/Serializer.h"
#include "../model/Validator.h"

namespace {

std::string signedInt(int v) { return (v > 0 ? "+" : "") + std::to_string(v); }

NodeDecor bfDecor(const AVLTree& t, int id) {
    NodeDecor d;
    int b = t.balanceFactor(id);
    d.badge = "bf=" + signedInt(b);
    d.badgeMark = (b > 1 || b < -1) ? Mark::Violation : (b == 0 ? Mark::Balanced : Mark::Warning);
    if (b > 1 || b < -1) d.mark = Mark::Violation;
    return d;
}

// The rotation(s) that repair the lowest unbalanced node, as (pivotId, 'L'/'R').
struct Move { int pivot; char dir; };
List<Move> repairMoves(const AVLTree& t, std::string* caseOut = nullptr) {
    int z = t.lowestUnbalanced();
    if (z < 0) return {};
    std::string c = t.caseAt(z);
    if (caseOut) *caseOut = c;
    TreeNode* n = t.find(z);
    if (c == "LL") return {{z, 'R'}};
    if (c == "RR") return {{z, 'L'}};
    if (c == "LR") return {Move{n->left->id, 'L'}, Move{z, 'R'}};
    return {Move{n->right->id, 'R'}, Move{z, 'L'}};      // RL
}

// Convert "drag child onto parent" into a rotation at the parent.
bool dragToMove(const AVLTree& t, int from, int to, Move& m) {
    TreeNode* c = t.find(from);
    if (!c || !c->parent || c->parent->id != to) return false;
    m.pivot = to;
    m.dir = c->parent->left == c ? 'R' : 'L';
    return true;
}

// ============================================================================
// 3.1 Read the badges - balance factors
// ============================================================================
class BadgeLevel : public LevelImpl<BadgeLevel> {
    AVLTree t;
    List<char> found, wrong;

public:
    explicit BadgeLevel(const LevelDef& d) {
        def = d;
        int n = d.params.getInt("nodes", 11), need = d.params.getInt("minUnbalanced", 3);
        for (unsigned s = d.seed;; s += 101) {
            List<int> perm = seededPermutation(1, 99, s);
            perm.resize(n);
            t = AVLTree::fromKeys(perm, false);
            if ((int)t.unbalancedNodes().size() >= need) break;
        }
        found.assign(t.nextId(), 0);
        wrong.assign(t.nextId(), 0);
        score.setOptimal((int)t.unbalancedNodes().size());
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    bool showHeights() const override { return true; }
    std::string objective() const override { return "Click every UNBALANCED room (|balance factor| > 1)"; }
    List<std::string> info() const override {
        return {"Each badge shows the room's balance factor bf = height(left) - height(right).",
                "Heights count rooms (leaf = 1, empty = 0). Allowed: -1, 0, +1 (green/yellow); red = violation.",
                "Unbalanced rooms found: " + std::to_string(countOf(found, (char)1)) + "/" +
                    std::to_string(score.optimal)};
    }
    NodeDecor decorate(int id) const override {
        // Spec 3.3 (level 3.1): every room shows a badge - green for -1/0/+1
        // (yellow marks the +/-1 warning, see colour code 6.3), red for a violation.
        NodeDecor d = bfDecor(t, id);
        if (!found[id] && d.mark == Mark::Violation) d.mark = Mark::None;   // room turns red once flagged
        if (found[id]) d.mark = Mark::Violation;
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing || !t.find(id)) return;
        if (found[id]) { note("Already flagged."); return; }
        int b = t.balanceFactor(id);
        if (b >= -1 && b <= 1) {
            wrong[id] = 1;
            penalty(1, 0, "Room " + std::to_string(t.find(id)->value) + " is fine: bf = " + signedInt(b));
            return;
        }
        found[id] = 1;
        step();
        addEvent(EventType::BALANCE_ALERT, id, -1, b);
        if (countOf(found, (char)1) == score.optimal)
            win("Every violation flagged. Time to learn how to fix them.");
    }
    Hint hint() const override {
        for (int id : t.unbalancedNodes()) if (!found[id]) return {"This room is unbalanced.", {id}};
        return {"", {}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        for (int id : t.unbalancedNodes()) if (!found[id]) { clickNode(id); return true; }
        return false;
    }
};

// ============================================================================
// 3.2 / 3.3 Manual repair - single (LL/RR) and double (LR/RL) rotations
// ============================================================================
class RotationLevel : public LevelImpl<RotationLevel> {
    AVLTree t;
    List<std::string> cases;
    size_t si = 0;
    bool dbl = false, caseKnown = false;
    std::string curCase;
    List<Move> expected;
    size_t mi = 0;
    int sel = -1;
    List<int> pool;
    size_t poolPos = 0;

    void nextScenario() {
        // insert (without balancing) a key that triggers exactly the wanted case
        std::string want = cases[si];
        int pick = -1;
        for (int round = 0; round < 50 && pick < 0; ++round) {
            for (size_t i = 0; i < pool.size(); ++i) {
                int k = pool[(poolPos + i) % pool.size()];
                if (t.findKey(k)) continue;
                if (t.predictInsert(k) == want) { pick = k; poolPos = (poolPos + i + 1) % pool.size(); break; }
            }
            if (pick >= 0) break;
            // e.g. a perfect tree cannot be unbalanced by one insert: add a
            // balanced filler delivery and look again
            for (int k : pool)
                if (!t.findKey(k) && t.predictInsert(k) == "None") { t.insert(k); break; }
        }
        if (pick < 0)   // fall back to any key that unbalances the vault
            for (int k : pool)
                if (!t.findKey(k) && t.predictInsert(k) != "None") { pick = k; break; }
        t.insert(pick);
        expected = repairMoves(t, &curCase);
        int z = t.lowestUnbalanced();
        addEvent(EventType::BALANCE_ALERT, z, -1, t.balanceFactor(z));
        mi = 0;
        caseKnown = !dbl;
        sel = -1;
    }

public:
    explicit RotationLevel(const LevelDef& d) {
        def = d;
        dbl = d.params.getBool("double", false);
        cases = d.params["cases"].asStringList();
        if (cases.empty()) cases = dbl ? List<std::string>{"LR", "RL"} : List<std::string>{"LL", "RR"};
        List<int> perm = seededPermutation(1, 99, d.seed);
        perm.resize(d.params.getInt("nodes", 6));
        t = AVLTree::fromKeys(perm, true);
        t.autoBalance = false;
        pool = seededPermutation(1, 99, d.seed + 3);
        score.setOptimal((int)cases.size() * (dbl ? 3 : 1));
        relink();
        nextScenario();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    bool allowsDrag() const override { return true; }
    int selected() const override { return sel; }
    std::string objective() const override {
        if (!caseKnown) return "Identify the imbalance case: LL, RR, LR or RL";
        return "Repair the red room: drag a child onto its parent to rotate it up";
    }
    List<std::string> info() const override {
        List<std::string> v = {
            "Repair " + std::to_string(minOf(si + 1, cases.size())) + "/" + std::to_string(cases.size()),
            "Drag a child onto its parent (or select the pivot and use the buttons).",
            "LL: rotate right at z.   RR: rotate left at z."};
        if (dbl) v.push_back("LR: rotate left at z.left, then right at z.  RL: right at z.right, then left at z.");
        if (caseKnown && dbl) v.push_back("Case: " + curCase + "  - rotation " + std::to_string(mi + 1) + "/2");
        return v;
    }
    List<std::string> buttons() const override {
        if (!caseKnown) return {"LL", "RR", "LR", "RL"};
        return {"Rotate Left", "Rotate Right"};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d = bfDecor(t, id);
        if (id == sel) d.mark = Mark::Selected;
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        sel = (sel == id) ? -1 : id;
        if (sel >= 0) note("Pivot selected - choose Rotate Left or Rotate Right.");
    }
    void attempt(Move m) {
        if (status != LevelStatus::Playing) return;
        if (!caseKnown) { note("First identify the case with the LL / RR / LR / RL buttons."); return; }
        const Move& e = expected[mi];
        if (m.pivot != e.pivot || m.dir != e.dir) {
            penalty(2, 50, "Wrong rotation - that does not repair the " + curCase + " case.");
            return;
        }
        bool ok = m.dir == 'L' ? t.rotateLeftAt(m.pivot, curCase) : t.rotateRightAt(m.pivot, curCase);
        if (!ok) return;
        step();
        sel = -1;
        if (status != LevelStatus::Playing) return;
        if (++mi < expected.size()) { note("First rotation done - one more."); return; }
        if (!Validator::checkAVL(t).ok) { lose("Validator: tree invalid after rotation"); return; }
        if (++si == cases.size()) { win("The vault is balanced again. You are a master architect."); return; }
        note(curCase + " repaired! A new delivery arrives...");
        nextScenario();
    }
    void dragNode(int from, int to) override {
        beginAction();
        Move m;
        if (!dragToMove(t, from, to, m)) { note("Drag a room onto its own parent to rotate it up."); return; }
        attempt(m);
    }
    void pressButton(const std::string& b) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        if (b == "LL" || b == "RR" || b == "LR" || b == "RL") {
            if (caseKnown) return;
            if (b != curCase) { penalty(2, 50, "Wrong case - compare the heavy side of z and of its child."); return; }
            caseKnown = true;
            step();
            note("Correct: " + curCase + ". Now perform the two rotations.");
            return;
        }
        if (sel < 0) { note("Select the pivot room first."); return; }
        attempt({sel, b == "Rotate Left" ? 'L' : 'R'});
    }
    Hint hint() const override {
        if (!caseKnown) return {"The case is " + curCase + ".", {t.lowestUnbalanced()}};
        const Move& m = expected[mi];
        return {std::string("Rotate ") + (m.dir == 'L' ? "LEFT" : "RIGHT") + " at room " +
                    std::to_string(t.find(m.pivot)->value) + ".",
                {m.pivot}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        if (!caseKnown) { pressButton(curCase); return true; }
        beginAction();
        attempt(expected[mi]);
        return true;
    }
};

// ============================================================================
// 3.4 Auto mode and prediction
// ============================================================================
class PredictLevel : public LevelImpl<PredictLevel> {
    AVLTree t;
    List<int> keys;
    size_t ki = 0;

public:
    explicit PredictLevel(const LevelDef& d) {
        def = d;
        List<int> perm = seededPermutation(1, 99, d.seed);
        perm.resize(d.params.getInt("nodes", 5));
        t = AVLTree::fromKeys(perm, true);
        List<std::string> want = d.params["cases"].asStringList();
        if (want.empty()) want = {"None", "LL", "RR", "LR", "RL", "None"};
        AVLTree sim = t;
        List<int> pool = seededPermutation(1, 99, d.seed + 11);
        for (auto& c : want) {
            int pick = -1;
            // Some shapes cannot produce a given case with one insert (e.g. a perfect
            // tree). Then add a quiet "None" delivery and try again, so every case in
            // the level file really appears, in order.
            for (int attempt = 0; attempt < 30 && pick < 0; ++attempt) {
                for (int k : pool) if (!sim.findKey(k) && sim.predictInsert(k) == c) { pick = k; break; }
                if (pick >= 0) break;
                int filler = -1;
                for (int k : pool) if (!sim.findKey(k) && sim.predictInsert(k) == "None") { filler = k; break; }
                if (filler < 0) break;
                sim.insert(filler);
                keys.push_back(filler);
            }
            if (pick < 0) for (int k : pool) if (!sim.findKey(k)) { pick = k; break; }
            sim.insert(pick);
            keys.push_back(pick);
        }
        score.setOptimal((int)keys.size());
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    std::string objective() const override {
        return "Predict what inserting " + std::to_string(keys[minOf(ki, keys.size() - 1)]) + " will do";
    }
    List<std::string> info() const override {
        std::string q;
        for (size_t i = ki; i < keys.size(); ++i) q += std::to_string(keys[i]) + " ";
        return {"Upcoming deliveries: " + q, "The vault now repairs itself. Will this insert need a rotation?",
                "Wrong prediction: +2 alarm, -50 points."};
    }
    List<std::string> buttons() const override { return {"None", "LL", "RR", "LR", "RL"}; }
    NodeDecor decorate(int id) const override { return bfDecor(t, id); }
    void pressButton(const std::string& b) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        std::string actual = t.predictInsert(keys[ki]);
        step();
        if (b != actual) penalty(2, 50, "Wrong prediction - it was " + actual + ".");
        else note("Correct: " + actual + "!");
        if (status != LevelStatus::Playing) return;
        t.insert(keys[ki]);             // animated insert + automatic rebalancing
        if (++ki == keys.size()) win("You can read an AVL tree's mind.");
    }
    Hint hint() const override { return {"It will be: " + t.predictInsert(keys[ki]), {}}; }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        pressButton(t.predictInsert(keys[ki]));
        return true;
    }
};

// ============================================================================
// 3.5 Boss: order-statistic heist (subtreeSize, kth, rank)
// ============================================================================
class KthLevel : public LevelImpl<KthLevel> {
    AVLTree t;
    List<int> ks;        // k-th MOST valuable
    size_t ri = 0;
    int cur = -1;
    List<int> trail, path;
    int sizeChecks = 0;
    bool sizesOk = true;
    List<int> deliveries;

    int target() const { return t.kth(t.count() - ks[ri] + 1); }
    void startRound() { cur = -1; trail.clear(); path = t.kthPath(t.count() - ks[ri] + 1); }

public:
    explicit KthLevel(const LevelDef& d) {
        def = d;
        t.setLog(&log);
        List<int> perm = seededPermutation(1, 99, d.seed);
        perm.resize(d.params.getInt("nodes", 15));
        for (int k : perm) {               // animated build; boss validates sizes after every rotation
            long long before = t.rotations;
            t.insert(k);
            if (t.rotations != before) { ++sizeChecks; sizesOk = sizesOk && Validator::checkAVL(t).ok; }
        }
        ks = d.params["ks"].asIntList();
        if (ks.empty()) ks = {3, 7};
        deliveries = d.params["deliveries"].asIntList();
        // optimal: sum of kth paths, simulating deliveries between rounds
        AVLTree sim = t;
        sim.setLog(nullptr);
        int opt = 0;
        for (size_t r = 0; r < ks.size(); ++r) {
            opt += (int)sim.kthPath(sim.count() - ks[r] + 1).size();
            if (r < deliveries.size()) sim.insert(deliveries[r]);
        }
        score.setOptimal(opt);
        startRound();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    bool showHeights() const override { return true; }
    List<std::string> buttons() const override { return {"Steal here"}; }
    std::string objective() const override {
        int k = ks[minOf(ri, ks.size() - 1)];
        return "Steal the " + std::to_string(k) + (k == 1 ? "st" : k == 2 ? "nd" : k == 3 ? "rd" : "th") +
               " most valuable treasure in O(log n) steps";
    }
    List<std::string> info() const override {
        return {"Badges show subtree SIZE. k-th largest = (n - k + 1)-th smallest.  n = " + std::to_string(t.count()),
                "At a room: r = size(left) + 1. If target == r steal here; smaller: go left;",
                "larger: go right and subtract r from the target rank.",
                "Boss audit: sizes validated after " + std::to_string(sizeChecks) + " rotation(s): " +
                    (sizesOk ? "all correct" : "WRONG SIZE FLAGGED")};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        d.badge = "s=" + std::to_string(t.find(id)->size);
        d.badgeMark = Mark::Balanced;
        for (int x : trail) if (x == id) d.mark = Mark::Visited;
        if (id == cur) d.mark = Mark::Current;
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        size_t pos = trail.size();
        bool adjacent = cur < 0 ? (id == t.root()->id)
                                : (t.find(cur)->left && t.find(cur)->left->id == id) ||
                                      (t.find(cur)->right && t.find(cur)->right->id == id);
        if (!adjacent) { note(cur < 0 ? "Start at the entrance (root)." : "Move to a child of your current room."); return; }
        if (pos >= path.size() || path[pos] != id) { penalty(1, 0, "Wrong way - use the subtree sizes."); return; }
        cur = id;
        trail.push_back(id);
        step();
        addEvent(EventType::VISIT, id);
    }
    void pressButton(const std::string& b) override {
        if (b != "Steal here") return;
        beginAction();
        if (status != LevelStatus::Playing) return;
        if (cur != target()) { penalty(1, 0, "That is not the treasure you are after."); return; }
        addEvent(EventType::HIGHLIGHT_SUBTREE, cur, -1, 0, 0, "result");
        int stolen = t.find(cur)->value;
        if (++ri == ks.size()) { win("Order statistics mastered: kth in O(log n) using subtree sizes."); return; }
        if (ri - 1 < deliveries.size()) {
            long long before = t.rotations;
            t.insert(deliveries[ri - 1]);
            if (t.rotations != before) { ++sizeChecks; sizesOk = sizesOk && Validator::checkAVL(t).ok; }
        }
        note("Stole " + std::to_string(stolen) + "! A new delivery arrived - sizes re-validated.");
        startRound();
    }
    Hint hint() const override {
        if (cur == target()) return {"You are there - press Steal here.", {cur}};
        size_t pos = trail.size();
        return {"Go to the highlighted room.", {pos < path.size() ? path[pos] : -1}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        if (cur == target()) { pressButton("Steal here"); return true; }
        clickNode(path[trail.size()]);
        return true;
    }
};

// ============================================================================
// Endless survival: keep an AVL valid under a stream of inserts/deletes
// ============================================================================
class EndlessLevel : public LevelImpl<EndlessLevel> {
public:
    AVLTree t;
    unsigned seed = 1;
    int ops = 0;
    double interval = 6, minInterval = 1.5, ramp = 0.93, timer = 0;
    int sel = -1;

    explicit EndlessLevel(const LevelDef& d) {
        def = d;
        seed = d.seed;
        interval = d.params.getDouble("interval", 6.0);
        minInterval = d.params.getDouble("minInterval", 1.5);
        ramp = d.params.getDouble("ramp", 0.93);
        List<int> perm = seededPermutation(1, 199, seed);
        perm.resize(d.params.getInt("nodes", 5));
        t = AVLTree::fromKeys(perm, true);
        t.autoBalance = false;
        init();
    }
    EndlessLevel(const LevelDef& d, const EndlessSave& s) : EndlessLevel(d) {
        seed = s.seed;
        ops = s.ops;
        elapsed = s.elapsed;
        if (s.interval > 0) interval = s.interval;
        int nid = 0;
        TreeNode* r = Serializer::deserializeValues(s.tree, nid);
        t.adopt(r, nid);              // heights and sizes are recomputed, not stored
        if (!Validator::checkBST(t).ok) throw std::runtime_error("saved endless tree is not a valid BST");
        init();
    }
    void init() {
        timed = true;
        hintsAllowed = true;
        score.setOptimal(1000000);    // no alarm meter in endless mode
        relink();
    }
    bool isEndless() const override { return true; }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    bool allowsDrag() const override { return true; }
    int selected() const override { return sel; }
    List<std::string> buttons() const override { return {"Rotate Left", "Rotate Right"}; }
    int finalScore() const override { return (int)(elapsed * 10) + 50 * ops; }
    std::string objective() const override {
        return "Survive! Keep every badge green or yellow. Next delivery in " +
               std::to_string((int)std::ceil(interval - timer)) + " s";
    }
    List<std::string> info() const override {
        return {"Survival: " + std::to_string((int)elapsed) + " s   Operations survived: " + std::to_string(ops),
                "Score: " + std::to_string(finalScore()) + "   Rate: one operation every " +
                    std::to_string(interval).substr(0, 4) + " s",
                "If a delivery arrives while a room is red, the vault collapses."};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d = bfDecor(t, id);
        if (id == sel) d.mark = Mark::Selected;
        return d;
    }
    void applyOp() {
        Rng rng(seed * 7919u + (unsigned)ops);
        int n = t.count();
        bool del = n > 6 && rng() % 3 == 0;
        log.clear();
        ++logVersion;
        if (del) {
            List<int> keys = t.sortedKeys();
            t.remove(keys[rng() % keys.size()]);
        } else {
            for (int tries = 0; tries < 400; ++tries) {
                int k = 1 + (int)(rng() % 199);
                if (!t.findKey(k)) { t.insert(k); break; }
            }
        }
        ++ops;
    }
    void update(double dt) override {
        if (status != LevelStatus::Playing) return;
        Level::update(dt);
        timer += dt;
        if (timer >= interval) {
            timer = 0;
            if (!t.isBalanced()) { lose("A delivery arrived while the vault was unbalanced - it collapsed!"); return; }
            applyOp();
            interval = maxOf(minInterval, interval * ramp);
        }
    }
    void rotate(int pivot, char dir) {
        if (status != LevelStatus::Playing) return;
        bool ok = dir == 'L' ? t.rotateLeftAt(pivot) : t.rotateRightAt(pivot);
        if (!ok) { note("That rotation is impossible here."); return; }
        sel = -1;
        if (!Validator::checkBST(t).ok) lose("Validator: BST order broken");
    }
    void clickNode(int id) override { beginAction(); sel = (sel == id) ? -1 : id; }
    void dragNode(int from, int to) override {
        beginAction();
        Move m;
        if (!dragToMove(t, from, to, m)) { note("Drag a room onto its own parent."); return; }
        rotate(m.pivot, m.dir);
    }
    void pressButton(const std::string& b) override {
        beginAction();
        if (sel < 0) { note("Select a pivot room first."); return; }
        rotate(sel, b == "Rotate Left" ? 'L' : 'R');
    }
    Hint hint() const override {
        auto mv = repairMoves(t);
        if (mv.empty()) return {"All balanced - wait for the next delivery.", {}};
        return {std::string("Rotate ") + (mv[0].dir == 'L' ? "LEFT" : "RIGHT") + " at room " +
                    std::to_string(t.find(mv[0].pivot)->value),
                {mv[0].pivot}};
    }
    bool autoStep() override {
        auto mv = repairMoves(t);
        if (mv.empty() || status != LevelStatus::Playing) return false;
        beginAction();
        // commit to the whole repair (both halves of LR / RL): re-planning between
        // them could undo the first rotation
        for (auto& m : mv) rotate(m.pivot, m.dir);
        return true;
    }
};

} // namespace

Box<Level> createAct3Level(const LevelDef& d) {
    if (d.type == "avl_badges") return makeBox<BadgeLevel>(d);
    if (d.type == "avl_rotate") return makeBox<RotationLevel>(d);
    if (d.type == "avl_predict") return makeBox<PredictLevel>(d);
    if (d.type == "avl_kth") return makeBox<KthLevel>(d);
    if (d.type == "endless") return makeBox<EndlessLevel>(d);
    return nullptr;
}

Box<Level> createEndlessFromSave(const LevelDef& d, const EndlessSave& s) {
    return makeBox<EndlessLevel>(d, s);
}

bool endlessState(const Level& l, EndlessSave& out) {
    auto e = dynamic_cast<const EndlessLevel*>(&l);
    if (!e) return false;
    out.tree = Serializer::serializeValues(e->t.root());
    out.seed = e->seed;
    out.ops = e->ops;
    out.elapsed = e->elapsed;
    out.interval = e->interval;
    return true;
}
