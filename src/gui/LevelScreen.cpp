// Level screen: canvas + HUD + toolbar + event log (Sections 6.1 - 6.3)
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
#include "UiKit.h"

namespace {

class LevelScreen : public Screen {
public:
    const char* pageName() const override { return "Level"; }
private:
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
    size_t lastAnimIdx = (size_t)-1;
    double frameDt = 1.0 / 60.0;
    Rng wrongRng{20261121};          // picks which wrong move the dev autoplay makes (deterministic)
    bool wasFrozen = false, wasGhost = false;
    double playClock = 0;                    // seconds played on this level; the TIMEFREEZE cheat stops it
    // TREASURE EYE: hidden values are shown and the correct next target is highlighted for the whole level
    struct EyeDecor : DecorSource {
        const Level* lv = nullptr;
        NodeDecor decorate(int id) const override {
            NodeDecor d = lv->decorate(id);
            if (d.hideValue || d.mark == Mark::Hidden) { d.hideValue = false; d.mark = Mark::Target; }
            return d;
        }
    } eyeDecor;
    List<int> eyeIds;
    double eyeT = 0;
    unsigned seenVersion = 0;
    bool fitted = false;

    // cosmetic effects (visual only)
    double shakeT = 0, alarmBumpT = 0;      // seconds left of the shake / alarm bump
    int lastPenalties = -1, lastAlarm = -1;
    struct Spark { sf::Vector2f p, v; float life, max, size, spin; bool gold; };
    List<Spark> sparks;
    bool celebrated = false;
    double clangT = 0;                     // comic burst after a wrong move
    std::string clangWord;
    // the little robber who sneaks from room to room (world coordinates)
    sf::Vector2f robberPos, robberGoal;
    bool robberPlaced = false;
    int robberRoom = -1;

