// Menu, campaign map + briefing, result, leaderboard and settings screens.
#include "../core/Algo.h"
#include "../core/Box.h"
#include <cmath>
#include "../game/LevelTypes.h"
#include "App.h"
#include "Theme.h"

namespace {

std::string starString(int n) {
    std::string s;
    for (int i = 0; i < 3; ++i) s += i < n ? "\xE2\x98\x85" : "\xE2\x98\x86";
    return s;
}

// ============================================================================
class MenuScreen : public Screen {
    List<Button> buttons;
    double t = 0;

public:
    explicit MenuScreen(App& a) : Screen(a) {}
    void layout() {
        buttons = {Button{{}, "Campaign", "campaign"}, Button{{}, "Endless", "endless"}};
        if (app.save.hasEndless) buttons.push_back(Button{{}, "Continue Endless", "resume"});
        buttons.push_back(Button{{}, "Sandbox", "sandbox"});
        buttons.push_back(Button{{}, "Leaderboard", "leaderboard"});
        buttons.push_back(Button{{}, "Settings", "settings"});
        buttons.push_back(Button{{}, "Quit", "quit"});
        float cx = app.size().x / 2.f, y = 380;
        for (auto& b : buttons) { b.rect = sf::FloatRect(cx - 150, y, 300, 44); y += 54; }
    }
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) { app.quit(); return; }
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        layout();
        for (auto& b : buttons) {
            if (!b.contains(app.mouse)) continue;
            const LevelDef* en = app.levels.endless();
            if (b.id == "campaign") app.switchTo(app.makeMap());
            else if (b.id == "endless" && en) { app.save.hasEndless = false; app.switchTo(app.makeLevel(en->id)); }
            else if (b.id == "resume" && en) app.switchTo(app.makeLevel(en->id, true));
            else if (b.id == "sandbox") app.switchTo(app.makeSandbox());
            else if (b.id == "leaderboard") app.switchTo(app.makeLeaderboard());
            else if (b.id == "settings") app.switchTo(app.makeSettings());
            else if (b.id == "quit") app.quit();
            return;
        }
    }
    void update(double dt) override { t += dt; }
    void draw(sf::RenderWindow& w) override {
        layout();
        float cx = app.size().x / 2.f;
        // a little animated vault door ABOVE the title (no overlap)
        const float doorY = 105.f, doorR = 70.f;
        sf::CircleShape door(doorR, 60);
        door.setOrigin(doorR, doorR);
        door.setPosition(cx, doorY);
        door.setFillColor(sf::Color(40, 42, 58));
        door.setOutlineThickness(5);
        door.setOutlineColor(Theme::Gold());
        w.draw(door);
        for (int i = 0; i < 6; ++i) {
            float a = (float)(t * 0.6 + i * 3.14159 / 3);
            sf::RectangleShape spoke(sf::Vector2f(doorR - 12.f, 5));
            spoke.setOrigin(0, 2.5f);
            spoke.setPosition(cx, doorY);
            spoke.setRotation(a * 180.f / 3.14159f);
            spoke.setFillColor(Theme::Edge());
            w.draw(spoke);
        }
        sf::CircleShape hub(12.f, 30);
        hub.setOrigin(12.f, 12.f);
        hub.setPosition(cx, doorY);
        hub.setFillColor(Theme::Gold());
        w.draw(hub);
        drawText(w, app.fonts.bold, "VAULT HEIST", cx, 195, 50, Theme::Gold(), true);
        drawText(w, app.fonts.regular, "The Living Vault - learn trees and heaps by breaking into them", cx, 268, 17, Theme::Text(), true);
        drawText(w, app.fonts.regular, "Stars collected: " + std::to_string(app.save.totalStars()) + " / " +
                                           std::to_string(3 * app.levels.campaign().size()), cx, 306, 15, Theme::Dim(), true);
        for (auto& b : buttons) b.draw(w, app.fonts, app.mouse);
    }
};

