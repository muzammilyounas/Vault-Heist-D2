// Sandbox: free-form tree / heap editor exposing every operation (Section 6.1)
#include "../core/Algo.h"
#include "../core/Box.h"
#include <cmath>
#include "../game/LevelTypes.h"
#include "../model/Serializer.h"
#include "../model/Validator.h"
#include "App.h"
#include "Theme.h"
#include "Building.h"
#include "Cartoon.h"
#include "Dungeon.h"

namespace {

struct Kind { static constexpr int Binary = 0, BST = 1, AVL = 2, Heap = 3; };   // no enums
const char* kindName(int k) { return k == Kind::Binary ? "Binary" : k == Kind::BST ? "BST" : k == Kind::AVL ? "AVL" : "MaxHeap"; }

class SandboxScreen : public Screen, public DecorSource {
public:
    const char* pageName() const override { return "Sandbox"; }
    bool graphInsideView() const override { return canvas.graphInside(lastPositions); }
    float canvasZoom() const override { return canvas.zoom; }
    bool ownsClickSound() const override { return canvasRect().contains(app.mouse); }
private:
    size_t lastAnimIdx = (size_t)-1;
    double frameDt = 1.0 / 60.0;
    BuildingBackground building_;   // animated building with patrollers behind the tree / heap
    int kind = Kind::BST;
    BinaryTree bt;
    BST bst;
    AVLTree avl;
    MaxHeap heap;
    EventLog log;
    AnimationController anim;
    Canvas canvas;
    List<std::string> history;
    List<Button> typeButtons, opButtons, toolButtons;
    TextBox input;
    int sel = -1, sel2 = -1, hoverId = -1;
    bool fitted = false;
    List<NodePos> lastPositions;
    List<sf::FloatRect> cellRects;
    Rng rng{20261116ULL};
    double clockT = 0;
    Slider speedSlider;
    std::string status;

    BinaryTree* tree() {
        switch (kind) {
            case Kind::Binary: return &bt;
            case Kind::BST: return &bst;
            case Kind::AVL: return &avl;
            default: return nullptr;
        }
    }
    const BinaryTree* tree() const { return const_cast<SandboxScreen*>(this)->tree(); }

    sf::FloatRect rightPanel() const { auto s = app.size(); return {s.x - 400.f, 10.f, 390.f, s.y - 20.f}; }
    sf::FloatRect bottomPanel() const { auto s = app.size(); return {10.f, s.y - 210.f, s.x - 420.f, 200.f}; }
    sf::FloatRect canvasRect() const {
        auto s = app.size();
        float h = s.y - 280.f - (kind == Kind::Heap ? 120.f : 0.f);
        return {10.f, 50.f, s.x - 420.f, h};
    }

    Frame liveFrame() const {
        Frame f;
        if (kind == Kind::Heap) {
            f.heap = true;
            f.arr = heap.data();
            f.heapSize = heap.heapSize();
            f.snap = TreeSnap::fromHeap(f.arr, f.heapSize);
        } else {
            f.snap = TreeSnap::fromTree(tree());
        }
        return f;
    }

    // run an operation and animate its events
    template <class F>
    void run(F f) {
        std::string before = tree() ? Serializer::serializeIds(tree()->root()) : "";
        List<int> ba = heap.data();
        int bh = heap.heapSize();
        log.clear();
        f();
        if (!log.empty()) {
            if (kind == Kind::Heap) anim.loadHeap(ba, bh, log.events());
            else anim.loadTree(before, log.events());
            anim.speed = app.save.speed;
        }
        validate();
        if (sel >= 0 && kind != Kind::Heap && !tree()->find(sel)) sel = -1;
        if (sel2 >= 0 && kind != Kind::Heap && !tree()->find(sel2)) sel2 = -1;
    }

    void say(const std::string& s) { history.push_back("> " + s); if (history.size() > 300) history.erase(history.begin()); }