    void burst(sf::Vector2f c, int n, bool gold) {
        for (int i = 0; i < n; ++i) {
            int k = (int)sparks.size() * 7 + i;
            float a = hash01(k) * 6.2831853f, sp = 120.f + 360.f * hash01(k + 101);
            float life = 0.9f + 0.8f * hash01(k + 202);
            sparks.push_back({c, sf::Vector2f(std::cos(a) * sp, std::sin(a) * sp - 140.f), life, life,
                              5.f + 7.f * hash01(k + 303), 360.f * hash01(k + 404), gold});
        }
    }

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
    sf::FloatRect bottomPanel() const { auto s = app.size(); return {10.f, s.y - 186.f, s.x - 420.f, 176.f}; }
    sf::FloatRect canvasRect() const {
        auto s = app.size();
        float h = s.y - 206.f - 50.f;     // the bottom panel is shorter now (single-row toolbar), so the canvas grows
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
        int alarm0 = level->score.alarm, pen0 = level->score.penalties;
        f();
        bool changed = !level->log.empty() || level->score.alarm != alarm0 || level->status != LevelStatus::Playing;
        if (level->score.penalties > pen0) { app.sfx(Sfx::Bad); app.sfx(Sfx::Beep); }       // wrong move: dull bonk + alarm beep
        else if (changed) app.sfx(Sfx::Good);                                                 // correct move: small rising chime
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
        CheatEffects ce = level->cheat;             // an undo must not switch the cheats off
        level = mv(undoStack.back());
        undoStack.pop_back();
        s.undos++;
        level->score = s;                // alarm and penalties are NOT refunded
        level->restoreCheat(ce);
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
        app.sfx(Sfx::Sting);
    }
    // ---- dev autoplay hooks (see Screen). All moves go through act(), exactly like a real click, so sounds, animations, the alarm and the
    // background react as in real play.
    bool autoIdle() const override { return anim.finished() && !draggingNode; }
    int autoStatus() const override { return level->status; }
    void autoHint() override { if (level->status == LevelStatus::Playing) showHint(); }
    bool autoCorrect() override {
        if (level->status != LevelStatus::Playing) return false;
        bool did = false;
        act([&] { did = level->autoStep(); });
        return did;
    }
    int plannedId_ = -1;             // the room / cell the cursor is travelling to (demo mode)
    bool autoPrepare(bool mistake, sf::Vector2f& ui) override {
        plannedId_ = -1;
        if (level->status != LevelStatus::Playing) return false;
        List<int> right = level->hint().nodes;
        auto isRight = [&](int id) { for (size_t i = 0; i < right.size(); ++i) if (right[i] == id) return true; return false; };
        int id = -1;
        if (!mistake) { if (!right.empty()) id = right[0]; }
        else {
            List<int> cand;
            if (isHeap()) { for (int i = 0; i < level->heap()->arraySize(); ++i) if (!isRight(i)) cand.push_back(i); }
            else if (level->tree()) { for (int r : level->tree()->preorder()) if (!isRight(r)) cand.push_back(r); }
            if (!cand.empty()) id = cand[(size_t)wrongRng.range(0, (int)cand.size() - 1)];
        }
        if (id < 0) return false;
        if (isHeap()) {
            if (id >= (int)cellRects.size()) return false;
            ui = sf::Vector2f(cellRects[(size_t)id].left + cellRects[(size_t)id].width / 2.f, cellRects[(size_t)id].top + cellRects[(size_t)id].height / 2.f);
        } else {
            sf::Vector2f wp;
            if (!LayoutEngine::find(lastPositions, id, wp)) return false;
            sf::Vector2i px = app.window.mapCoordsToPixel(wp, canvas.view);
            ui = sf::Vector2f((float)px.x, (float)px.y);
            if (!canvas.area.contains(ui)) return false;
        }
        plannedId_ = id;
        return true;
    }
    bool autoMistake() override {
        if (level->status != LevelStatus::Playing) return false;
        int pen0 = level->score.penalties;
        auto cost = [&] { return level->score.penalties > pen0; };
        List<int> right = level->hint().nodes;
        auto isRight = [&](int id) { for (size_t i = 0; i < right.size(); ++i) if (right[i] == id) return true; return false; };
        if (level->wantsNumber()) {                                          // heights / diameter: type a wrong number
            act([&] { level->enterNumber(97 + wrongRng.range(0, 9)); });
            if (cost()) return true;
        }
        List<GhostSlot> gs = level->ghosts();                                 // insert level: click a slot that is probably wrong
        for (size_t k = 0; k < gs.size() && !cost(); ++k) {
            GhostSlot g = gs[(size_t)wrongRng.range(0, (int)gs.size() - 1)];
            act([&] { level->clickGhost(g.parentId, g.side); });
            if (cost()) return true;
            break;
        }
        List<int> cand;                                                       // rooms / array cells that are not the right answer
        if (isHeap()) { for (int i = 0; i < level->heap()->arraySize(); ++i) if (!isRight(i)) cand.push_back(i); }
        else if (level->tree()) { for (int id : level->tree()->preorder()) if (!isRight(id)) cand.push_back(id); }
        shuffleList(cand, wrongRng);
        for (size_t k = 1; plannedId_ >= 0 && k < cand.size(); ++k)                       // the room the cursor went to goes first
            if (cand[k] == plannedId_) { int t = cand[0]; cand[0] = cand[k]; cand[k] = t; break; }
        plannedId_ = -1;
        for (size_t k = 0; k < cand.size() && k < 8; ++k) {
            int c = cand[k];
            if (isHeap()) {                                                   // two clicks: an invalid swap
                act([&] { level->clickCell(c); });
                int d = cand[(k + 1) % cand.size()];
                act([&] { level->clickCell(d); });
            } else if (level->allowsDrag() && cand.size() > 1) {
                int d = cand[(k + 1) % cand.size()];
                act([&] { level->dragNode(c, d); });
            } else {
                act([&] { level->clickNode(c); });
                if (!cost() && level->wantsNumber()) act([&] { level->enterNumber(97 + wrongRng.range(0, 9)); });   // select a room, give a wrong height
            }
            if (cost()) return true;
        }
        List<int> tk = level->tokens();                                       // reconstruction: drop a value token into a wrong room
        if (!tk.empty() && level->tree()) {
            List<int> ids = level->tree()->preorder();
            for (int tries = 0; tries < 8 && !ids.empty(); ++tries) {
                int ti = wrongRng.range(0, (int)tk.size() - 1), slot = ids[(size_t)wrongRng.range(0, (int)ids.size() - 1)];
                act([&] { level->dropToken(ti, slot); });
                if (cost()) return true;
            }
        }
        List<std::string> bs = level->buttons();                              // last resort: a level-specific button (never the Auto ones)
        for (size_t k = 0; k < bs.size(); ++k) {
            if (bs[k].find("Auto") != std::string::npos || bs[k].find("Heap Sort") != std::string::npos) continue;
            act([&] { level->pressButton(bs[k]); });
            if (cost()) return true;
        }
        return cost();
    }
    std::string autoInfo() const override {
        return "id=" + level->def.id + " status=" + std::to_string(level->status) + " alarm=" + std::to_string(level->score.alarm) + "/" +
               std::to_string(level->score.capacity) + " penalties=" + std::to_string(level->score.penalties) + " steps=" + std::to_string(level->score.steps) +
               " stars=" + std::to_string(level->stars()) + " score=" + std::to_string(level->finalScore());
    }
    bool graphInsideView() const override { return canvas.graphInside(lastPositions); }
    float canvasZoom() const override { return canvas.zoom; }
    bool ownsClickSound() const override { return canvasRect().contains(app.mouse); }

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
        app.sfx(Sfx::Hint);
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
        numberBox.numbersOnly = true;
        startLevel();
    }

    // cheat codes may be typed while this level is being played; they never run on the result page
    bool allowsCheatTyping() const override { return level && level->status == LevelStatus::Playing; }
    sf::FloatRect cheatBadgeRect(sf::Vector2f) const override {       // top-right of the canvas: never over a button
        sf::FloatRect cr = canvasRect();
        return sf::FloatRect(cr.left + cr.width - 214.f, cr.top + 12.f, 200.f, 34.f);
    }
    bool applyCheat(int code) override {
        if (!level || level->status != LevelStatus::Playing) return false;
        level->activateCheat(code);
        history.push_back(std::string("* CHEAT ") + CheatInfo::code(code) + ": " + CheatInfo::subtitle(code) + " (max 1 star)");
        if (code == CheatCode::Eye) eyeT = 0;
        buildButtons();                                         // MASTERKEY re-enables the Hint button
        return true;
    }