// ============================================================================
class MapScreen : public Screen {
    struct Card { sf::FloatRect r; const LevelDef* d; bool open; };
    List<Card> cards;
    const LevelDef* briefing = nullptr;
    Box<Level> preview;
    Button start{{}, "Start heist", "start"}, cancel{{}, "Back", "back"}, back{{}, "Main menu", "menu"};

public:
    explicit MapScreen(App& a) : Screen(a) {}
    void layout() {
        cards.clear();
        auto acts = app.levels.acts();
        float colW = (app.size().x - 60) / maxOf<size_t>(1, acts.size());
        for (size_t c = 0; c < acts.size(); ++c) {
            float x = 30 + c * colW, y = 130;
            for (auto* d : app.levels.levelsOfAct(acts[c])) {
                cards.push_back({sf::FloatRect(x + 8, y, colW - 16, 104), d, app.unlocked(d->id)});
                y += 116;
            }
        }
        back.rect = sf::FloatRect(30, 20, 150, 36);
    }
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
            if (briefing) briefing = nullptr;
            else app.switchTo(app.makeMenu());
            return;
        }
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        if (briefing) {
            if (start.contains(app.mouse)) app.switchTo(app.makeLevel(briefing->id));
            else if (cancel.contains(app.mouse)) briefing = nullptr;
            return;
        }
        layout();
        if (back.contains(app.mouse)) { app.switchTo(app.makeMenu()); return; }
        for (auto& c : cards)
            if (c.open && c.r.contains(app.mouse)) {
                briefing = c.d;
                preview = createLevel(*c.d);
                return;
            }
    }
    void draw(sf::RenderWindow& w) override {
        layout();
        const Fonts& f = app.fonts;
        drawText(w, f.bold, "CAMPAIGN MAP", app.size().x / 2, 22, 30, Theme::Gold(), true);
        back.draw(w, f, app.mouse);
        auto acts = app.levels.acts();
        float colW = (app.size().x - 60) / maxOf<size_t>(1, acts.size());
        for (size_t c = 0; c < acts.size(); ++c)
            drawText(w, f.bold, "ACT " + std::to_string(acts[c]) + ": " + app.levels.actTitle(acts[c]),
                     30 + c * colW + colW / 2, 90, 17, Theme::Gold(), true);
        for (auto& c : cards) {
            bool hot = c.open && c.r.contains(app.mouse) && !briefing;
            drawPanel(w, c.r, c.open ? (hot ? sf::Color(60, 60, 84) : Theme::Panel()) : sf::Color(26, 26, 32),
                      hot ? Theme::Gold() : Theme::PanelEdge());
            int st = app.save.stars(c.d->id);
            drawText(w, f.bold, c.d->id + "  " + c.d->title, c.r.left + 10, c.r.top + 8, 15, c.open ? Theme::Text() : Theme::Dim());
            drawWrapped(w, f.regular, c.d->concept_, c.r.left + 10, c.r.top + 32, 12, Theme::Dim(), c.r.width - 20, 2);
            if (c.open) {
                drawText(w, f.regular, starString(st), c.r.left + 10, c.r.top + 76, 18, Theme::Gold());
                if (app.save.best(c.d->id) > 0)
                    drawText(w, f.regular, "best " + std::to_string(app.save.best(c.d->id)), c.r.left + c.r.width - 90, c.r.top + 80, 13, Theme::Dim());
            } else {
                drawText(w, f.regular, "LOCKED - earn a star on the previous level", c.r.left + 10, c.r.top + 80, 12, Theme::Dim());
            }
        }
        if (briefing) {
            sf::RectangleShape shade(app.size());
            shade.setFillColor(sf::Color(0, 0, 0, 170));
            w.draw(shade);
            sf::FloatRect r(app.size().x / 2 - 330, 150, 660, 430);
            drawPanel(w, r, Theme::Panel(), Theme::Gold());
            float x = r.left + 30, y = r.top + 24, wd = r.width - 60;
            drawText(w, f.bold, "LEVEL BRIEFING", x, y, 14, Theme::Gold());
            y += 26;
            y = drawWrapped(w, f.bold, briefing->id + "  " + briefing->title, x, y, 24, Theme::Text(), wd) + 10;
            drawText(w, f.bold, "MISSION", x, y, 13, Theme::Gold());
            y = drawWrapped(w, f.regular, briefing->mission, x, y + 18, 16, Theme::Text(), wd) + 10;
            drawText(w, f.bold, "CONCEPT", x, y, 13, Theme::Gold());
            y = drawWrapped(w, f.regular, briefing->concept_, x, y + 18, 16, Theme::Text(), wd) + 10;
            if (preview) {
                drawText(w, f.bold, "SECURITY", x, y, 13, Theme::Gold());
                y = drawWrapped(w, f.regular, "Optimal route: " + std::to_string(preview->score.optimal) +
                                                  " steps. Alarm capacity: " + std::to_string(preview->score.capacity) +
                                                  " (ceil(1.5 x optimal) + 2). " + preview->objective(),
                                x, y + 18, 15, Theme::Text(), wd);
            }
            start.rect = sf::FloatRect(r.left + r.width - 220, r.top + r.height - 64, 190, 44);
            cancel.rect = sf::FloatRect(r.left + 30, r.top + r.height - 64, 120, 44);
            start.highlight = true;
            start.draw(w, f, app.mouse);
            cancel.draw(w, f, app.mouse);
        }
    }
};