    void validate() {
        ValidationResult v;
        switch (kind) {
            case Kind::Binary: v = Validator::checkStructure(bt); break;
            case Kind::BST: v = Validator::checkBST(bst); v.merge(Validator::checkAugmentation(bst)); break;
            case Kind::AVL: v = Validator::checkAVL(avl); break;
            case Kind::Heap: v = Validator::checkHeap(heap); break;
        }
        status = v.ok ? "Validator: all invariants hold" : "Validator: " + v.summary();
    }

    int num(int idx, int def) const {
        auto v = input.ints();
        return idx < (int)v.size() ? v[idx] : def;
    }
    bool hasNum() const { return !input.ints().empty(); }

    void emitVisits(const List<int>& ids, const std::string& name) {
        for (int id : ids) { Event e; e.type = EventType::VISIT; e.a = id; log.add(e); }
        Event d;
        d.type = EventType::DONE;
        d.text = name + ": " + joinInts(tree()->valuesOf(ids));
        log.add(d);
        say(d.text);
    }

    void randomFill() {
        int n = num(0, 10);
        if (n < 1) n = 1;
        if (n > 200) n = 200;
        unsigned seed = (unsigned)rng();
        List<int> keys = seededPermutation(1, maxOf(99, 3 * n), seed);
        keys.resize(n);
        switch (kind) {
            case Kind::Binary: bt = BinaryTree::randomTree(n, seed, 1, maxOf(99, 3 * n)); break;
            case Kind::BST: bst = BST::fromKeys(keys); break;
            case Kind::AVL: { bool ab = avl.autoBalance; avl = AVLTree::fromKeys(keys, true); avl.autoBalance = ab; break; }
            case Kind::Heap: heap.load(keys); say("random (unordered) array - try Build Max Heap"); break;
        }
        relink();
        anim.clear();
        sel = sel2 = -1;
        fitted = false;
        validate();
        say("random " + std::string(kindName(kind)) + " with " + std::to_string(n) + " elements");
    }

    void relink() { bt.setLog(&log); bst.setLog(&log); avl.setLog(&log); heap.setLog(&log); }