    void handle(const sf::Event& e) override {
        sf::Vector2f m = app.mouse;
        sf::RenderWindow& w = app.window;
        if (e.type == sf::Event::TextEntered && level->wantsNumber()) {
            bool letter = (e.text.unicode >= 'a' && e.text.unicode <= 'z') || (e.text.unicode >= 'A' && e.text.unicode <= 'Z');
            if (e.text.unicode != 13 && !letter) numberBox.typeChar(e.text.unicode);    // letters belong to cheat codes, not to numbers
            return;
        }
        if (e.type == sf::Event::KeyPressed) {
            switch (e.key.code) {
                case sf::Keyboard::Space: anim.togglePlay(); break;
                case sf::Keyboard::Left: anim.stepBack(); break;
                case sf::Keyboard::Right: anim.stepForward(); break;
                case sf::Keyboard::Z: if (!app.cheatSwallowsKey(e.key.code)) undo(); break;          // not while typing a cheat code
                case sf::Keyboard::H: if (!app.cheatSwallowsKey(e.key.code)) showHint(); break;
                case sf::Keyboard::F: if (!app.cheatSwallowsKey(e.key.code)) fitted = false; break;
                case sf::Keyboard::Enter: submitNumber(); break;
                case sf::Keyboard::Escape: press("menu"); break;
                default: break;
            }
            return;
        }
        if (e.type == sf::Event::MouseWheelScrolled && e.mouseWheelScroll.wheel == sf::Mouse::VerticalWheel && canvas.contains(m)) {
            canvas.wheel(w, sf::Vector2i(e.mouseWheelScroll.x, e.mouseWheelScroll.y), e.mouseWheelScroll.delta);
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
            if (numberBox.clearHit(m)) { numberBox.text.clear(); return; }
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

    void updateEffects(double dt) {
        const ScoreState& sc = level->score;
        if (lastPenalties >= 0 && sc.penalties > lastPenalties) {   // wrong move: the vault shudders
            shakeT = 0.4;
            clangT = 0.9;
            const char* words[] = {"CLANG!", "BONK!", "OOPS!", "CRASH!"};
            clangWord = words[sc.penalties % 4];
        }
        if (lastAlarm >= 0 && sc.alarm > lastAlarm) alarmBumpT = 0.3;
        lastPenalties = sc.penalties;
        lastAlarm = sc.alarm;
        if (!celebrated && level->status != LevelStatus::Playing && anim.finished()) {
            celebrated = true;
            sf::FloatRect cr = canvasRect();
            sf::Vector2f c(cr.left + cr.width / 2.f, cr.top + cr.height * 0.45f);
            if (level->status == LevelStatus::Won) {
                burst(c, 70, true);
                burst(sf::Vector2f(cr.left + cr.width * 0.2f, cr.top + cr.height * 0.6f), 30, true);
                burst(sf::Vector2f(cr.left + cr.width * 0.8f, cr.top + cr.height * 0.6f), 30, true);
            } else {
                shakeT = 0.6;
            }
        }
        if (shakeT > 0) shakeT -= dt;
        if (clangT > 0) clangT -= dt;
        // robber walks towards his goal
        if (robberPlaced) {
            float k = (float)minOf(1.0, dt * 5.0);
            robberPos.x += (robberGoal.x - robberPos.x) * k;
            robberPos.y += (robberGoal.y - robberPos.y) * k;
        }
        if (alarmBumpT > 0) alarmBumpT -= dt;
        for (auto& sp : sparks) {
            sp.p += sp.v * (float)dt;
            sp.v.y += 380.f * (float)dt;          // gravity
            float drag = (float)(1.0 - 0.8 * dt);  // air drag
            sp.v.x *= drag;
            sp.v.y *= drag;
            sp.life -= (float)dt;
            sp.spin += 240.f * (float)dt;
        }
        List<Spark> alive;
        for (auto& sp : sparks) if (sp.life > 0) alive.push_back(sp);
        sparks = alive;
    }

    void drawEffects(sf::RenderWindow& w) {
        const Fonts& f = app.fonts;
        sf::FloatRect cr = canvasRect();
        for (auto& sp : sparks) {                 // gold coins and white twinkles
            float a = clamp01(sp.life / sp.max);
            if (sp.gold) Cartoon::coin(w, f.ui(), sp.p, sp.size * 1.3f, sp.spin * 0.05f, a);
            else drawStar(w, sp.p, sp.size * (0.4f + 0.6f * a), withAlpha(sf::Color(255, 250, 230), a), sp.spin);
        }
        if (clangT > 0 && level->status == LevelStatus::Playing) {
            float k = easeOutBack(clamp01((float)(0.9 - clangT) / 0.25f));
            float a = clamp01((float)clangT / 0.3f);
            Cartoon::burst(w, f.ui(), sf::Vector2f(cr.left + cr.width * 0.5f, cr.top + 64.f), 58.f * k, Theme::Red(),
                           clangWord, 24, -8.f, a);
        }
        if (endTimer >= 0 && level->status != LevelStatus::Playing) {
            bool won = level->status == LevelStatus::Won;
            float k = easeOutBack(clamp01((float)endTimer / 0.35f));
            Cartoon::burst(w, f.ui(), sf::Vector2f(cr.left + cr.width / 2.f, cr.top + 80.f), 92.f * k,
                           won ? Theme::Gold() : Theme::Red(), won ? "KA-CHING!" : "BUSTED!", 32,
                           (float)std::sin(clockT * 3.0) * 4.f);
        }
        if (level->status == LevelStatus::Lost && endTimer >= 0) {   // police lights: red / blue wash
            bool red = std::sin(clockT * 12.0) > 0;
            sf::RectangleShape wash(app.size());
            wash.setFillColor(red ? sf::Color(255, 40, 40, 50) : sf::Color(40, 90, 255, 50));
            w.draw(wash);
        }
    }

    // flashlight beam from the top of the canvas to the mouse (drawn in the canvas view, so it is clipped)
    void drawFlashlight(sf::RenderWindow& w, sf::FloatRect cr) {
        if (!cr.contains(app.mouse)) return;
        sf::Vector2f top = w.mapPixelToCoords(sf::Vector2i((int)(cr.left + cr.width / 2.f), (int)cr.top), canvas.view);
        sf::Vector2f m = w.mapPixelToCoords(sf::Vector2i((int)app.mouse.x, (int)app.mouse.y), canvas.view);
        float rr = 80.f * canvas.zoom;
        sf::Vector2f d(m.x - top.x, m.y - top.y);
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 1.f) return;
        sf::Vector2f n(-d.y / len * rr, d.x / len * rr);
        sf::Color c = withAlpha(Theme::Moon(), 0.09f);
        sf::Vertex beam[3] = {sf::Vertex(top, c), sf::Vertex(sf::Vector2f(m.x + n.x, m.y + n.y), c),
                              sf::Vertex(sf::Vector2f(m.x - n.x, m.y - n.y), c)};
        w.draw(beam, 3, sf::Triangles);
        sf::CircleShape spot(rr, 40);
        spot.setOrigin(rr, rr);
        spot.setPosition(m);
        spot.setFillColor(withAlpha(Theme::Moon(), 0.10f));
        w.draw(spot);
    }

    // decide which room the robber should stand next to, then draw him there
    void drawRobber(sf::RenderWindow& w, const Scene& sc) {
        if (lastPositions.empty()) return;
        if (sc.cur && sc.cur->hasEvent) {
            sf::Vector2f tmp;
            if (LayoutEngine::find(lastPositions, sc.cur->ev.a, tmp)) robberRoom = sc.cur->ev.a;
        }
        sf::Vector2f p;
        if (!LayoutEngine::find(lastPositions, robberRoom, p)) {
            p = lastPositions[0].pos;                     // otherwise: wait by the top room
            for (auto& np : lastPositions) if (np.pos.y < p.y) p = np.pos;
        }
        float r = app.layout.radius;
        robberGoal = sf::Vector2f(p.x - r * 2.6f, p.y + r * 1.5f);      // stands beside the room (a bigger Bob needs more space)
        {   // keep the whole of Bob inside the picture (his head used to be cut off next to a top room)
            float bs = 1.3f * canvas.zoom;                      // same on-screen size on every level (the canvas zoom differs per level)
            float topEdge = canvas.view.getCenter().y - canvas.view.getSize().y / 2.f, leftEdge = canvas.view.getCenter().x - canvas.view.getSize().x / 2.f;
            if (robberGoal.y < topEdge + 96.f * bs) robberGoal.y = topEdge + 96.f * bs;
            if (robberGoal.x < leftEdge + 34.f * bs) robberGoal.x = leftEdge + 34.f * bs;
        }
        if (!robberPlaced) { robberPos = robberGoal; robberPlaced = true; }
        float dx = robberGoal.x - robberPos.x, dy = robberGoal.y - robberPos.y;
        bool walking = dx * dx + dy * dy > 4.f;
        float bobScale = 1.3f * canvas.zoom;                   // world scale chosen so Bob is ~105 px tall on screen on EVERY level
        Cartoon::robber(w, robberPos, bobScale, app.time(), walking, dx < -1.f ? -1 : 1, app.save.outfit());
    }

    void update(double dt) override {
        clockT += dt;
        frameDt = dt;
        anim.update(dt);
        app.animSound(anim, lastAnimIdx);
        {   // quiet siren while the alarm is nearly full; a "thaw" when TIMEFREEZE / GHOSTMODE end
            float alert = level->score.capacity > 0 ? clamp01((float)level->score.alarm / (float)level->score.capacity) : 0.f;
            bool frozenNow = level->timeScale() == 0.0, ghostNow = level->ghost();
            app.sound.setSiren(level->status == LevelStatus::Playing && alert > 0.75f && !frozenNow);
            if ((wasFrozen && !frozenNow) || (wasGhost && !ghostNow)) app.sfx(Sfx::Thaw);
            wasFrozen = frozenNow;
            wasGhost = ghostNow;
        }
        updateEffects(dt);
        if (hintTimer > 0) hintTimer -= dt;
        if (level->status == LevelStatus::Playing) {
            level->tickCheats(dt);                              // GHOSTMODE / TIMEFREEZE count down in real time
            if (level->timeScale() > 0.0) playClock += dt;
            if (level->cheat.eye) {                             // TREASURE EYE: refresh the highlighted targets a few times a second
                eyeT -= dt;
                if (eyeT <= 0) {
                    eyeT = 0.25;
                    eyeIds.clear();
                    for (int id : level->hint().nodes) if (id >= 0) eyeIds.push_back(id);
                }
            }
        }
        if (level->status == LevelStatus::Playing && level->timed) {
            std::string bt = preTree();
            level->update(dt * level->timeScale());               // TIMEFREEZE: timers get no time
            if (level->logVersion != seenVersion && !level->log.empty()) loadAnimation(bt, {}, 0);
            if (level->status != LevelStatus::Playing && endTimer < 0) endTimer = 0;
        }
        if (endTimer >= 0 && anim.finished()) {
            endTimer += dt;
            if (endTimer > (level->status == LevelStatus::Won ? 1.5 : 1.1)) {
                app.switchTo(app.makeResult(mv(level)));
                return;
            }
        }
        buildButtons();
    }

    // visual feedback of the active cheats: icy / ghostly tint over the canvas and a plaque with the seconds left
    void drawCheatOverlays(sf::RenderWindow& w) {
        sf::FloatRect cr = canvasRect();
        const CheatEffects& c = level->cheat;
        auto tint = [&](sf::Color col) {
            sf::RectangleShape r(sf::Vector2f(cr.width, cr.height));
            r.setPosition(cr.left, cr.top);
            r.setFillColor(col);
            w.draw(r);
        };
        if (c.freezeLeft > 0) {                                 // frozen: icy tint, frost glow and drifting snow
            tint(sf::Color(110, 200, 255, 36));
            drawGlow(w, cr, 8.f, sf::Color(120, 215, 255), 0.5f + 0.2f * (float)std::sin(clockT * 3.0));
            for (int k = 0; k < 30; ++k) {
                float ph = (float)std::fmod(clockT * 0.12 + hash01(k), 1.0);
                sf::CircleShape flake(1.5f + 1.8f * hash01(k + 7), 8);
                flake.setPosition(cr.left + hash01(k + 50) * cr.width, cr.top + ph * cr.height);
                flake.setFillColor(sf::Color(240, 250, 255, 170));
                w.draw(flake);
            }
        }
        if (c.ghostLeft > 0) {                                  // ghost mode: pale blue tint and rising wisps
            tint(sf::Color(190, 215, 255, 26));
            drawGlow(w, cr, 8.f, sf::Color(170, 200, 255), 0.45f + 0.2f * (float)std::sin(clockT * 2.4));
            for (int k = 0; k < 10; ++k) {
                float ph = (float)std::fmod(clockT * 0.1 + hash01(k + 20), 1.0);
                sf::CircleShape wisp(3.f + 4.f * hash01(k + 3), 12);
                wisp.setPosition(cr.left + hash01(k + 60) * cr.width, cr.top + cr.height - ph * cr.height);
                wisp.setFillColor(sf::Color(215, 230, 255, (sf::Uint8)(110 * (1.f - ph))));
                w.draw(wisp);
            }
        }
        float x = cr.left + 14.f, y = cr.top + 12.f;
        auto tag = [&](int icon, const std::string& text) {
            Ui::plaque(w, app.fonts, sf::FloatRect(x, y, 210.f, 34.f), text, icon, clockT);
            y += 40.f;
        };
        if (c.ghostLeft > 0) tag(UiIcon::Ghost, "GHOST " + std::to_string((int)std::ceil(c.ghostLeft)) + " s");
        if (c.freezeLeft > 0) tag(UiIcon::Clock, "FROZEN " + std::to_string((int)std::ceil(c.freezeLeft)) + " s");
        if (c.eye) tag(UiIcon::Eye, "TREASURE EYE");
        if (c.master) tag(UiIcon::Key, "MASTER KEY");
    }

    void drawHud(sf::RenderWindow& w) {
        sf::FloatRect r = rightPanel();
        drawPanel(w, r, Theme::Panel(), Theme::PanelEdge());
        const Fonts& f = app.fonts;
        float x = r.left + 14, y = r.top + 10, width = r.width - 28;
        const LevelDef& d = level->def;
        std::string head = level->isEndless() ? "ENDLESS MODE" : "ACT " + std::to_string(d.act) + "  \xC2\xB7  " + d.actTitle;
        // section heading: gold label followed by a thin rule, so every block of the panel is clearly separated
        auto section = [&](const std::string& label) {
            float lw = drawText(w, f.ui(), label, x, y, 13, Theme::Gold());
            sf::RectangleShape rule(sf::Vector2f(maxOf(0.f, width - lw - 12.f), 2.f));
            rule.setPosition(x + lw + 10.f, y + 8.f);
            rule.setFillColor(withAlpha(Theme::Gold(), 0.35f));
            w.draw(rule);
            y += 26.f;
        };
        drawText(w, f.ui(), head, x, y, 13, Theme::Gold());
        y += 24.f;
        {   // level title: big outlined lettering (shrinks only if the name is very long)
            std::string title = (level->isEndless() ? "" : d.id + "  ") + d.title;
            unsigned ts = 28;
            while (ts > 15 && roleWidth(f, TypeRole::Heading, title, ts) > width) --ts;
            drawRole(w, f, TypeRole::Heading, title, x, y - 2.f, ts, false, sf::Color(255, 240, 200));
            y += ts + 18.f;
        }
        {   // HUD plaques: elapsed time, alarm and score (every value is repeated as text below, so icons are never the only signal)
            int secs = (int)playClock;   // time played (frozen by TIMEFREEZE)
            std::string tm = std::string(secs / 60 < 10 ? "0" : "") + std::to_string(secs / 60) + ":" + (secs % 60 < 10 ? "0" : "") + std::to_string(secs % 60);
            std::string txt[3];
            int ico[3];
            int n = 0;
            txt[n] = tm; ico[n++] = UiIcon::Clock;
            if (!level->isEndless()) { txt[n] = std::to_string(level->score.alarm) + " / " + std::to_string(level->score.capacity); ico[n++] = UiIcon::Siren; }
            txt[n] = std::to_string(level->finalScore()); ico[n++] = UiIcon::Coin;
            // the round badge hangs out to the left of each plaque, so keep it clear of the panel edge and of its neighbour
            float inset = 10.f, gap = 16.f, pw = (width - inset - gap * (n - 1)) / n;
            for (int k = 0; k < n; ++k)
                Ui::plaque(w, f, sf::FloatRect(x + inset + k * (pw + gap), y + 2.f, pw, 34.f), txt[k], ico[k], clockT);
            y += 54.f;
        }
        // alarm meter + stats card
        if (!level->isEndless()) {
            const ScoreState& s = level->score;
            Cartoon::guard(w, f.ui(), sf::Vector2f(x + 16, y + 9), 13.f,
                           s.capacity > 0 ? (float)s.alarm / s.capacity : 0.f, clockT);
            float frac = s.capacity > 0 ? minOf(1.f, (float)s.alarm / s.capacity) : 0.f;
            sf::FloatRect bar(x + 60, y, width - 60, 18);
            if (frac >= 0.85f) {                       // nearly caught: the meter throbs red
                float pulse = 0.5f + 0.5f * (float)std::sin(clockT * 9.0);
                drawGlow(w, bar, 9.f, Theme::Violation(), 0.5f + 0.5f * pulse);
            }
            if (alarmBumpT > 0) drawGlow(w, bar, 9.f, Theme::Warning(), (float)(alarmBumpT / 0.3));
            drawRoundRect(w, bar, 9.f, sf::Color(34, 34, 46), Theme::PanelEdge(), 1.f);
            sf::Color fc = frac < 0.6f ? Theme::Balanced() : frac < 0.85f ? Theme::Warning() : Theme::Violation();
            if (frac > 0.f) {
                sf::FloatRect fill(bar.left, bar.top, maxOf(bar.height, bar.width * frac), bar.height);
                drawRoundRect(w, fill, 9.f, fc, sf::Color::Transparent);
                drawRoundRect(w, sf::FloatRect(fill.left + 3, fill.top + 2, fill.width - 6, 6), 3.f,
                              sf::Color(255, 255, 255, 50), sf::Color::Transparent);
            }
            for (int k = 1; k < 10; ++k) {            // tick marks every 10 %
                sf::RectangleShape tick(sf::Vector2f(1.f, 5.f));
                tick.setPosition(bar.left + bar.width * k / 10.f, bar.top + bar.height - 5.f);
                tick.setFillColor(sf::Color(0, 0, 0, 90));
                w.draw(tick);
            }
            drawText(w, f.ui(), std::to_string(s.alarm) + " / " + std::to_string(s.capacity), bar.left + bar.width / 2 + 1, y + 1, 13, sf::Color(0, 0, 0, 140), true);
            drawText(w, f.ui(), std::to_string(s.alarm) + " / " + std::to_string(s.capacity), bar.left + bar.width / 2, y, 13, Theme::Text(), true);
            y += 36.f;
            // stats card: label on the left, value on the right
            int stars = s.stars(true);
            if (level->cheat.used && stars > 1) stars = 1;          // an in-level cheat caps the result at one star
            std::string st;
            for (int i = 0; i < 3; ++i) st += i < stars ? "\xE2\x98\x85" : "\xE2\x98\x86";
            sf::FloatRect card(x, y, width, 4 * 27.f + 16.f);
            drawRoundRect(w, card, 10.f, sf::Color(40, 24, 26, 200), Theme::PanelEdge(), 2.f);
            float ry = card.top + 10.f;
            auto row = [&](const std::string& label, const std::string& value, sf::Color vc) {
                drawText(w, f.regular, label, card.left + 14.f, ry, 14, Theme::Dim());
                bool sym = value.find("\xE2") != std::string::npos;                      // stars need the DejaVu symbols; numbers use Barlow
                const sf::Font& vf = sym ? f.symbols : f.hud();
                unsigned vs = sym ? 15 : 18;
                drawText(w, vf, value, card.left + card.width - 14.f - textWidth(vf, value, vs), ry - (sym ? 1.f : 2.f), vs, vc);
                ry += 27.f;
            };
            row("Steps taken", std::to_string(s.steps) + " / " + std::to_string(s.capacity) + "   (optimal " + std::to_string(s.optimal) + ")", Theme::Text());
            row("Penalties", std::to_string(s.penalties) + (s.penaltyPoints ? "   (-" + std::to_string(s.penaltyPoints) + " pts)" : ""),
                s.penalties > 0 ? Theme::Warning() : Theme::Ok());
            row("Score", std::to_string(level->finalScore()), Theme::Gold());
            row("On track for", st + (level->cheat.used ? "   (cheat used)" : s.hintUsed ? "   (hint used)" : ""), Theme::Gold());
            y = card.top + card.height + 18.f;
        }
        section("OBJECTIVE");
        {   // the objective sits in its own framed box with a gold accent bar
            List<std::string> ol = wrapText(f.ui(), level->objective(), 15, width - 32.f);
            float oh = (float)ol.size() * 21.f + 18.f;
            sf::FloatRect ob(x, y, width, oh);
            drawRoundRect(w, ob, 10.f, sf::Color(40, 24, 26, 200), Theme::PanelEdge(), 2.f);
            drawRoundRect(w, sf::FloatRect(ob.left + 6.f, ob.top + 9.f, 4.f, oh - 18.f), 2.f, Theme::Gold(), sf::Color::Transparent);
            for (size_t k = 0; k < ol.size(); ++k)
                drawText(w, f.ui(), ol[k], ob.left + 20.f, ob.top + 9.f + (float)k * 21.f, 15, Theme::Text());
            y += oh + 18.f;
        }
        {
            auto notes = level->info();
            if (notes.size() > 0) {
                section("FIELD NOTES");
                for (auto& line : notes) y = drawWrapped(w, f.regular, line, x, y, 13, Theme::Dim(), width, 4) + 6.f;   // a little air between separate notes
                y += 14.f;
            }
        }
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
            numberBox.draw(w, f, app.time());
            levelButtons.back().rect = sf::FloatRect(x + 150, y, 120, 34);
            y += 44;
            List<Button> others;
            for (size_t i = 0; i + 1 < levelButtons.size(); ++i) others.push_back(levelButtons[i]);
            y = layoutButtons(others, x, y, width, 34, 8, &f.regular) + 8;
            for (size_t i = 0; i < others.size(); ++i) levelButtons[i].rect = others[i].rect;
        } else {
            if (!levelButtons.empty()) section("ACTIONS");
            y = layoutButtons(levelButtons, x, y, width, 38, 10, &f.regular) + 8;
        }
        for (auto& b : levelButtons) b.draw(w, f, app.mouse);
    }

