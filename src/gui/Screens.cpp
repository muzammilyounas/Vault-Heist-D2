// Menu, campaign map + briefing, result, leaderboard and settings screens.
#include "../core/Algo.h"
#include "../core/Box.h"
#include <cmath>
#include "../game/LevelTypes.h"
#include "App.h"
#include "Theme.h"

namespace {

// small icon per act (DejaVu glyphs): traversal sparkle, key, scales, crown
std::string actIcon(int act) {
    switch (act) {
        case 1: return "\xE2\x9C\xA6";   // four-pointed star
        case 2: return "\xE2\x9A\xB7";   // key
        case 3: return "\xE2\x9A\x96";   // balance scales
        case 4: return "\xE2\x99\x9B";   // crown
        default: return "\xE2\x97\x88";  // diamond
    }
}

// a little padlock drawn from shapes
void drawLock(sf::RenderTarget& t, sf::Vector2f c, sf::Color col) {
    sf::CircleShape shackle(6.f, 20);
    shackle.setOrigin(6.f, 6.f);
    shackle.setPosition(c.x, c.y - 4.f);
    shackle.setFillColor(sf::Color::Transparent);
    shackle.setOutlineThickness(2.f);
    shackle.setOutlineColor(col);
    t.draw(shackle);
    drawRoundRect(t, sf::FloatRect(c.x - 8.f, c.y - 2.f, 16.f, 12.f), 2.f, col, sf::Color::Transparent);
    drawRoundRect(t, sf::FloatRect(c.x - 1.f, c.y + 2.f, 2.f, 4.f), 1.f, sf::Color(20, 20, 26), sf::Color::Transparent);
}

void drawStarRow(sf::RenderTarget& t, float x, float y, int n, float size) {
    for (int i = 0; i < 3; ++i) {
        sf::Vector2f c(x + size + i * size * 2.3f, y + size);
        if (i < n) drawStar(t, c, size, Theme::Gold(), 0.f, darken(Theme::Gold(), 0.4f), 1.f);
        else drawStar(t, c, size, sf::Color(50, 50, 62), 0.f, sf::Color(90, 88, 80), 1.f);
    }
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
        sf::CircleShape halo(doorR + 18.f, 60);
        halo.setOrigin(doorR + 18.f, doorR + 18.f);
        halo.setPosition(cx, doorY);
        halo.setFillColor(withAlpha(Theme::Gold(), 0.06f + 0.04f * (float)std::sin(t * 2.0)));
        w.draw(halo);
        w.draw(door);
        for (int i = 0; i < 12; ++i) {                // bolts around the door
            float a = i * 30.f * 3.14159265f / 180.f;
            sf::CircleShape bolt(3.f, 12);
            bolt.setOrigin(3.f, 3.f);
            bolt.setPosition(cx + (doorR - 7.f) * std::cos(a), doorY + (doorR - 7.f) * std::sin(a));
            bolt.setFillColor(sf::Color(196, 186, 150));
            w.draw(bolt);
        }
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
        drawText(w, app.fonts.bold, "VAULT HEIST", cx + 3, 199, 50, sf::Color(0, 0, 0, 150), true);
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
        drawText(w, f.bold, "CAMPAIGN MAP", app.size().x / 2 + 2, 24, 30, sf::Color(0, 0, 0, 140), true);
        drawText(w, f.bold, "CAMPAIGN MAP", app.size().x / 2, 22, 30, Theme::Gold(), true);
        drawText(w, f.regular, "Stars " + std::to_string(app.save.totalStars()) + " / " + std::to_string(3 * app.levels.campaign().size()),
                 app.size().x - 40 - textWidth(f.regular, "Stars 00 / 00", 15), 30, 15, Theme::Dim());
        back.draw(w, f, app.mouse);
        auto acts = app.levels.acts();
        float colW = (app.size().x - 60) / maxOf<size_t>(1, acts.size());
        // act banners: medallion with an icon + the act title
        for (size_t c = 0; c < acts.size(); ++c) {
            sf::FloatRect b(30 + c * colW + 8, 74, colW - 16, 42);
            drawRoundRect(w, sf::FloatRect(b.left + 2, b.top + 4, b.width, b.height), 10.f, sf::Color(0, 0, 0, 90), sf::Color::Transparent);
            drawRoundRect(w, b, 10.f, sf::Color(62, 48, 22), Theme::Gold(), 1.5f);
            drawRoundRect(w, sf::FloatRect(b.left + 3, b.top + 3, b.width - 6, 14), 7.f, sf::Color(255, 230, 160, 22), sf::Color::Transparent);
            sf::CircleShape med(17.f, 32);
            med.setOrigin(17.f, 17.f);
            med.setPosition(b.left + 24, b.top + b.height / 2);
            med.setFillColor(sf::Color(30, 26, 18));
            med.setOutlineThickness(2.f);
            med.setOutlineColor(Theme::Gold());
            w.draw(med);
            drawText(w, f.bold, actIcon(acts[c]), b.left + 24, b.top + b.height / 2 - 12, 18, Theme::Gold(), true);
            std::string title = "ACT " + std::to_string(acts[c]) + ": " + app.levels.actTitle(acts[c]);
            unsigned ts = textWidth(f.bold, title, 16) > b.width - 60 ? 13 : 16;
            drawText(w, f.bold, title, b.left + 46 + (b.width - 46) / 2, b.top + b.height / 2 - ts * 0.65f, ts, sf::Color(255, 232, 170), true);
        }
        // path lines between consecutive cards of the same act (drawn under the cards)
        for (size_t i = 0; i + 1 < cards.size(); ++i) {
            if (cards[i].d->act != cards[i + 1].d->act) continue;
            const sf::FloatRect& a = cards[i].r;
            const sf::FloatRect& b = cards[i + 1].r;
            bool lit = cards[i + 1].open;
            float x = a.left + a.width / 2;
            sf::RectangleShape path(sf::Vector2f(4.f, b.top - (a.top + a.height) + 12.f));
            path.setPosition(x - 2.f, a.top + a.height - 6.f);
            path.setFillColor(lit ? Theme::Gold() : sf::Color(70, 70, 80));
            w.draw(path);
            sf::CircleShape dot(5.f, 16);
            dot.setOrigin(5.f, 5.f);
            dot.setPosition(x, (a.top + a.height + b.top) / 2);
            dot.setFillColor(lit ? sf::Color(255, 220, 120) : sf::Color(80, 80, 90));
            w.draw(dot);
        }
        for (auto& c : cards) {
            bool hot = c.open && c.r.contains(app.mouse) && !briefing;
            int st = app.save.stars(c.d->id);
            if (hot) drawGlow(w, c.r, 8.f, Theme::Gold(), 0.9f);
            drawPanel(w, c.r, c.open ? (hot ? sf::Color(54, 56, 80) : Theme::Panel()) : sf::Color(24, 24, 30),
                      hot ? Theme::Gold() : Theme::PanelEdge());
            // accent strip: gold = cleared, blue = open, grey = locked
            sf::Color accent = !c.open ? sf::Color(70, 70, 78) : st > 0 ? Theme::Gold() : Theme::Visit();
            drawRoundRect(w, sf::FloatRect(c.r.left + 3, c.r.top + 8, 4, c.r.height - 16), 2.f, accent, sf::Color::Transparent);
            drawText(w, f.bold, c.d->id + "  " + c.d->title, c.r.left + 14, c.r.top + 8, 15, c.open ? Theme::Text() : Theme::Dim());
            drawWrapped(w, f.regular, c.d->concept_, c.r.left + 14, c.r.top + 32, 12, Theme::Dim(), c.r.width - 26, 2);
            if (c.open) {
                drawStarRow(w, c.r.left + 14, c.r.top + 74, st, 9.f);
                if (app.save.best(c.d->id) > 0)
                    drawText(w, f.regular, "best " + std::to_string(app.save.best(c.d->id)), c.r.left + c.r.width - 90, c.r.top + 80, 13, Theme::Dim());
            } else {
                drawLock(w, sf::Vector2f(c.r.left + 24, c.r.top + 84), Theme::Dim());
                drawText(w, f.regular, "Locked - win the previous level first", c.r.left + 40, c.r.top + 80, 12, Theme::Dim());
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
    double t = 0;              // seconds on this screen (drives the star and score animations)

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
    void update(double dt) override { t += dt; }

    // three big stars pop in one after another; earned ones are gold with rays
    void drawBigStars(sf::RenderWindow& w, float cx, float cy, int earned) {
        bool won = level->status == LevelStatus::Won;
        if (won && earned > 0) {                         // slowly turning light rays
            float a = clamp01((float)(t - 0.2) / 0.6f);
            for (int k = 0; k < 16; ++k) {
                float ang = (float)(t * 12.0) + k * 22.5f;
                sf::ConvexShape ray(3);
                float r0 = 30.f, r1 = 210.f, half = 4.f * 3.14159265f / 180.f;
                float rad = ang * 3.14159265f / 180.f;
                ray.setPoint(0, sf::Vector2f(cx + r0 * std::cos(rad), cy + r0 * std::sin(rad)));
                ray.setPoint(1, sf::Vector2f(cx + r1 * std::cos(rad - half), cy + r1 * std::sin(rad - half)));
                ray.setPoint(2, sf::Vector2f(cx + r1 * std::cos(rad + half), cy + r1 * std::sin(rad + half)));
                ray.setFillColor(withAlpha(Theme::Gold(), a * 0.10f));
                w.draw(ray);
            }
        }
        for (int i = 0; i < 3; ++i) {
            float start = 0.35f + 0.35f * i;
            float k = easeOutBack(clamp01((float)(t - start) / 0.45f));
            if (k <= 0.f) continue;
            float size = (i == 1 ? 46.f : 38.f) * k;
            sf::Vector2f c(cx + (i - 1) * 105.f, cy + (i == 1 ? -8.f : 6.f));
            float rot = (1.f - clamp01((float)(t - start) / 0.45f)) * -140.f;
            if (i < earned) {
                sf::CircleShape halo(size * 1.25f, 32);
                halo.setOrigin(size * 1.25f, size * 1.25f);
                halo.setPosition(c);
                halo.setFillColor(withAlpha(Theme::Gold(), 0.12f + 0.06f * (float)std::sin(t * 4.0 + i)));
                w.draw(halo);
                drawStar(w, sf::Vector2f(c.x + 3, c.y + 5), size, sf::Color(0, 0, 0, 110), rot);
                drawStar(w, c, size, Theme::Gold(), rot, sf::Color(255, 240, 190), 1.5f);
                drawStar(w, sf::Vector2f(c.x, c.y - size * 0.08f), size * 0.55f, sf::Color(255, 236, 160), rot);
                // twinkles that burst when the star lands
                float land = (float)(t - start - 0.3);
                if (land > 0.f && land < 0.7f)
                    for (int s2 = 0; s2 < 8; ++s2) {
                        float ang = s2 * 45.f * 3.14159265f / 180.f + i;
                        float d = size * (1.1f + 1.6f * land);
                        drawStar(w, sf::Vector2f(c.x + d * std::cos(ang), c.y + d * std::sin(ang)), 6.f * (1.f - land / 0.7f),
                                 sf::Color(255, 230, 140), land * 300.f);
                    }
            } else {
                drawStar(w, sf::Vector2f(c.x + 3, c.y + 5), size, sf::Color(0, 0, 0, 90), rot);
                drawStar(w, c, size, sf::Color(44, 44, 56), rot, sf::Color(96, 92, 82), 1.5f);
            }
        }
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
        drawText(w, f.bold, title, cx + 2, y + 3, 40, sf::Color(0, 0, 0, 150), true);
        drawText(w, f.bold, title, cx, y, 40, won || level->isEndless() ? Theme::Gold() : Theme::Error(), true);
        y += 64;
        if (!level->isEndless()) {
            drawBigStars(w, cx, y + 44, level->stars());
            y += 110;
            const ScoreState& s = level->score;
            float shown = clamp01((float)(t - 1.2) / 1.0f);          // score counts up after the stars
            int scoreShown = (int)(level->finalScore() * shown);
            List<std::string> rows = {
                "Level " + level->def.id + "  " + level->def.title,
                "Steps " + std::to_string(s.steps) + "  versus optimal " + std::to_string(s.optimal),
                "Alarm " + std::to_string(s.alarm) + " / " + std::to_string(s.capacity) + "    Penalties " +
                    std::to_string(s.penalties) + (s.penaltyPoints ? " (-" + std::to_string(s.penaltyPoints) + " pts)" : ""),
                std::string(s.hintUsed ? "Hint used (max 2 stars)   " : "") + (s.undos ? "Undos " + std::to_string(s.undos) : ""),
                "Score " + std::to_string(scoreShown)};
            drawPanel(w, sf::FloatRect(cx - 330, y - 12, 660, rows.size() * 28.f + 18), sf::Color(30, 33, 48, 230), Theme::PanelEdge());
            for (size_t i = 0; i < rows.size(); ++i) {
                bool last = i + 1 == rows.size();
                drawText(w, last ? f.bold : f.regular, rows[i], cx, y, last ? 20 : 18, last ? Theme::Gold() : Theme::Text(), true);
                y += 28;
            }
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