    void op(const std::string& id) {
        BinaryTree* t = tree();
        if (id == "Random") { randomFill(); return; }
        if (id == "Clear") {
            bt.clear(); bst.clear(); avl.clear(); heap.load({});
            anim.clear(); sel = sel2 = -1; validate(); say("cleared");
            return;
        }
        if (id == "Fit") { fitted = false; return; }
        // ---------------- general binary tree
        if (kind == Kind::Binary) {
            if (id == "Add Left" || id == "Add Right") {
                int v = num(0, 1 + (int)(rng() % 99));
                run([&] {
                    if (bt.empty()) bt.addRoot(v);
                    else if (sel < 0) say("select a parent room first");
                    else if (bt.addChild(sel, id == "Add Left" ? 0 : 1, v) < 0) say("that slot is taken");
                });
            } else if (id == "Preorder") run([&] { emitVisits(t->preorderIterative(), "preorder"); });
            else if (id == "Inorder") run([&] { emitVisits(t->inorderIterative(), "inorder"); });
            else if (id == "Postorder") run([&] { emitVisits(t->postorderIterative(), "postorder"); });
            else if (id == "Level order") run([&] { emitVisits(t->levelOrder(), "level order"); });
            else if (id == "Mirror") run([&] { bt.mirror(); say("mirrored (symmetric: " + std::string(bt.isSymmetric() ? "yes" : "no") + ")"); });
            else if (id == "Height") say("height = " + std::to_string(t->height()) + " (nodes on longest path)");
            else if (id == "Diameter") say("diameter = " + std::to_string(t->diameter()) + " edges");
            else if (id == "LCA") {
                if (sel < 0 || sel2 < 0) { say("select two rooms (click A, then B)"); return; }
                run([&] {
                    auto p = t->pathBetween(sel2, sel);
                    emitVisits(p, "path");
                    say("LCA = " + std::to_string(t->find(t->lca(sel2, sel))->value) + ", path length " + std::to_string(p.size() - 1));
                });
            } else if (id == "Rebuild") {
                auto pre = t->valuesOf(t->preorder()), in = t->valuesOf(t->inorder());
                try {
                    BinaryTree r = BinaryTree::buildFromPreIn(pre, in);
                    say(std::string("rebuilt from preorder + inorder: ") + (r.isSameTree(bt) ? "identical" : "DIFFERENT"));
                    bt = r;
                    relink();
                    anim.clear();
                } catch (const std::exception& e) { say(std::string("cannot rebuild: ") + e.what()); }
            }
            return;
        }
        // ---------------- BST and AVL
        if (kind == Kind::BST || kind == Kind::AVL) {
            BST& b = kind == Kind::BST ? bst : static_cast<BST&>(avl);
            if (id == "Insert") {
                if (!hasNum()) { say("type a key (or several) first"); return; }
                auto keys = input.ints();
                if (keys.size() > 8) log.enabled = false;            // bulk insert: no per-step animation
                run([&] { for (int k : keys) if (b.insert(k) < 0) say("duplicate " + std::to_string(k) + " rejected"); });
                log.enabled = true;
                if (kind == Kind::AVL) say("last rebalance case: " + avl.lastCase);
            } else if (id == "Delete") {
                int k = hasNum() ? num(0, 0) : (sel >= 0 ? t->find(sel)->value : -1);
                const char* cases[] = {"missing", "leaf", "one child", "two children"};
                int c = b.deleteCase(k);
                run([&] { b.remove(k); });
                say("delete " + std::to_string(k) + ": case " + cases[c]);
            } else if (id == "Search") {
                int k = num(0, 0);
                b.comparisons = 0;
                run([&] { b.search(k); });
                say("search " + std::to_string(k) + ": " + std::to_string(b.comparisons) + " comparisons");
            } else if (id == "Range") {
                int lo = num(0, 0), hi = num(1, lo);
                int visited = 0;
                List<int> r;
                run([&] { r = b.rangeQuery(lo, hi, &visited); });
                say("range: " + joinInts(t->valuesOf(r)) + " (" + std::to_string(visited) + " rooms visited)");
            } else if (id == "Min") { int m = b.findMin(); if (m >= 0) run([&] { emitVisits({m}, "min"); }); }
            else if (id == "Max") { int m = b.findMax(); if (m >= 0) run([&] { emitVisits({m}, "max"); }); }
            else if (id == "Successor" || id == "Predecessor") {
                if (sel < 0) { say("select a room first"); return; }
                int s = id == "Successor" ? b.successor(sel) : b.predecessor(sel);
                if (s < 0) say("none");
                else run([&] { emitVisits({sel, s}, id); });
            } else if (id == "kth") {
                int k = num(0, 1);
                if (kind == Kind::AVL) {
                    auto p = avl.kthPath(k);
                    if (p.empty()) say("k out of range");
                    else run([&] { emitVisits(p, "kth via subtree sizes (O(log n))"); });
                } else {
                    run([&] { int r = bst.kthSmallest(k); say(r < 0 ? "k out of range" : "k-th smallest = " + std::to_string(bst.find(r)->value) + " (inorder scan, O(n))"); });
                }
            } else if (id == "Rank") say("rank(" + std::to_string(num(0, 0)) + ") = " + std::to_string(avl.rank(num(0, 0))) + " keys <= it");
            else if (id == "Count range") say("countInRange = " + std::to_string(avl.countInRange(num(0, 0), num(1, num(0, 0)))));
            else if (id == "Sorted 1..n") {
                int n = maxOf(1, minOf(200, num(0, 12)));
                log.enabled = false;                                 // bulk build: show the result only
                run([&] { b.clear(); for (int i = 1; i <= n; ++i) b.insert(i); });
                log.enabled = true;
                anim.clear();
                say("inserted 1.." + std::to_string(n) + " in sorted order: height " + std::to_string(t->height()));
                fitted = false;
            } else if (id == "Rotate L" || id == "Rotate R") {
                if (sel < 0) { say("select a pivot room"); return; }
                run([&] { if (!(id == "Rotate L" ? avl.rotateLeftAt(sel) : avl.rotateRightAt(sel))) say("rotation impossible here"); });
            } else if (id == "Auto-balance") {
                avl.autoBalance = !avl.autoBalance;
                say(std::string("auto-balance ") + (avl.autoBalance ? "ON" : "OFF (insert to create imbalances, rotate by hand)"));
            }
            return;
        }
        // ---------------- heap
        if (id == "Insert") {
            if (!hasNum()) { say("type a value first"); return; }
            auto vals = input.ints();
            if (vals.size() > 200) vals.resize(200);
            run([&] { for (int v : vals) heap.insert(v); });
        } else if (id == "Extract Maximum") {
            if (heap.empty()) { say("heap is empty"); return; }
            if (!heap.isMaxHeap()) { say("not a valid heap yet - Build or Heapify first"); return; }
            int m = 0;
            run([&] { m = heap.extractMax(); });
            say("extracted " + std::to_string(m));
        } else if (id == "Build Max Heap") {
            List<int> a = hasNum() ? input.ints() : heap.data();
            if (a.size() > 200) a.resize(200);
            heap.swaps = heap.comparisons = 0;
            run([&] { heap.load(a); heap.buildMaxHeap(); });
            say("bottom-up build: " + std::to_string(heap.swaps) + " swaps, " + std::to_string(heap.comparisons) + " comparisons (O(n))");
            fitted = false;
        } else if (id == "Heapify") {
            run([&] { heap.heapify(); });
        } else if (id == "Heap Sort") {
            heap.swaps = heap.comparisons = 0;
            List<int> a = heap.data();
            run([&] { heap.heapSort(a); });
            say("heap sort: " + joinInts(heap.data()) + "  (" + std::to_string(heap.swaps) + " swaps, " +
                std::to_string(heap.comparisons) + " comparisons)");
        }
    }

