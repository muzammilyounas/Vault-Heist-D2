// Act 1 - The Blueprint Wing (general binary tree)
#include <algorithm>
#include "LevelTypes.h"
#include "../model/Validator.h"

std::vector<int> seededPermutation(int lo, int hi, unsigned seed) {
    std::vector<int> v;
    for (int x = lo; x <= hi; ++x) v.push_back(x);
    std::mt19937 rng(seed);
    for (int i = (int)v.size() - 1; i > 0; --i) {          // Fisher-Yates
        int j = (int)(rng() % (unsigned)(i + 1));
        std::swap(v[i], v[j]);
    }
    return v;
}

std::string joinInts(const std::vector<int>& v, const std::string& sep) {
    std::string s;
    for (size_t i = 0; i < v.size(); ++i) s += (i ? sep : "") + std::to_string(v[i]);
    return s;
}

namespace {

BinaryTree makeTree(const LevelDef& d, int defNodes, unsigned salt = 0) {
    int n = d.params.getInt("nodes", defNodes);
    return BinaryTree::randomTree(n, d.seed + salt * 7919u, 1, 99);
}

// ============================================================================
// 1.1  Guard patrol - traversals
// ============================================================================
class TraversalLevel : public LevelImpl<TraversalLevel> {
    BinaryTree t;
    std::vector<std::string> orders;
    size_t round = 0, pos = 0;
    std::vector<int> expected, clicked;

    void startRound() {
        expected = t.traversal(orders[round]);
        pos = 0;
        clicked.clear();
    }

public:
    explicit TraversalLevel(const LevelDef& d) {
        def = d;
        t = makeTree(d, 7);
        orders = d.params["orders"].asStringList();
        if (orders.empty()) orders = {"preorder"};
        startRound();
        score.setOptimal(t.count() * (int)orders.size());
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }

    std::string objective() const override {
        return "Round " + std::to_string(round + 1) + "/" + std::to_string(orders.size()) +
               ": click the rooms in " + orders[std::min(round, orders.size() - 1)] + " order";
    }
    std::vector<std::string> info() const override {
        return {"Patrol rule: " + orders[std::min(round, orders.size() - 1)],
                "preorder = room, left, right   inorder = left, room, right",
                "postorder = left, right, room  levelorder = top to bottom, left to right",
                "Your route so far: " + joinInts(t.valuesOf(clicked))};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        for (size_t i = 0; i < clicked.size(); ++i)
            if (clicked[i] == id) { d.mark = Mark::Visited; d.badge = "#" + std::to_string(i + 1); }
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing || pos >= expected.size()) return;
        for (int c : clicked) if (c == id) { note("The guards already passed that room."); return; }
        if (id != expected[pos]) { penalty(1, 0, "Wrong room - that is not where the patrol goes next."); return; }
        step();
        addEvent(EventType::VISIT, id);
        clicked.push_back(id);
        if (++pos == expected.size()) {
            if (++round == orders.size()) { win("You predicted every patrol route."); return; }
            note("Route predicted! Next patrol: " + orders[round]);
            startRound();
        }
    }
    Hint hint() const override {
        if (pos >= expected.size()) return {"", {}};
        return {"The patrol goes to room " + std::to_string(t.find(expected[pos])->value) + " next.", {expected[pos]}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        clickNode(expected[pos]);
        return true;
    }
};

// ============================================================================
// 1.2  Decode the blueprint - reconstruction from traversals
// ============================================================================
class ReconstructLevel : public LevelImpl<ReconstructLevel> {
    std::vector<std::string> modes;
    size_t round = 0;
    BinaryTree hidden, built;          // built = model reconstruction (the slots)
    std::vector<int> pre, in, post, tokensLeft;
    std::vector<char> filled;

    void startRound() {
        hidden = makeTree(def, 7, (unsigned)round + 1);
        pre = hidden.valuesOf(hidden.preorder());
        in = hidden.valuesOf(hidden.inorder());
        post = hidden.valuesOf(hidden.postorder());
        built = modes[round] == "post_in" ? BinaryTree::buildFromPostIn(post, in) : BinaryTree::buildFromPreIn(pre, in);
        built.setLog(&log);
        filled.assign(built.nextId() + 1, 0);
        tokensLeft = in;
        std::mt19937 rng(def.seed + 31u * (unsigned)round);
        for (int i = (int)tokensLeft.size() - 1; i > 0; --i) std::swap(tokensLeft[i], tokensLeft[rng() % (i + 1)]);
    }

public:
    explicit ReconstructLevel(const LevelDef& d) {
        def = d;
        modes = d.params["modes"].asStringList();
        if (modes.empty()) modes = {"pre_in"};
        int n = d.params.getInt("nodes", 7);
        score.setOptimal(n * (int)modes.size());
        startRound();
    }
    void relink() override { built.setLog(&log); hidden.setLog(nullptr); }
    const BinaryTree* tree() const override { return &built; }
    std::vector<int> tokens() const override { return tokensLeft; }