// ============================================================================
class ResultScreen : public Screen {
    Box<Level> level;
    List<Button> buttons;
    TextBox name;
    bool recorded = false;
    int rank = 0;

public:
    ResultScreen(App& a, Box<Level> l) : Screen(a), level(mv(l)) {
        name.text = "Thief";
        name.maxLen = 16;
        if (!level->isEndless()) {
            app.save.record(level->def.id, level->stars(), level->status == LevelStatus::Won ? level->finalScore() : 0);
            app.persist();
        } else {
            app.save.hasEndless = false;
            app.persist();
        }
    }
    void layout() {
        buttons.clear();
        if (level->isEndless()) {
            if (!recorded) buttons.push_back(Button{{}, "Save score", "savescore"});
            buttons.push_back(Button{{}, "Play again", "retry"});
            buttons.push_back(Button{{}, "Leaderboard", "leaderboard"});
            buttons.push_back(Button{{}, "Main menu", "menu"});
        } else {
            buttons.push_back(Button{{}, "Retry", "retry"});
            const LevelDef* nx = app.levels.next(level->def.id);
            if (level->status == LevelStatus::Won && nx) buttons.push_back(Button{{}, "Next level", "next"});
            buttons.push_back(Button{{}, "Campaign map", "map"});
        }
        float total = buttons.size() * 190.f, x = app.size().x / 2 - total / 2;
        for (auto& b : buttons) { b.rect = sf::FloatRect(x, app.size().y - 140, 175, 46); x += 190; }
        buttons[0].highlight = true;
    }
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::TextEntered && level->isEndless() && !recorded) { name.typeChar(e.text.unicode); return; }
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        layout();
        for (auto& b : buttons) {
            if (!b.contains(app.mouse)) continue;
            if (b.id == "retry") app.switchTo(app.makeLevel(level->def.id));
            else if (b.id == "next") app.switchTo(app.makeLevel(app.levels.next(level->def.id)->id));
            else if (b.id == "map") app.switchTo(app.makeMap());
            else if (b.id == "menu") app.switchTo(app.makeMenu());
            else if (b.id == "leaderboard") app.switchTo(app.makeLeaderboard());
            else if (b.id == "savescore") {
                rank = app.leaderboard.add({name.text.empty() ? "Thief" : name.text, level->finalScore(), level->elapsed});
                app.leaderboard.save();
                recorded = true;
            }
            return;
        }
    }
    void draw(sf::RenderWindow& w) override {
        layout();
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2, y = 70;
        bool won = level->status == LevelStatus::Won;
        bool finalVault = won && level->def.id == "4.5";
        std::string title = level->isEndless() ? "THE VAULT COLLAPSED" : won ? (finalVault ? "FINAL VAULT UNLOCKED" : "HEIST SUCCESSFUL") : "CAUGHT!";
        drawText(w, f.bold, title, cx, y, 40, won || level->isEndless() ? Theme::Gold() : Theme::Error(), true);
        y += 64;
        if (!level->isEndless()) {
            drawText(w, f.regular, starString(level->stars()), cx, y, 56, Theme::Gold(), true);
            y += 84;
            const ScoreState& s = level->score;
            List<std::string> rows = {
                "Level " + level->def.id + "  " + level->def.title,
                "Steps " + std::to_string(s.steps) + "  versus optimal " + std::to_string(s.optimal),
                "Alarm " + std::to_string(s.alarm) + " / " + std::to_string(s.capacity) + "    Penalties " +
                    std::to_string(s.penalties) + (s.penaltyPoints ? " (-" + std::to_string(s.penaltyPoints) + " pts)" : ""),
                std::string(s.hintUsed ? "Hint used (max 2 stars)   " : "") + (s.undos ? "Undos " + std::to_string(s.undos) : ""),
                "Score " + std::to_string(level->finalScore())};
            for (auto& r : rows) { drawText(w, f.regular, r, cx, y, 18, Theme::Text(), true); y += 28; }
        } else {
            drawText(w, f.regular, "Survived " + std::to_string((int)level->elapsed) + " s", cx, y, 22, Theme::Text(), true);
            y += 34;
            drawText(w, f.bold, "Score " + std::to_string(level->finalScore()), cx, y, 26, Theme::Gold(), true);
            y += 50;
            if (!recorded) {
                drawText(w, f.regular, "Your name:", cx - 160, y + 8, 16, Theme::Text());
                name.rect = sf::FloatRect(cx - 60, y, 220, 36);
                name.focused = true;
                name.draw(w, f);
                y += 50;
            } else {
                drawText(w, f.regular, rank ? "Leaderboard rank #" + std::to_string(rank) : "Not in the top 10 this time",
                         cx, y, 18, Theme::Ok(), true);
                y += 40;
            }
        }
        y += 10;
        if (!level->winText.empty() || !level->message.empty()) {
            std::string txt = won ? level->winText : level->message;
            drawWrapped(w, f.regular, txt, cx - 380, y, 17, won ? Theme::Text() : Theme::Error(), 760);
        }
        if (finalVault && level->heap()) {
            std::string arr;
            for (int v : level->heap()->data()) arr += std::to_string(v) + "  ";
            drawText(w, f.bold, "Sorted treasure: " + arr, cx, app.size().y - 230, 20, Theme::Balanced(), true);
            drawText(w, f.bold, "\xE2\x98\x85 Achievement: Final Vault Unlocked \xE2\x98\x85", cx, app.size().y - 195, 20, Theme::Gold(), true);
        }
        for (auto& b : buttons) b.draw(w, f, app.mouse);
    }
};