    void buildButtons() {
        typeButtons.clear();
        const int kinds[] = {Kind::Binary, Kind::BST, Kind::AVL, Kind::Heap};
        for (int k : kinds) {
            Button b{{}, kindName(k), std::string("type:") + kindName(k)};
            b.highlight = k == kind;
            typeButtons.push_back(b);
        }
        List<std::string> ops;
        switch (kind) {
            case Kind::Binary: ops = {"Add Left", "Add Right", "Preorder", "Inorder", "Postorder", "Level order", "Mirror", "Height", "Diameter", "LCA", "Rebuild"}; break;
            case Kind::BST: ops = {"Insert", "Delete", "Search", "Range", "Min", "Max", "Successor", "Predecessor", "kth", "Sorted 1..n"}; break;
            case Kind::AVL: ops = {"Insert", "Delete", "Search", "Range", "kth", "Rank", "Count range", "Rotate L", "Rotate R", "Auto-balance", "Sorted 1..n"}; break;
            case Kind::Heap: ops = {"Insert", "Extract Maximum", "Build Max Heap", "Heapify", "Heap Sort"}; break;
        }
        ops.push_back("Random");
        ops.push_back("Clear");
        opButtons.clear();
        for (auto& o : ops) opButtons.push_back(Button{{}, o, o});
        toolButtons = {Button{{}, "Replay", "replay"}, Button{{}, anim.playing() ? "Pause" : "Play", "play", true, false, "Space"},
                       Button{{}, "<", "back"}, Button{{}, ">", "fwd"}, Button{{}, "Fit", "Fit", true, false, "F"}, Button{{}, "Menu", "menu", true, false, "Esc"}};
    }

    void leave() {
        app.save.sandboxType = kindName(kind);
        app.save.sandboxTree = tree() ? Serializer::serializeValues(tree()->root()) : app.save.sandboxTree;
        app.save.sandboxHeap = Serializer::serializeHeap(heap.data(), heap.heapSize());
        app.persist();
        app.switchTo(app.makeMenu());
    }

