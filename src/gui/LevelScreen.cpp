// Level screen: canvas + HUD + toolbar + event log (Sections 6.1 - 6.3)
#include "../core/Algo.h"
#include "../core/Box.h"
#include <cmath>
#include "../game/LevelTypes.h"
#include "../model/Serializer.h"
#include "../model/Validator.h"
#include "App.h"
#include "Theme.h"

namespace {

class LevelScreen : public Screen {
    Box<Level> level;
    List<Box<Level>> undoStack;
    AnimationController anim;
    Canvas canvas;
    List<std::string> history;
    List<Button> levelButtons, toolButtons;
    Slider speedSlider;
    sf::FloatRect scrubber;
    bool scrubbing = false;
    TextBox numberBox;
    Hint hint;
    double hintTimer = 0, clockT = 0, endTimer = -1;
    unsigned seenVersion = 0;
    bool fitted = false;

    // pointer interaction
    int hoverId = -1;
    int pressId = -1;
    sf::Vector2i pressPixel;
    bool draggingNode = false;
    sf::Vector2f dragWorld;
    int tokenDrag = -1;
    sf::Vector2f tokenPos;
    List<NodePos> lastPositions;
    List<GhostHit> lastGhosts;
    List<sf::FloatRect> cellRects, tokenRects;

    // ---------------------------------------------------------------- layout
    sf::FloatRect rightPanel() const { auto s = app.size(); return {s.x - 400.f, 10.f, 390.f, s.y - 20.f}; }
    sf::FloatRect bottomPanel() const { auto s = app.size(); return {10.f, s.y - 210.f, s.x - 420.f, 200.f}; }
    sf::FloatRect canvasRect() const {
        auto s = app.size();
        float h = s.y - 230.f - 50.f;
        if (level->view() == ViewKind::Heap) h -= 120.f;
        if (!level->tokens().empty()) h -= 70.f;
        return {10.f, 50.f, s.x - 420.f, h};
    }
    sf::FloatRect arrayRect() const {
        auto c = canvasRect();
        return {c.left, c.top + c.height + 6.f, c.width, 112.f};
    }

    bool isHeap() const { return level->view() == ViewKind::Heap; }

    std::string preTree() const { return level->tree() ? Serializer::serializeIds(level->tree()->root()) : ""; }

    Frame liveFrame() const {
        Frame f;
        if (isHeap()) {
            f.heap = true;
            f.arr = level->heap()->data();
            f.heapSize = level->heap()->heapSize();
            f.snap = TreeSnap::fromHeap(f.arr, f.heapSize);
        } else {
            f.snap = TreeSnap::fromTree(level->tree());
        }
        return f;
    }

    void loadAnimation(const std::string& beforeTree, const List<int>& beforeArr, int beforeHs) {
        if (level->log.empty()) return;
        if (!anim.finished())   // fold the unfinished batch into the history
            for (size_t i = anim.index() + 1; i < anim.frames().size(); ++i) history.push_back(anim.frames()[i].text);
        if (anim.active())
            for (size_t i = 1; i <= anim.index() && i < anim.frames().size(); ++i) history.push_back(anim.frames()[i].text);
        if (history.size() > 300) history.erase(history.begin(), history.begin() + (history.size() - 300));
        if (isHeap()) anim.loadHeap(beforeArr, beforeHs, level->log.events());
        else anim.loadTree(beforeTree, level->log.events());
        anim.speed = app.save.speed;
        seenVersion = level->logVersion;
    }

    void validate() {
        if (!app.debugValidate) return;
        ValidationResult v;
        if (auto avl = dynamic_cast<const AVLTree*>(level->tree())) {
            v = Validator::checkBST(*avl);
            v.merge(Validator::checkAugmentation(*avl));
        } else if (auto bst = dynamic_cast<const BST*>(level->tree())) {
            v = Validator::checkBST(*bst);
            v.merge(Validator::checkAugmentation(*bst));
        } else if (level->tree()) {
            v = Validator::checkStructure(*level->tree());
        } else if (level->heap()) {
            v.ok = level->heap()->sortedRegionValid();
            if (!v.ok) v.errors.push_back("sorted region inconsistent");
        }
        if (!v.ok) history.push_back("VALIDATOR: " + v.summary());
    }