// ============================================================================
class LeaderboardScreen : public Screen {
    Button back{{}, "Back", "back"};

public:
    explicit LeaderboardScreen(App& a) : Screen(a) {}
    void handle(const sf::Event& e) override {
        if ((e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) ||
            (e.type == sf::Event::MouseButtonPressed && back.contains(app.mouse)))
            app.switchTo(app.makeMenu());
    }
    void draw(sf::RenderWindow& w) override {
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2, y = 60;
        drawText(w, f.bold, "ENDLESS LEADERBOARD", cx, y, 32, Theme::Gold(), true);
        y += 70;
        auto& e = app.leaderboard.entries();
        if (e.empty()) drawText(w, f.regular, "No scores yet - survive Endless mode to get on the board.", cx, y, 18, Theme::Dim(), true);
        for (size_t i = 0; i < e.size(); ++i) {
            drawText(w, f.regular, "#" + std::to_string(i + 1), cx - 260, y, 20, Theme::Gold());
            drawText(w, f.regular, e[i].name, cx - 200, y, 20, Theme::Text());
            drawText(w, f.regular, std::to_string(e[i].score), cx + 80, y, 20, Theme::Text());
            drawText(w, f.regular, std::to_string((int)e[i].seconds) + " s", cx + 200, y, 20, Theme::Dim());
            y += 36;
        }
        back.rect = sf::FloatRect(cx - 80, app.size().y - 100, 160, 44);
        back.draw(w, f, app.mouse);
    }
};