    std::string objective() const override {
        return "Blueprint " + std::to_string(round + 1) + "/" + std::to_string(modes.size()) +
               ": drag each value token into its room";
    }
    std::vector<std::string> info() const override {
        std::vector<std::string> v;
        if (modes[std::min(round, modes.size() - 1)] == "post_in") v.push_back("Postorder: " + joinInts(post));
        else v.push_back("Preorder:  " + joinInts(pre));
        v.push_back("Inorder:   " + joinInts(in));
        v.push_back("Tip: the first preorder (last postorder) value is the root;");
        v.push_back("     it splits the inorder list into left and right subtrees.");
        return v;
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        if (id >= 0 && id < (int)filled.size() && filled[id]) d.mark = Mark::Done;
        else { d.hideValue = true; d.mark = Mark::Hidden; }
        return d;
    }
    void dropToken(int ti, int slot) override {
        beginAction();
        if (status != LevelStatus::Playing || ti < 0 || ti >= (int)tokensLeft.size()) return;
        TreeNode* n = built.find(slot);
        if (!n) return;
        if (filled[slot]) { note("That room is already decoded."); return; }
        int v = tokensLeft[ti];
        if (n->value != v) { penalty(1, 0, "Value " + std::to_string(v) + " does not belong in that room."); return; }
        filled[slot] = 1;
        tokensLeft.erase(tokensLeft.begin() + ti);
        step();
        addEvent(EventType::INSERT, slot, n->parent ? n->parent->id : -1, n->parent ? (n->parent->left == n ? 0 : 1) : -1);
        if (tokensLeft.empty()) {
            if (!built.isSameTree(hidden)) { lose("Internal error: reconstruction mismatch"); return; }
            if (++round == modes.size()) { win("The blueprint is decoded - the vault layout is yours."); return; }
            note("Blueprint decoded! Next one uses " + std::string(modes[round] == "post_in" ? "postorder" : "preorder") + " + inorder.");
            startRound();
        }
    }
    Hint hint() const override {
        for (int id : built.preorder())
            if (!filled[id]) return {"Room highlighted holds value " + std::to_string(built.find(id)->value) + ".", {id}};
        return {"", {}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        for (int id : built.preorder()) {
            if (filled[id]) continue;
            int v = built.find(id)->value;
            for (size_t i = 0; i < tokensLeft.size(); ++i)
                if (tokensLeft[i] == v) { dropToken((int)i, id); return true; }
        }
        return false;
    }
};

// ============================================================================
// 1.3  The alarm spreads from the leaves upward - heights + diameter
// ============================================================================
class HeightLevel : public LevelImpl<HeightLevel> {
    BinaryTree t;
    std::vector<char> answered;
    int sel = -1, phase = 0;