    // Wrap every player action: undo snapshot, run, animate, validate.
    template <class F>
    void act(F f) {
        if (level->status != LevelStatus::Playing) return;
        std::string bt = preTree();
        List<int> ba;
        int bh = 0;
        if (isHeap()) { ba = level->heap()->data(); bh = level->heap()->heapSize(); }
        auto snap = level->clone();
        int alarm0 = level->score.alarm;
        f();
        bool changed = !level->log.empty() || level->score.alarm != alarm0 || level->status != LevelStatus::Playing;
        if (changed) undoStack.push_back(mv(snap));
        if (undoStack.size() > 200) undoStack.erase(undoStack.begin());
        if (!level->message.empty()) history.push_back((level->messageIsError ? "! " : "> ") + level->message);
        loadAnimation(bt, ba, bh);
        validate();
        numberBox.text.clear();
        if (level->status != LevelStatus::Playing && endTimer < 0) endTimer = 0;
    }

    void undo() {
        if (undoStack.empty()) return;
        ScoreState s = level->score;
        level = mv(undoStack.back());
        undoStack.pop_back();
        s.undos++;
        level->score = s;                // alarm and penalties are NOT refunded
        anim.clear();                    // never leave stale positions after undo
        history.push_back("< undo (the alarm does not forget)");
        seenVersion = level->logVersion;
    }

    void reset() {
        level = app.levels.create(level->def.id);
        if (!level) return;
        undoStack.clear();
        anim.clear();
        history.push_back("--- level reset ---");
        startLevel();
    }

    void startLevel() {
        endTimer = -1;
        fitted = false;
        // play the construction log (e.g. the Lazy Architect's sorted deliveries)
        if (!level->log.empty()) {
            if (isHeap()) {
                Frame f = liveFrame();
                anim.loadHeap(f.arr, f.heapSize, level->log.events());
            } else {
                anim.loadTree("", level->log.events());
            }
            anim.speed = app.save.speed * 2.0;
        }
        seenVersion = level->logVersion;
        hint = Hint();
    }

    void showHint() {
        if (!level->hintsAllowed) { history.push_back("! No hints in the final vault."); return; }
        hint = level->hint();
        level->useHint();
        hintTimer = 4.0;
        history.push_back("? HINT: " + hint.text + " (stars capped at 2)");
    }

    void buildButtons() {
        levelButtons.clear();
        for (auto& b : level->buttons()) levelButtons.push_back(Button{{}, b, b});
        toolButtons = {Button{{}, "Undo", "undo", true, false, "Z"}, Button{{}, "Replay", "replay"},
                       Button{{}, "Reset", "reset"}, Button{{}, "Hint", "hint", level->hintsAllowed, false, "H"},
                       Button{{}, "Fit", "fit", true, false, "F"}, Button{{}, anim.playing() ? "Pause" : "Play", "play", true, false, "Space"},
                       Button{{}, "<", "back"}, Button{{}, ">", "fwd"}, Button{{}, "Menu", "menu", true, false, "Esc"}};
        if (level->wantsNumber()) levelButtons.push_back(Button{{}, "Submit", "submit", true, false, "Enter"});
    }

    void press(const std::string& id) {
        if (id == "undo") undo();
        else if (id == "replay") { if (anim.active()) anim.replay(); }
        else if (id == "reset") reset();
        else if (id == "hint") showHint();
        else if (id == "fit") fitted = false;
        else if (id == "play") anim.togglePlay();
        else if (id == "back") anim.stepBack();
        else if (id == "fwd") anim.stepForward();
        else if (id == "menu") {
            if (level->isEndless() && level->status == LevelStatus::Playing &&
                endlessState(*level, app.save.endless))
                app.save.hasEndless = true;          // resume later from the main menu
            app.persist(); app.switchTo(level->isEndless() ? app.makeMenu() : app.makeMap()); }
        else if (id == "submit") submitNumber();
        else act([&] { level->pressButton(id); });
    }

    void submitNumber() {
        auto v = numberBox.ints();
        if (v.empty()) return;
        int n = v[0];
        act([&] { level->enterNumber(n); });
    }

    int nodeAt(sf::Vector2f world) const {
        for (auto& p : lastPositions)
            if (std::hypot(p.pos.x - world.x, p.pos.y - world.y) <= app.layout.radius + 3.f) return p.id;
        return -1;
    }

public:
    LevelScreen(App& a, Box<Level> l) : Screen(a), level(mv(l)) {
        speedSlider.label = "Animation speed";
        speedSlider.value = (float)((app.save.speed - 0.25) / 2.75);
        numberBox.placeholder = "type a number";
        startLevel();
    }