    int nodeAt(sf::Vector2f wp) const {
        for (auto& p : lastPositions)
            if (std::hypot(p.pos.x - wp.x, p.pos.y - wp.y) <= app.layout.radius + 3.f) return p.id;
        return -1;
    }

public:
    // DecorSource: AVL badges, the selected "A" room and heap violations
    NodeDecor decorate(int id) const override {
        NodeDecor d;
        if (id == sel2) { d.mark = Mark::Target; d.badge = "A"; d.badgeMark = Mark::Target; }
        if (kind == Kind::AVL && avl.find(id)) {
            int b = avl.balanceFactor(id);
            d.badge = "bf=" + std::string(b > 0 ? "+" : "") + std::to_string(b) + " s=" + std::to_string(avl.find(id)->size);
            d.badgeMark = (b > 1 || b < -1) ? Mark::Violation : b == 0 ? Mark::Balanced : Mark::Warning;
            if (b > 1 || b < -1) d.mark = Mark::Violation;
        }
        if (kind == Kind::Heap) {
            if (id >= heap.heapSize()) { d.mark = Mark::Done; d.badge = "sorted"; }
            else if (id > 0 && heap.data()[id] > heap.data()[(id - 1) / 2]) {
                d.mark = Mark::Violation; d.badge = "> parent"; d.badgeMark = Mark::Violation;
            }
        }
        return d;
    }

    explicit SandboxScreen(App& a) : Screen(a) {
        log.captureSnapshots = true;
        relink();
        input.placeholder = "numbers, e.g. 42  or  10 30";
        input.maxLen = 60;
        input.numbersOnly = true;
        speedSlider.label = "Animation speed";
        speedSlider.value = (float)((app.save.speed - 0.25) / 2.75);
        // restore the saved sandbox structure (validator runs before use)
        const std::string& tp = app.save.sandboxType;
        kind = tp == "Binary" ? Kind::Binary : tp == "AVL" ? Kind::AVL : tp == "MaxHeap" ? Kind::Heap : Kind::BST;
        try {
            if (!app.save.sandboxTree.empty() && kind != Kind::Heap) {
                int nid = 0;
                TreeNode* r = Serializer::deserializeValues(app.save.sandboxTree, nid);
                tree()->adopt(r, nid);
            }
            List<int> arr;
            int hs;
            if (!app.save.sandboxHeap.empty() && Serializer::deserializeHeap(app.save.sandboxHeap, arr, hs)) heap.load(arr, hs);
        } catch (...) {}
        validate();
        if (status.find("all invariants") == std::string::npos) { bt.clear(); bst.clear(); avl.clear(); heap.load({}); }
        if ((kind != Kind::Heap && tree()->empty()) || (kind == Kind::Heap && heap.arraySize() == 0)) randomFill();
        say("Sandbox: pick a structure type, type numbers in the box, press an operation.");
    }