    bool childrenDone(const TreeNode* n) const {
        return (!n->left || answered[n->left->id]) && (!n->right || answered[n->right->id]);
    }

public:
    explicit HeightLevel(const LevelDef& d) {
        def = d;
        t = makeTree(d, 8);
        answered.assign(t.nextId(), 0);
        score.setOptimal(t.count() + 1);
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    int selected() const override { return sel; }
    bool wantsNumber() const override { return status == LevelStatus::Playing && (phase == 1 || sel >= 0); }
    std::string numberPrompt() const override {
        return phase == 1 ? "Diameter (edges):" : "Height of selected room:";
    }
    std::string objective() const override {
        return phase == 0 ? "Click a room whose children are done, type its height, press Enter"
                          : "All heights known - now enter the vault's diameter";
    }
    std::vector<std::string> info() const override {
        return {"Height = number of rooms on the longest path down (a leaf has height 1).",
                "Height(room) = 1 + max(height(left), height(right)) - postorder!",
                "Diameter = number of corridors (edges) on the longest path between two rooms."};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        if (id == sel) d.mark = Mark::Selected;
        if (id < (int)answered.size() && answered[id]) {
            d.mark = Mark::Done;
            d.badge = "h=" + std::to_string(t.heightOfId(id));
            d.badgeMark = Mark::Done;
        }
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing || phase != 0) return;
        TreeNode* n = t.find(id);
        if (!n) return;
        if (answered[id]) { note("You already measured that room."); return; }
        if (!childrenDone(n)) { note("The alarm spreads from the leaves: measure the rooms below first."); return; }
        sel = id;
        note("Type the height of room " + std::to_string(n->value) + " and press Enter.");
    }
    void enterNumber(int v) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        if (phase == 0) {
            if (sel < 0) { note("Select a room first."); return; }
            int h = t.heightOfId(sel);
            if (v != h) { penalty(1, 0, "Wrong height for that room."); return; }
            answered[sel] = 1;
            step();
            addEvent(EventType::UPDATE_HEIGHT, sel, -1, 0, h);
            sel = -1;
            bool all = true;
            for (int id : t.preorder()) if (!answered[id]) all = false;
            if (all) { phase = 1; note("Every room measured. What is the diameter (in corridors)?"); }
        } else {
            if (v != t.diameter()) { penalty(1, 0, "That is not the diameter."); return; }
            step();
            win("Diameter " + std::to_string(t.diameter()) + " - you know exactly how far the alarm can travel.");
        }
    }
    Hint hint() const override {
        if (phase == 1) return {"The diameter is " + std::to_string(t.diameter()) + " edges.", {}};
        for (int id : t.postorder())
            if (!answered[id])
                return {"Room " + std::to_string(t.find(id)->value) + " has height " + std::to_string(t.heightOfId(id)) + ".", {id}};
        return {"", {}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        if (phase == 1) { enterNumber(t.diameter()); return true; }
        for (int id : t.postorder())
            if (!answered[id]) { clickNode(id); enterNumber(t.heightOfId(id)); return true; }
        return false;
    }
};

// ============================================================================
// 1.4  Where two escape routes meet - LCA and path
// ============================================================================
class LcaLevel : public LevelImpl<LcaLevel> {
    BinaryTree t;
    int rounds = 2, round = 0, phase = 0, a = -1, b = -1, lcaId = -1;
    std::vector<int> path;
    size_t pathPos = 0;
    std::vector<int> pairs;      // a0 b0 a1 b1 ...

    void startRound() {
        a = pairs[2 * round];
        b = pairs[2 * round + 1];
        lcaId = t.lca(a, b);
        path = t.pathBetween(a, b);
        phase = 0;
        pathPos = 0;
    }

public:
    explicit LcaLevel(const LevelDef& d) {
        def = d;
        t = makeTree(d, 10);
        rounds = d.params.getInt("rounds", 2);
        // choose pairs whose path is at least 3 edges long (interesting meeting points)
        std::vector<int> ids = t.preorder();
        std::mt19937 rng(d.seed);
        int opt = 0;
        for (int r = 0; r < rounds; ++r) {
            int x = -1, y = -1;
            for (int tries = 0; tries < 500; ++tries) {
                x = ids[rng() % ids.size()];
                y = ids[rng() % ids.size()];
                if (x != y && t.pathBetween(x, y).size() >= 4 && t.lca(x, y) != x && t.lca(x, y) != y) break;
            }
            if (x == y) y = ids.back() == x ? ids.front() : ids.back();
            pairs.push_back(x);
            pairs.push_back(y);
            opt += 1 + (int)t.pathBetween(x, y).size();
        }
        score.setOptimal(opt);
        startRound();
        relink();
    }
    void relink() override { t.setLog(&log); }
    const BinaryTree* tree() const override { return &t; }
    std::string objective() const override {
        return phase == 0 ? "Click the room where the routes from A and B first meet (their LCA)"
                          : "Trace the escape path from A to B, one room at a time (start at A)";
    }
    std::vector<std::string> info() const override {
        std::string pl = phase == 1 ? std::to_string(pathPos ? pathPos - 1 : 0) : "-";
        return {"Pair " + std::to_string(round + 1) + "/" + std::to_string(rounds) + ":  A = " +
                    std::to_string(t.find(a)->value) + "   B = " + std::to_string(t.find(b)->value),
                "LCA = the deepest room that has both A and B below it (or is one of them).",
                "Path length so far: " + pl + " corridors"};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        if (id == a) { d.mark = Mark::Target; d.badge = "A"; d.badgeMark = Mark::Target; }
        if (id == b) { d.mark = Mark::Target; d.badge = "B"; d.badgeMark = Mark::Target; }
        if (phase == 1 && id == lcaId) { d.badge += d.badge.empty() ? "LCA" : "/LCA"; d.badgeMark = Mark::Result; }
        for (size_t i = 0; i < pathPos; ++i) if (path[i] == id) d.mark = Mark::Visited;
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        if (phase == 0) {
            if (id != lcaId) { penalty(1, 0, "Those routes do not meet there first."); return; }
            step();
            addEvent(EventType::HIGHLIGHT_SUBTREE, id, -1, 0, 0, "result");
            phase = 1;
            note("Correct meeting room! Now trace the path from A to B.");
            return;
        }
        if (id != path[pathPos]) { penalty(1, 0, "That room is not on the escape path."); return; }
        step();
        addEvent(EventType::VISIT, id);
        if (++pathPos == path.size()) {
            std::string len = std::to_string(path.size() - 1);
            if (++round == (int)rounds) { win("Escape routes mapped. Last path length: " + len + " corridors."); return; }
            note("Path traced: " + len + " corridors. Next pair!");
            startRound();
        }
    }
    Hint hint() const override {
        if (phase == 0) return {"The routes meet at room " + std::to_string(t.find(lcaId)->value) + ".", {lcaId}};
        return {"Next room on the path: " + std::to_string(t.find(path[pathPos])->value), {path[pathPos]}};
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        clickNode(phase == 0 ? lcaId : path[pathPos]);
        return true;
    }
};

// ============================================================================
// 1.5  Mirror the vault
// ============================================================================
class MirrorLevel : public LevelImpl<MirrorLevel> {
    BinaryTree original, t;
    std::vector<char> swapped;