    void handle(const sf::Event& e) override {
        sf::Vector2f m = app.mouse;
        sf::RenderWindow& w = app.window;
        if (e.type == sf::Event::TextEntered && level->wantsNumber()) {
            if (e.text.unicode != 13) numberBox.typeChar(e.text.unicode);
            return;
        }
        if (e.type == sf::Event::KeyPressed) {
            switch (e.key.code) {
                case sf::Keyboard::Space: anim.togglePlay(); break;
                case sf::Keyboard::Left: anim.stepBack(); break;
                case sf::Keyboard::Right: anim.stepForward(); break;
                case sf::Keyboard::Z: undo(); break;
                case sf::Keyboard::H: showHint(); break;
                case sf::Keyboard::F: fitted = false; break;
                case sf::Keyboard::Enter: submitNumber(); break;
                case sf::Keyboard::Escape: press("menu"); break;
                default: break;
            }
            return;
        }
        if (e.type == sf::Event::MouseWheelScrolled && canvas.contains(m)) {
            canvas.zoomAt(w, sf::Vector2i(e.mouseWheelScroll.x, e.mouseWheelScroll.y), e.mouseWheelScroll.delta > 0 ? 0.9f : 1.1f);
            return;
        }
        if (e.type == sf::Event::MouseButtonPressed) {
            sf::Vector2i px(e.mouseButton.x, e.mouseButton.y);
            if (e.mouseButton.button != sf::Mouse::Left) {
                if (canvas.contains(m)) canvas.startPan(px);
                return;
            }
            for (auto& b : levelButtons) if (b.enabled && b.contains(m)) { press(b.id); return; }
            for (auto& b : toolButtons) if (b.enabled && b.contains(m)) { press(b.id); return; }
            if (speedSlider.press(m)) return;
            if (scrubber.contains(m)) { scrubbing = true; anim.seek((m.x - scrubber.left) / scrubber.width); return; }
            numberBox.focused = numberBox.rect.contains(m);
            for (size_t i = 0; i < tokenRects.size(); ++i)
                if (tokenRects[i].contains(m)) { tokenDrag = (int)i; tokenPos = m; return; }
            for (size_t i = 0; i < cellRects.size(); ++i)
                if (cellRects[i].contains(m)) { int c = (int)i; act([&] { level->clickCell(c); }); return; }
            if (canvas.contains(m)) {
                sf::Vector2f wp = canvas.toWorld(w, px);
                for (auto& g : lastGhosts)
                    if (std::hypot(g.pos.x - wp.x, g.pos.y - wp.y) < app.layout.radius) {
                        GhostSlot s = g.slot;
                        act([&] { level->clickGhost(s.parentId, s.side); });
                        return;
                    }
                int id = nodeAt(wp);
                if (id >= 0) { pressId = id; pressPixel = px; dragWorld = wp; draggingNode = false; }
                else canvas.startPan(px);
            }
        }
        if (e.type == sf::Event::MouseMoved) {
            sf::Vector2i px(e.mouseMove.x, e.mouseMove.y);
            canvas.panTo(w, px);
            speedSlider.drag(m);
            if (speedSlider.dragging) { app.save.speed = 0.25 + 2.75 * speedSlider.value; anim.speed = app.save.speed; }
            if (scrubbing) anim.seek((m.x - scrubber.left) / scrubber.width);
            if (tokenDrag >= 0) tokenPos = m;
            if (pressId >= 0) {
                dragWorld = canvas.toWorld(w, px);
                if (std::abs(px.x - pressPixel.x) + std::abs(px.y - pressPixel.y) > 10 && level->allowsDrag()) draggingNode = true;
            }
            hoverId = canvas.contains(m) ? nodeAt(canvas.toWorld(w, px)) : -1;
            if (hoverId < 0)
                for (size_t i = 0; i < cellRects.size(); ++i) if (cellRects[i].contains(m)) hoverId = (int)i;
        }
        if (e.type == sf::Event::MouseButtonReleased) {
            sf::Vector2i px(e.mouseButton.x, e.mouseButton.y);
            canvas.endPan();
            speedSlider.release();
            scrubbing = false;
            if (tokenDrag >= 0) {
                int slot = canvas.contains(m) ? nodeAt(canvas.toWorld(w, px)) : -1;
                int tk = tokenDrag;
                tokenDrag = -1;
                if (slot >= 0) act([&] { level->dropToken(tk, slot); });
                return;
            }
            if (pressId >= 0) {
                int from = pressId;
                pressId = -1;
                if (draggingNode) {
                    draggingNode = false;
                    int to = nodeAt(canvas.toWorld(w, px));
                    // ignore the dragged node itself when looking for the drop target
                    for (auto& p : lastPositions)
                        if (p.id != from && std::hypot(p.pos.x - dragWorld.x, p.pos.y - dragWorld.y) <= app.layout.radius + 8.f) to = p.id;
                    if (to >= 0 && to != from) act([&] { level->dragNode(from, to); });
                } else {
                    act([&] { level->clickNode(from); });
                }
            }
        }
    }