    float backdropDim() const override { return 0.62f; }

    void draw(sf::RenderWindow& w) override {
        const Fonts& f = app.fonts;
        // title bar
        drawRole(w, f, TypeRole::Heading, "VAULT HEIST", 14, 6, 26, false);
        {   float mx0 = 14.f + roleWidth(f, TypeRole::Heading, "VAULT HEIST", 26) + 18.f;
            drawText(w, f.regular, ellipsize(f.regular, level->def.mission, 14, canvasRect().left + canvasRect().width - mx0), mx0, 16, 14, Theme::Dim()); }

        // ----- canvas
        sf::FloatRect cr = canvasRect();
        drawPanel(w, cr, Theme::PanelDeep(), Theme::PanelEdge());
        {   // animated multi-floor building with patrollers (act = theme, level 5 = finale)
            const std::string& lid = level->def.id;
            int lno = (lid.size() >= 3 && lid[1] == '.') ? lid[2] - '0' : 1;
            float alert = level->score.capacity > 0 ? clamp01((float)level->score.alarm / (float)level->score.capacity) : 0.f;
            BuildingState bs;
            bs.alert = alert;
            bs.bump = alarmBumpT > 0;
            bs.frozen = level->timeScale() == 0.0;
            bs.ghost = level->ghost();
            bs.outcome = level->status == LevelStatus::Won ? 1 : level->status == LevelStatus::Lost ? 2 : 0;
            building_.draw(w, cr, level->def.act, lno, Dungeon::seedFromId(lid), app.time(), bs);
        }
        if (shakeT > 0) drawGlow(w, cr, 8.f, Theme::Violation(), (float)minOf(1.0, shakeT / 0.4));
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
        if (level->cheat.eye) { eyeDecor.lv = level.get(); sc.decor = &eyeDecor; }
        sc.hoverId = hoverId;
        sc.selectedId = level->selected();
        sc.pulse = 0.5f + 0.5f * (float)std::sin(clockT * 6.0);
        if (hintTimer > 0) sc.hintIds = hint.nodes;
        if (level->cheat.eye && !eyeIds.empty()) sc.hintIds = eyeIds;
        if (!animating) sc.ghosts = level->ghosts();
        if (draggingNode) { sc.dragId = -1; }
        if (!fitted) {
            auto pos = app.layout.layoutTree(sc.cur->snap);
            if (!pos.empty()) { canvas.fit(pos); fitted = true; }
        }
        {   // follow BEFORE drawing, using the layouts of both ends of the animation step, so no frame ever shows the graph outside the picture
            List<NodePos> hull = app.layout.layoutTree(sc.cur->snap);
            if (sc.prev && sc.prev != sc.cur) for (auto& np : app.layout.layoutTree(sc.prev->snap)) hull.push_back(np);
            canvas.follow(hull, frameDt);
        }
        if (shakeT > 0) {                          // shake the vault (view only; hit tests use the real view)
            float amp = 9.f * (float)(shakeT / 0.4) * canvas.zoom;
            sf::View v = canvas.view;
            v.move(amp * (float)std::sin(clockT * 70.0), amp * 0.4f * (float)std::cos(clockT * 53.0));
            w.setView(v);
        } else {
            w.setView(canvas.view);
        }
        drawFlashlight(w, cr);
        drawRobber(w, sc);                         // Bob is drawn BEHIND the rooms and labels so he never hides numbers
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

        // ----- heap array view
        cellRects.clear();
        if (isHeap()) {
            sf::FloatRect ar = arrayRect();
            drawPanel(w, ar, Theme::PanelDeep(), Theme::PanelEdge());
            cellRects = app.renderer.drawHeapArray(w, sc, ar);
        }
        // ----- token tray (reconstruction)
        tokenRects.clear();
        auto toks = level->tokens();
        if (!toks.empty()) {
            sf::FloatRect tr(cr.left, cr.top + cr.height + 6, cr.width, 62);
            drawPanel(w, tr, Theme::PanelDeep(), Theme::PanelEdge());
            drawText(w, f.ui(), "TOKENS - drag onto a room", tr.left + 10, tr.top + 4, 12, Theme::Gold());
            for (size_t i = 0; i < toks.size(); ++i) {
                sf::FloatRect r(tr.left + 10 + i * 58.f, tr.top + 22, 50, 34);
                tokenRects.push_back(r);
                if ((int)i == tokenDrag) continue;
                drawPanel(w, r, Theme::Gold(), Theme::Ink());
                drawText(w, f.ui(), std::to_string(toks[i]), r.left + 25, r.top + 7, 16, Theme::Ink(), true);
            }
            if (tokenDrag >= 0 && tokenDrag < (int)toks.size()) {
                sf::FloatRect r(tokenPos.x - 25, tokenPos.y - 17, 50, 34);
                drawPanel(w, r, sf::Color(255, 224, 120), Theme::Ink());
                drawText(w, f.ui(), std::to_string(toks[tokenDrag]), r.left + 25, r.top + 7, 16, Theme::Ink(), true);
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
        // toolbar row(s); everything below is placed from where the buttons end,
        // so nothing can overlap even if the window is narrow
        {   // compact toolbar: ONE row of small buttons (13 px labels); padding shrinks if the window is narrow
            float limit = bp.width - 215.f, pad = 22.f, total = 0.f;
            for (auto& b : toolButtons) {
                std::string lbl = b.key.empty() ? b.label : b.label + " [" + b.key + "]";
                total += maxOf(32.f, textWidth(f.ui(), lbl, 13) + pad) + 5.f;
            }
            if (total > limit && toolButtons.size() > 0) pad = maxOf(8.f, pad - (total - limit) / (float)toolButtons.size());
            float bx = bp.left;
            for (auto& b : toolButtons) {
                std::string lbl = b.key.empty() ? b.label : b.label + " [" + b.key + "]";
                float bw = maxOf(32.f, textWidth(f.ui(), lbl, 13) + pad);
                b.rect = sf::FloatRect(bx, ty, bw, 26.f);
                bx += bw + 5.f;
            }
        }
        float rowEnd = ty + 26.f;
        for (auto& b : toolButtons) b.draw(w, f, app.mouse);
        speedSlider.rect = sf::FloatRect(bp.left + bp.width - 200, ty + 13, 190, 12);
        speedSlider.draw(w, f, speedLabel(app.save.speed));
        scrubber = sf::FloatRect(bp.left, rowEnd + 8, bp.width, 10);
        drawPanel(w, scrubber, sf::Color(40, 40, 52), Theme::PanelEdge());
        float shown = anim.active() ? anim.progress() : 0.f;
        if (shown > 0.f)
            drawRoundRect(w, sf::FloatRect(scrubber.left, scrubber.top, maxOf(scrubber.height, scrubber.width * shown),
                                           scrubber.height), 5.f, Theme::Gold(), sf::Color::Transparent);
        std::string fr = "event " + std::to_string(anim.active() ? anim.index() : 0) + " / " +
                         std::to_string(anim.active() ? anim.count() - 1 : 0);
        drawText(w, f.regular, fr, scrubber.left + scrubber.width - textWidth(f.regular, fr, 11) - 10,
                 scrubber.top + 18, 11, Theme::Dim());
        // colour legend: sits between the toolbar / timeline and the event log (same line as the event counter on the right)
        drawRoundRect(w, sf::FloatRect(bp.left, scrubber.top + 12.f, bp.width, 22.f), 8.f, sf::Color(22, 11, 12, 200), Theme::PanelEdge(), 2.f);   // dark strip keeps the legend readable
        app.renderer.drawLegend(w, sf::Vector2f(bp.left + 10.f, scrubber.top + 16.f));
        float logTop = scrubber.top + 38;
        drawEventLog(w, f, sf::FloatRect(bp.left, logTop, bp.width, bp.top + bp.height - logTop), history, anim);

        drawHud(w);
        drawEffects(w);
        drawCheatOverlays(w);
        if (hintTimer > 0 && !hint.text.empty()) {       // hint popup: green board with a lightbulb, fades out at the end
            sf::FloatRect cr2 = canvasRect();
            float bw = minOf(640.f, cr2.width - 60.f);
            float pop = (float)minOf(1.0, hintTimer / 0.4);
            sf::FloatRect hb(cr2.left + (cr2.width - bw) / 2.f, cr2.top + cr2.height - 74.f + (1.f - pop) * 30.f, bw, 62.f);
            Ui::hintBoard(w, f, hb, "HINT: " + hint.text, clockT);
        }
    }

    BuildingBackground building_;   // animated building with patrollers behind the tree / heap

    // faint stone-tile grid on the canvas floor
    void drawVaultFloor(sf::RenderWindow& w, sf::FloatRect cr) {
        sf::Color c(255, 255, 255, 7);
        for (float gx = cr.left + 40.f; gx < cr.left + cr.width - 4.f; gx += 40.f) {
            sf::RectangleShape l(sf::Vector2f(1.f, cr.height - 8.f));
            l.setPosition(gx, cr.top + 4.f);
            l.setFillColor(c);
            w.draw(l);
        }
        for (float gy = cr.top + 40.f; gy < cr.top + cr.height - 4.f; gy += 40.f) {
            sf::RectangleShape l(sf::Vector2f(cr.width - 8.f, 1.f));
            l.setPosition(cr.left + 4.f, gy);
            l.setFillColor(c);
            w.draw(l);
        }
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