// ============================================================================
class SettingsScreen : public Screen {
    Slider speed;
    Button debug{{}, "", "debug"}, reset{{}, "Reset campaign progress", "reset"}, back{{}, "Back", "back"};
    bool confirm = false;

public:
    explicit SettingsScreen(App& a) : Screen(a) {
        speed.label = "Animation speed";
        speed.value = (float)((app.save.speed - 0.25) / 2.75);
    }
    void layout() {
        float cx = app.size().x / 2;
        speed.rect = sf::FloatRect(cx - 200, 200, 400, 14);
        debug.label = std::string("Debug validator after every action: ") + (app.debugValidate ? "ON" : "OFF");
        debug.rect = sf::FloatRect(cx - 220, 270, 440, 44);
        reset.label = confirm ? "Click again to really reset" : "Reset campaign progress";
        reset.rect = sf::FloatRect(cx - 220, 330, 440, 44);
        back.rect = sf::FloatRect(cx - 80, app.size().y - 100, 160, 44);
    }
    void handle(const sf::Event& e) override {
        layout();
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) { app.persist(); app.switchTo(app.makeMenu()); }
        if (e.type == sf::Event::MouseButtonPressed) {
            if (speed.press(app.mouse)) app.save.speed = 0.25 + 2.75 * speed.value;
            else if (debug.contains(app.mouse)) app.debugValidate = !app.debugValidate;
            else if (reset.contains(app.mouse)) {
                if (confirm) {
                    SaveManager fresh("savegame.txt");
                    fresh.speed = app.save.speed;
                    fresh.save();
                    app.save.load();
                    confirm = false;
                } else confirm = true;
            } else if (back.contains(app.mouse)) { app.persist(); app.switchTo(app.makeMenu()); }
        }
        if (e.type == sf::Event::MouseMoved && speed.dragging) { speed.drag(app.mouse); app.save.speed = 0.25 + 2.75 * speed.value; }
        if (e.type == sf::Event::MouseButtonReleased) speed.release();
    }
    void draw(sf::RenderWindow& w) override {
        layout();
        const Fonts& f = app.fonts;
        drawText(w, f.bold, "SETTINGS", app.size().x / 2, 70, 32, Theme::Gold(), true);
        char s[16];
        snprintf(s, sizeof s, "x%.2f", app.save.speed);
        speed.draw(w, f, s);
        debug.draw(w, f, app.mouse);
        reset.draw(w, f, app.mouse);
        drawWrapped(w, f.regular,
                    "Controls: click rooms to select or answer, drag a room onto its parent to rotate it, drag tokens "
                    "onto rooms, mouse wheel to zoom, right-drag or drag the background to pan. Keys: Space play/pause, "
                    "Left/Right step through events, Z undo, H hint, F fit, Esc menu.",
                    app.size().x / 2 - 320, 410, 15, Theme::Dim(), 640);
        back.draw(w, f, app.mouse);
    }
};

} // namespace

Box<Screen> App::makeMenu() { return makeBox<MenuScreen>(*this); }
Box<Screen> App::makeMap() { return makeBox<MapScreen>(*this); }
Box<Screen> App::makeResult(Box<Level> l) { return makeBox<ResultScreen>(*this, mv(l)); }
Box<Screen> App::makeLeaderboard() { return makeBox<LeaderboardScreen>(*this); }
Box<Screen> App::makeSettings() { return makeBox<SettingsScreen>(*this); }