    void update(double dt) override {
        clockT += dt;
        anim.update(dt);
        if (hintTimer > 0) hintTimer -= dt;
        if (level->status == LevelStatus::Playing && level->timed) {
            std::string bt = preTree();
            level->update(dt);
            if (level->logVersion != seenVersion && !level->log.empty()) loadAnimation(bt, {}, 0);
            if (level->status != LevelStatus::Playing && endTimer < 0) endTimer = 0;
        }
        if (endTimer >= 0 && anim.finished()) {
            endTimer += dt;
            if (endTimer > 0.9) {
                app.switchTo(app.makeResult(mv(level)));
                return;
            }
        }
        buildButtons();
    }

    void drawHud(sf::RenderWindow& w) {
        sf::FloatRect r = rightPanel();
        drawPanel(w, r, Theme::Panel(), Theme::PanelEdge());
        const Fonts& f = app.fonts;
        float x = r.left + 14, y = r.top + 10, width = r.width - 28;
        const LevelDef& d = level->def;
        std::string head = level->isEndless() ? "ENDLESS MODE" : "ACT " + std::to_string(d.act) + " - " + d.actTitle;
        drawText(w, f.bold, head, x, y, 13, Theme::Gold());
        y += 20;
        y = drawWrapped(w, f.bold, (level->isEndless() ? "" : d.id + "  ") + d.title, x, y, 19, Theme::Text(), width);
        y += 6;
        // alarm meter
        if (!level->isEndless()) {
            const ScoreState& s = level->score;
            drawText(w, f.bold, "ALARM", x, y, 13, Theme::Dim());
            float frac = s.capacity > 0 ? minOf(1.f, (float)s.alarm / s.capacity) : 0.f;
            sf::RectangleShape bg(sf::Vector2f(width - 60, 18));
            bg.setPosition(x + 60, y);
            bg.setFillColor(sf::Color(40, 40, 52));
            bg.setOutlineThickness(1);
            bg.setOutlineColor(Theme::PanelEdge());
            w.draw(bg);
            sf::RectangleShape fg(sf::Vector2f((width - 60) * frac, 18));
            fg.setPosition(x + 60, y);
            fg.setFillColor(frac < 0.6f ? Theme::Balanced() : frac < 0.85f ? Theme::Warning() : Theme::Violation());
            w.draw(fg);
            drawText(w, f.bold, std::to_string(s.alarm) + " / " + std::to_string(s.capacity), x + 60 + (width - 60) / 2, y, 13, Theme::Text(), true);
            y += 26;
            drawText(w, f.regular, "Steps taken " + std::to_string(s.steps) + " / max steps " + std::to_string(s.capacity) +
                                       "  (optimal " + std::to_string(s.optimal) + ")", x, y, 14, Theme::Text());
            y += 20;
            drawText(w, f.regular, "Penalties " + std::to_string(s.penalties) +
                                       (s.penaltyPoints ? "  (-" + std::to_string(s.penaltyPoints) + " points)" : ""),
                     x, y, 14, Theme::Text());
            y += 20;
            int stars = s.stars(true);
            std::string st;
            for (int i = 0; i < 3; ++i) st += i < stars ? "\xE2\x98\x85" : "\xE2\x98\x86";
            drawText(w, f.regular, "Score " + std::to_string(level->finalScore()) + "   On track for " + st +
                                       (s.hintUsed ? " (hint used)" : ""), x, y, 14, Theme::Gold());
            y += 24;
        }
        drawText(w, f.bold, "OBJECTIVE", x, y, 13, Theme::Gold());
        y += 18;
        y = drawWrapped(w, f.regular, level->objective(), x, y, 15, Theme::Text(), width);
        y += 6;
        for (auto& line : level->info()) y = drawWrapped(w, f.regular, line, x, y, 13, Theme::Dim(), width, 2);
        y += 8;
        if (!level->message.empty()) {
            y = drawWrapped(w, f.regular, level->message, x, y, 14, level->messageIsError ? Theme::Error() : Theme::Ok(), width);
            y += 6;
        }
        if (hintTimer > 0 && !hint.text.empty()) {
            y = drawWrapped(w, f.regular, "Hint: " + hint.text, x, y, 14, Theme::Gold(), width);
            y += 6;
        }
        if (level->wantsNumber()) {
            drawText(w, f.regular, level->numberPrompt(), x, y, 14, Theme::Text());
            y += 20;
            numberBox.rect = sf::FloatRect(x, y, 140, 34);
            numberBox.focused = true;
            numberBox.draw(w, f);
            levelButtons.back().rect = sf::FloatRect(x + 150, y, 120, 34);
            y += 44;
            List<Button> others;
            for (size_t i = 0; i + 1 < levelButtons.size(); ++i) others.push_back(levelButtons[i]);
            y = layoutButtons(others, x, y, width, 34, 8, &f.regular) + 8;
            for (size_t i = 0; i < others.size(); ++i) levelButtons[i].rect = others[i].rect;
        } else {
            drawText(w, f.bold, levelButtons.empty() ? "" : "ACTIONS", x, y, 13, Theme::Gold());
            if (!levelButtons.empty()) y += 18;
            y = layoutButtons(levelButtons, x, y, width, 36, 8, &f.regular) + 8;
        }
        for (auto& b : levelButtons) b.draw(w, f, app.mouse);
    }