    void handle(const sf::Event& e) override {
        sf::Vector2f m = app.mouse;
        sf::RenderWindow& w = app.window;
        if (e.type == sf::Event::TextEntered) { if (e.text.unicode != 13) input.typeChar(e.text.unicode); return; }
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Escape) leave();
            else if (e.key.code == sf::Keyboard::Space) anim.togglePlay();
            else if (e.key.code == sf::Keyboard::Left) anim.stepBack();
            else if (e.key.code == sf::Keyboard::Right) anim.stepForward();
            else if (e.key.code == sf::Keyboard::F) fitted = false;                  // Fit [F]
            else if (e.key.code == sf::Keyboard::Enter) op(kind == Kind::Binary ? "Add Left" : "Insert");
            return;
        }
        if (e.type == sf::Event::MouseWheelScrolled && e.mouseWheelScroll.wheel == sf::Mouse::VerticalWheel && canvas.contains(m)) {
            canvas.wheel(w, sf::Vector2i(e.mouseWheelScroll.x, e.mouseWheelScroll.y), e.mouseWheelScroll.delta);
            return;
        }
        if (e.type == sf::Event::MouseButtonPressed) {
            sf::Vector2i px(e.mouseButton.x, e.mouseButton.y);
            if (e.mouseButton.button != sf::Mouse::Left) { if (canvas.contains(m)) canvas.startPan(px); return; }
            if (input.clearHit(m)) { input.text.clear(); return; }
            for (auto& b : typeButtons)
                if (b.contains(m)) {
                    std::string k = b.id.substr(5);
                    kind = k == "Binary" ? Kind::Binary : k == "BST" ? Kind::BST : k == "AVL" ? Kind::AVL : Kind::Heap;
                    anim.clear(); sel = sel2 = -1; fitted = false;
                    if ((kind != Kind::Heap && tree()->empty()) || (kind == Kind::Heap && heap.arraySize() == 0)) randomFill();
                    validate();
                    return;
                }
            for (auto& b : opButtons) if (b.contains(m)) { op(b.id); return; }
            for (auto& b : toolButtons)
                if (b.contains(m)) {
                    if (b.id == "replay") anim.replay();
                    else if (b.id == "play") anim.togglePlay();
                    else if (b.id == "back") anim.stepBack();
                    else if (b.id == "fwd") anim.stepForward();
                    else if (b.id == "menu") leave();
                    else op(b.id);
                    return;
                }
            if (speedSlider.press(m)) return;
            for (size_t i = 0; i < cellRects.size(); ++i)
                if (cellRects[i].contains(m)) { sel2 = sel; sel = (int)i; return; }
            if (canvas.contains(m)) {
                int id = nodeAt(canvas.toWorld(w, px));
                if (id >= 0) { if (id != sel) { sel2 = sel; sel = id; } else sel = -1; }
                else canvas.startPan(px);
            }
        }
        if (e.type == sf::Event::MouseMoved) {
            sf::Vector2i px(e.mouseMove.x, e.mouseMove.y);
            canvas.panTo(w, px);
            speedSlider.drag(m);
            if (speedSlider.dragging) { app.save.speed = 0.25 + 2.75 * speedSlider.value; anim.speed = app.save.speed; }
            hoverId = canvas.contains(m) ? nodeAt(canvas.toWorld(w, px)) : -1;
            if (hoverId < 0) for (size_t i = 0; i < cellRects.size(); ++i) if (cellRects[i].contains(m)) hoverId = (int)i;
        }
        if (e.type == sf::Event::MouseButtonReleased) { canvas.endPan(); speedSlider.release(); }
    }

    void update(double dt) override {
        clockT += dt;
        frameDt = dt;
        anim.update(dt);
        app.animSound(anim, lastAnimIdx);
        buildButtons();
    }

    float backdropDim() const override { return 0.62f; }

    void draw(sf::RenderWindow& w) override {
        const Fonts& f = app.fonts;
        drawRole(w, f, TypeRole::Heading, "SANDBOX", 14, 6, 26, false);
        float sx0 = 14.f + roleWidth(f, TypeRole::Heading, "SANDBOX", 26) + 18.f;
        drawText(w, f.regular, ellipsize(f.regular, status, 14, canvasRect().left + canvasRect().width - sx0), sx0, 16, 14, status.find("all invariants") != std::string::npos ? Theme::Ok() : Theme::Error());
        sf::FloatRect cr = canvasRect();
        drawPanel(w, cr, Theme::PanelDeep(), Theme::PanelEdge());
        building_.draw(w, cr, 1, 2, 7u, app.time());
        canvas.setArea(cr, w.getSize());
        Frame live = liveFrame(), prevF, curF;
        Scene sc;
        if (anim.active() && !anim.finished()) {
            prevF = anim.previous();
            curF = anim.current();
            if (curF.heap) { curF.snap = TreeSnap::fromHeap(curF.arr, curF.heapSize); prevF.snap = TreeSnap::fromHeap(prevF.arr, prevF.heapSize); }
            sc.prev = &prevF; sc.cur = &curF; sc.t = anim.eased();
        } else {
            sc.prev = &live; sc.cur = &live;
        }
        bool isHeap = kind == Kind::Heap;
        sc.decor = this;                 // decorate() below
        sc.hoverId = hoverId;
        sc.selectedId = sel;
        sc.showHeightBadge = kind == Kind::BST || kind == Kind::Binary;
        sc.pulse = 0.5f + 0.5f * (float)std::sin(clockT * 6);
        if (!fitted) { auto pos = app.layout.layoutTree(sc.cur->snap); if (!pos.empty()) { canvas.fit(pos); fitted = true; } }
        {   // follow BEFORE drawing, using the layouts of both ends of the animation step, so no frame ever shows the graph outside the picture
            List<NodePos> hull = app.layout.layoutTree(sc.cur->snap);
            if (sc.prev && sc.prev != sc.cur) for (auto& np : app.layout.layoutTree(sc.prev->snap)) hull.push_back(np);
            canvas.follow(hull, frameDt);
        }
        w.setView(canvas.view);
        lastPositions = app.renderer.drawTree(w, sc);
        app.useUiView();
        app.renderer.drawLegend(w, {cr.left + 10, cr.top + cr.height - 22});
        cellRects.clear();
        if (isHeap) {
            sf::FloatRect ar(cr.left, cr.top + cr.height + 6, cr.width, 112);
            drawPanel(w, ar, Theme::PanelDeep(), Theme::PanelEdge());
            cellRects = app.renderer.drawHeapArray(w, sc, ar);
        }
        if (hoverId >= 0) app.renderer.drawTooltip(w, sc.cur->snap, hoverId, app.mouse, isHeap);

        // bottom toolbar + log
        sf::FloatRect bp = bottomPanel();
        layoutButtons(toolButtons, bp.left, bp.top, bp.width - 220, 30, 6, &f.regular, 14);
        for (auto& b : toolButtons) b.draw(w, f, app.mouse);
        speedSlider.rect = sf::FloatRect(bp.left + bp.width - 200, bp.top + 14, 190, 12);
        speedSlider.draw(w, f, speedLabel(app.save.speed));
        drawEventLog(w, f, sf::FloatRect(bp.left, bp.top + 40, bp.width, bp.height - 40), history, anim);

        // right panel: type switch, input, operations, info
        sf::FloatRect r = rightPanel();
        drawPanel(w, r, Theme::Panel(), Theme::PanelEdge());
        float x = r.left + 14, y = r.top + 12, width = r.width - 28;
        drawText(w, f.ui(), "TREE TYPE", x, y, 13, Theme::Gold());
        y = layoutButtons(typeButtons, x, y + 18, width, 34, 6, &f.regular) + 12;
        for (auto& b : typeButtons) b.draw(w, f, app.mouse);
        drawText(w, f.ui(), "INPUT", x, y, 13, Theme::Gold());
        input.rect = sf::FloatRect(x, y + 18, width, 34);
        input.focused = true;
        input.draw(w, f, app.time());
        y += 62;
        drawText(w, f.ui(), "OPERATIONS", x, y, 13, Theme::Gold());
        y = layoutButtons(opButtons, x, y + 18, width, 32, 6, &f.regular, 14) + 14;
        for (auto& b : opButtons) b.draw(w, f, app.mouse);
        drawText(w, f.ui(), "INFO", x, y, 13, Theme::Gold());
        y += 18;
        List<std::string> info;
        if (tree()) {
            info.push_back("rooms " + std::to_string(tree()->count()) + "   height " + std::to_string(tree()->height()) +
                           "   diameter " + std::to_string(tree()->diameter()));
            info.push_back("Click a room to select it (pivot / parent / successor).");
            if (kind == Kind::Binary) info.push_back("LCA: click room A, then room B.");
            if (kind == Kind::AVL) info.push_back(std::string("auto-balance: ") + (avl.autoBalance ? "ON" : "OFF"));
            if (sel >= 0 && tree()->find(sel)) info.push_back("selected: " + std::to_string(tree()->find(sel)->value));
        } else {
            info.push_back("array size " + std::to_string(heap.arraySize()) + "   heap size " + std::to_string(heap.heapSize()));
            info.push_back(std::string("valid max heap: ") + (heap.isMaxHeap() ? "yes" : "no"));
            info.push_back("Build uses the numbers typed in INPUT (or the current array).");
        }
        info.push_back("Range / Count range: type two numbers 'lo hi'. Random: type n.");
        for (auto& l : info) y = drawWrapped(w, f.regular, l, x, y, 13, Theme::Dim(), width, 2);
    }
};

} // namespace

Box<Screen> App::makeSandbox() { return makeBox<SandboxScreen>(*this); }