    bool internal(const TreeNode* n) const { return n && (n->left || n->right); }
    bool needsSwap(const TreeNode* n) const { return internal(n) && !swapped[n->id]; }

public:
    explicit MirrorLevel(const LevelDef& d) {
        def = d;
        original = makeTree(d, 9);
        t = original;
        swapped.assign(t.nextId(), 0);
        int internalCount = 0;
        for (int id : t.preorder()) if (internal(t.find(id))) ++internalCount;
        score.setOptimal(internalCount);
        relink();
    }
    void relink() override { t.setLog(&log); original.setLog(nullptr); }
    const BinaryTree* tree() const override { return &t; }
    std::vector<std::string> buttons() const override { return {"Auto Mirror"}; }
    std::string objective() const override { return "Mirror the vault: swap each room's children, bottom-up"; }
    std::vector<std::string> info() const override {
        return {"mirror(room) = mirror(left); mirror(right); swap(left, right)",
                "Only rooms with children need a swap. Work from the bottom up.",
                "Original inorder: " + joinInts(original.valuesOf(original.inorder())),
                "Mirror inorder must be the reverse of it."};
    }
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        if (id < (int)swapped.size() && swapped[id]) { d.mark = Mark::Done; d.badge = "swapped"; d.badgeMark = Mark::Done; }
        return d;
    }
    void clickNode(int id) override {
        beginAction();
        if (status != LevelStatus::Playing) return;
        TreeNode* n = t.find(id);
        if (!n) return;
        if (!internal(n)) { penalty(1, 0, "A room without children has nothing to swap."); return; }
        if (swapped[id]) { penalty(1, 0, "Those children were already swapped."); return; }
        if (needsSwap(n->left) || needsSwap(n->right)) {
            penalty(1, 0, "Work bottom-up: mirror the rooms below first.");
            return;
        }
        t.swapChildren(id);
        swapped[id] = 1;
        step();
        if (t.isMirrorOf(original)) win("The vault is a perfect mirror image - the guards are lost.");
    }
    void pressButton(const std::string& b) override {
        if (b != "Auto Mirror") return;
        useHint();
        while (status == LevelStatus::Playing && autoStepNoClear()) {}
    }
    Hint hint() const override {
        for (int id : t.postorder())
            if (needsSwap(t.find(id))) return {"Swap the children of room " + std::to_string(t.find(id)->value) + ".", {id}};
        return {"", {}};
    }
    bool autoStepNoClear() {
        for (int id : t.postorder())
            if (needsSwap(t.find(id))) {
                EventLog keep = log;
                clickNode(id);
                for (auto& e : log.events()) keep.add(e);
                log = keep;
                return true;
            }
        return false;
    }
    bool autoStep() override {
        if (status != LevelStatus::Playing) return false;
        for (int id : t.postorder())
            if (needsSwap(t.find(id))) { clickNode(id); return true; }
        return false;
    }
};

} // namespace

std::unique_ptr<Level> createAct1Level(const LevelDef& d) {
    if (d.type == "traversal") return std::make_unique<TraversalLevel>(d);
    if (d.type == "reconstruct") return std::make_unique<ReconstructLevel>(d);
    if (d.type == "heights") return std::make_unique<HeightLevel>(d);
    if (d.type == "lca") return std::make_unique<LcaLevel>(d);
    if (d.type == "mirror") return std::make_unique<MirrorLevel>(d);
    return nullptr;
}