    void draw(sf::RenderWindow& w) override {
        const Fonts& f = app.fonts;
        // title bar
        drawText(w, f.bold, "VAULT HEIST", 14, 12, 20, Theme::Gold());
        drawText(w, f.regular, level->def.mission, 160, 16, 14, Theme::Dim());

        // ----- canvas
        sf::FloatRect cr = canvasRect();
        drawPanel(w, cr, sf::Color(22, 24, 36), Theme::PanelEdge());
        canvas.setArea(cr, w.getSize());
        Frame live = liveFrame();
        bool animating = anim.active() && !anim.finished();
        Scene sc;
        Frame prevF, curF;
        if (animating) {
            prevF = anim.previous();
            curF = anim.current();
            if (curF.heap) { curF.snap = TreeSnap::fromHeap(curF.arr, curF.heapSize); prevF.snap = TreeSnap::fromHeap(prevF.arr, prevF.heapSize); }
            sc.prev = &prevF;
            sc.cur = &curF;
            sc.t = anim.eased();
        } else {
            sc.prev = &live;
            sc.cur = &live;
            sc.t = 1.0;
        }
        sc.decor = level.get();
        sc.hoverId = hoverId;
        sc.selectedId = level->selected();
        sc.pulse = 0.5f + 0.5f * (float)std::sin(clockT * 6.0);
        if (hintTimer > 0) sc.hintIds = hint.nodes;
        if (!animating) sc.ghosts = level->ghosts();
        if (draggingNode) { sc.dragId = -1; }
        if (!fitted) {
            auto pos = app.layout.layoutTree(sc.cur->snap);
            if (!pos.empty()) { canvas.fit(pos); fitted = true; }
        }
        w.setView(canvas.view);
        lastPositions = app.renderer.drawTree(w, sc);
        lastGhosts = app.renderer.ghostPositions(sc, lastPositions);
        app.renderer.drawGhosts(w, lastGhosts, canvas.toWorld(w, sf::Mouse::getPosition(w)));
        if (draggingNode && pressId >= 0) {      // rubber band from the dragged room to the pointer
            sf::Vector2f from;
            if (LayoutEngine::find(lastPositions, pressId, from)) {
                sf::Vertex ln[] = {sf::Vertex(from, Theme::Gold()), sf::Vertex(dragWorld, Theme::Gold())};
                w.draw(ln, 2, sf::Lines);
                sf::CircleShape c(app.layout.radius);
                c.setOrigin(app.layout.radius, app.layout.radius);
                c.setPosition(dragWorld);
                c.setFillColor(sf::Color(222, 180, 70, 70));
                w.draw(c);
            }
        }
        app.useUiView();
        if (sc.cur->snap.empty()) drawText(w, f.regular, "(empty)", cr.left + cr.width / 2, cr.top + cr.height / 2, 18, Theme::Dim(), true);
        app.renderer.drawLegend(w, {cr.left + 10, cr.top + cr.height - 22});

        // ----- heap array view
        cellRects.clear();
        if (isHeap()) {
            sf::FloatRect ar = arrayRect();
            drawPanel(w, ar, sf::Color(22, 24, 36), Theme::PanelEdge());
            cellRects = app.renderer.drawHeapArray(w, sc, ar);
        }
        // ----- token tray (reconstruction)
        tokenRects.clear();
        auto toks = level->tokens();
        if (!toks.empty()) {
            sf::FloatRect tr(cr.left, cr.top + cr.height + 6, cr.width, 62);
            drawPanel(w, tr, sf::Color(22, 24, 36), Theme::PanelEdge());
            drawText(w, f.bold, "TOKENS - drag onto a room", tr.left + 10, tr.top + 4, 12, Theme::Gold());
            for (size_t i = 0; i < toks.size(); ++i) {
                sf::FloatRect r(tr.left + 10 + i * 58.f, tr.top + 22, 50, 34);
                tokenRects.push_back(r);
                if ((int)i == tokenDrag) continue;
                drawPanel(w, r, sf::Color(90, 70, 30), Theme::Gold());
                drawText(w, f.bold, std::to_string(toks[i]), r.left + 25, r.top + 7, 16, Theme::Text(), true);
            }
            if (tokenDrag >= 0 && tokenDrag < (int)toks.size()) {
                sf::FloatRect r(tokenPos.x - 25, tokenPos.y - 17, 50, 34);
                drawPanel(w, r, sf::Color(130, 100, 40), Theme::Gold());
                drawText(w, f.bold, std::to_string(toks[tokenDrag]), r.left + 25, r.top + 7, 16, Theme::Text(), true);
            }
        }
        // tooltip
        if (hoverId >= 0 && tokenDrag < 0) {
            sf::Vector2f p;
            if (isHeap() || LayoutEngine::find(lastPositions, hoverId, p))
                app.renderer.drawTooltip(w, sc.cur->snap, hoverId, app.mouse, isHeap());
        }

        // ----- bottom: toolbar + scrubber + event log
        sf::FloatRect bp = bottomPanel();
        float ty = bp.top;
        layoutButtons(toolButtons, bp.left, ty, bp.width - 220, 30, 6, &f.regular, 14);
        for (auto& b : toolButtons) b.draw(w, f, app.mouse);
        speedSlider.rect = sf::FloatRect(bp.left + bp.width - 200, ty + 14, 190, 12);
        char sp[16];
        snprintf(sp, sizeof sp, "x%.2f", app.save.speed);
        speedSlider.draw(w, f, sp);
        scrubber = sf::FloatRect(bp.left, ty + 38, bp.width, 10);
        drawPanel(w, scrubber, sf::Color(40, 40, 52), Theme::PanelEdge());
        sf::RectangleShape prog(sf::Vector2f(scrubber.width * anim.progress(), scrubber.height));
        prog.setPosition(scrubber.left, scrubber.top);
        prog.setFillColor(Theme::Gold());
        w.draw(prog);
        drawText(w, f.regular, "frame " + std::to_string(anim.active() ? anim.index() : 0) + "/" +
                                   std::to_string(anim.active() ? anim.count() - 1 : 0), scrubber.left + scrubber.width - 4, ty + 50, 11, Theme::Dim());
        drawEventLog(w, f, sf::FloatRect(bp.left, ty + 66, bp.width, bp.height - 66), history, anim);

        drawHud(w);
    }
};

} // namespace

Box<Screen> App::makeLevel(const std::string& id, bool resumeEndless) {
    Box<Level> l;
    const LevelDef* d = levels.find(id);
    if (!d) return makeMenu();
    if (resumeEndless && save.hasEndless) {
        try { l = createEndlessFromSave(*d, save.endless); }
        catch (const std::exception&) { l = nullptr; }
    }
    if (!l) l = createLevel(*d);
    if (!l) return makeMenu();
    return makeBox<LevelScreen>(*this, mv(l));
}
