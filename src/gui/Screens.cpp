// Menu, campaign map + briefing, result, leaderboard and settings screens.
#include "../core/Algo.h"
#include "../core/Box.h"
#include <cmath>
#include "../game/LevelTypes.h"
#include "App.h"
#include "Dungeon.h"
#include "TitleLogo.h"
#include "LogoArt.h"
#include "Scenes.h"
#include "Characters.h"
#include "MapTiles.h"
#include "UiKit.h"
#include "Theme.h"
#include "Cartoon.h"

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

void drawStarRow(sf::RenderTarget& t, float x, float y, int n, float size) {
    for (int i = 0; i < 3; ++i) {
        sf::Vector2f c(x + size + i * size * 2.3f, y + size);
        drawStar(t, c, size + 2.5f, Theme::Ink());
        drawStar(t, c, size, i < n ? Theme::Gold() : sf::Color(104, 84, 78));
    }
}

// ============================================================================
class MenuScreen : public Screen {
public:
    const char* pageName() const override { return "Menu"; }
private:
    List<Button> buttons;
    double t = 0;
    LogoArt logo_;             // the logo artwork (robber, arched VAULT / HEIST, vault door)

public:
    explicit MenuScreen(App& a) : Screen(a) {}
    void layout() {
        buttons = {Button{{}, "Campaign", "campaign"}, Button{{}, "Endless", "endless"}};
        if (app.save.hasEndless) buttons.push_back(Button{{}, "Continue Endless", "resume"});
        buttons.push_back(Button{{}, "Sandbox", "sandbox"});
        buttons.push_back(Button{{}, "Leaderboard", "leaderboard"});
        buttons.push_back(Button{{}, "Settings", "settings"});
        buttons.push_back(Button{{}, "Quit", "quit"});
        float cx = app.size().x / 2.f, y = 394;     // 24 px gap under the sign, then 22 px of board above the first button
        for (auto& b : buttons) { b.rect = sf::FloatRect(cx - 150, y, 300, 44); y += 54; }
    }
    // the big round Play button (starts the campaign) stands beside the menu board, above a gem on an altar
    sf::Vector2f playCentre() const { return sf::Vector2f(app.size().x / 2.f + 410.f, 440.f); }   // top of the circle lines up with the top of the menu board
    // the gem on its altar opens the gem shop; the hit box stays clear of the PLAY button above it
    sf::FloatRect gemRect() const { return sf::FloatRect(app.size().x / 2.f + 410.f - 90.f, 538.f, 180.f, 166.f); }
    bool overGem() const { return gemRect().contains(app.mouse); }
    bool overPlay() const {
        sf::Vector2f c = playCentre(), d(app.mouse.x - c.x, app.mouse.y - c.y);
        return d.x * d.x + d.y * d.y <= 50.f * 50.f;
    }
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) { app.quit(); return; }
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::F3) { app.switchTo(app.makeReport()); return; }   // report view
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::F10) { app.switchTo(app.makePatrolPreview()); return; }   // draft patrollers
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::F11) { app.switchTo(app.makeLogoPreview()); return; }   // draft logo preview
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::F9) { app.switchTo(app.makeTypography()); return; }   // temporary typography preview
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        layout();
        if (overPlay()) { app.enter(app.makeMap()); return; }
        if (overGem()) { app.switchTo(app.makeShop()); return; }
        for (auto& b : buttons) {
            if (!b.contains(app.mouse)) continue;
            const LevelDef* en = app.levels.endless();
            if (b.id == "campaign") app.enter(app.makeMap());
            else if (b.id == "endless" && en) { app.save.hasEndless = false; app.enter(app.makeLevel(en->id)); }
            else if (b.id == "resume" && en) app.enter(app.makeLevel(en->id, true));
            else if (b.id == "sandbox") app.enter(app.makeSandbox());
            else if (b.id == "leaderboard") app.switchTo(app.makeLeaderboard());
            else if (b.id == "settings") app.switchTo(app.makeSettings());
            else if (b.id == "quit") app.quit();
            return;
        }
    }
    void update(double dt) override { t += dt; }
    bool allowsCheatTyping() const override { return true; }
    float backdropDim() const override { return 0.62f; }   // dimmer dungeon so the title and menu stand out
    void draw(sf::RenderWindow& w) override {
        layout();
        float cx = app.size().x / 2.f;
        // the logo artwork fills the space above the menu board
        logo_.draw(w, app.fonts, sf::Vector2f(cx, 196.f), 0.45f, t);   // ends ~30 px above the menu board
        {   // star count: a small plaque in the top-left corner
            const sf::Font& bf = app.fonts.ui();
            std::string stars = "Stars: " + std::to_string(app.save.totalStars()) + " / " + std::to_string(3 * app.levels.campaign().size());
            float tw = textWidth(bf, stars, 17), gw = 34.f + tw;
            sf::FloatRect chip(18.f, 14.f, gw + 24.f, 34.f);
            drawRoundRect(w, chip, 12.f, sf::Color(28, 14, 14, 225), Theme::Ink(), 3.f);
            drawStar(w, sf::Vector2f(chip.left + 24.f, chip.top + 17.f), 13.f, Theme::Ink());
            drawStar(w, sf::Vector2f(chip.left + 24.f, chip.top + 17.f), 10.f, Theme::Gold());
            drawInkText(w, bf, stars, chip.left + 44.f, chip.top + 17.f - 17 * 0.66f, 17, Theme::Gold(), 2.f);
        }
        // the robber sneaks back and forth beside the menu
        float sx = (float)std::sin(t * 0.45);
        float rx = cx - 300.f + sx * 70.f;
        Cartoon::robber(w, sf::Vector2f(rx, 560.f), 1.9f, t, std::fabs(std::cos(t * 0.45)) > 0.15, std::cos(t * 0.45) > 0 ? 1 : -1, app.save.outfit());
        // board behind the buttons so they stand out against the skyline (same width rhythm as the sign above)
        if (!buttons.empty()) {
            float top = buttons[0].rect.top - 22.f, bottom = buttons.back().rect.top + buttons.back().rect.height + 22.f;
            drawPanel(w, sf::FloatRect(cx - 175.f, top, 350.f, bottom - top), Theme::Panel(), Theme::Ink());
        }
        for (auto& b : buttons) b.draw(w, app.fonts, app.mouse);
        Ui::gemAltar(w, sf::Vector2f(cx + 410.f, 692.f), 1.15f, t);   // the label under it ends where the menu board ends
        {   // shop label under the altar (glows when hovered) and the current gem balance
            bool hot = overGem();
            if (hot) drawGlow(w, gemRect(), 14.f, Theme::Gold(), 0.6f + 0.2f * (float)std::sin(t * 6.0));
            drawInkText(w, app.fonts.ui(), "GEM SHOP", cx + 410.f, 706.f, 18, hot ? Theme::Gold() : Theme::Text(), 3.f, true);
            drawInkText(w, app.fonts.regular, std::to_string(app.save.gems()) + " gems  |  " + std::to_string(app.save.starsAvailable()) + " stars",
                        cx + 410.f, 728.f, 13, sf::Color(255, 190, 210), 2.f, true);
        }
        Ui::roundButton(w, app.fonts, playCentre(), 50.f, UiIcon::Play, "PLAY", overPlay(), t);
    }
};

// ============================================================================
class MapScreen : public Screen {
public:
    const char* pageName() const override { return "Map"; }
private:
    struct Card { sf::FloatRect r; const LevelDef* d; bool open; };
    List<Card> cards;
    const LevelDef* briefing = nullptr;
    Box<Level> preview;
    Button start{{}, "Start heist", "start"}, cancel{{}, "Back", "back"}, back{{}, "Main menu", "menu"};
    Button ending{{}, "Watch ending", "ending"};
    sf::FloatRect starsBadge;
    List<float> hov;           // per-card hover amount 0..1 (eased in update) for the lift / glow animation
    float cardH = 104.f;       // card height; grows with the window so the five rows fill the page
    LevelTiles tiles_;         // cached vivid scenes of the levels (greyscale when locked)

    // Wraps `s` into at most two lines that fit `width` (cuts the second line with "..." if needed).
    static List<std::string> twoLines(const sf::Font& f, const std::string& s, unsigned size, float width) {
        List<std::string> lines = wrapText(f, s, size, width);
        if (lines.size() <= 2) return lines;
        std::string last = lines[1] + " " + lines[2];
        while (!last.empty() && textWidth(f, last + "...", size) > width) {
            last.pop_back();
            while (!last.empty() && (((unsigned char)last.back()) & 0xC0) == 0x80) last.pop_back();   // never cut a UTF-8 character
        }
        List<std::string> out;
        out.push_back(lines[0]);
        out.push_back(last + "...");
        return out;
    }

public:
    explicit MapScreen(App& a) : Screen(a) {}
    bool allowsCheatTyping() const override { return true; }
    bool showBank() const override { return false; }    // the level cards cover the skyline
    float backdropDim() const override { return 0.58f; }   // darken the scenery so the card text stays readable
    void update(double dt) override {
        layout();
        if (hov.size() != cards.size()) hov.assign(cards.size(), 0.f);
        float k = minOf(1.f, (float)dt * 14.f);
        for (size_t i = 0; i < cards.size(); ++i) {
            float target = (!briefing && cards[i].open && cards[i].r.contains(app.mouse)) ? 1.f : 0.f;
            hov[i] += (target - hov[i]) * k;
        }
    }
    void layout() {
        cards.clear();
        auto acts = app.levels.acts();
        float colW = (app.size().x - 60) / maxOf<size_t>(1, acts.size());
        // vertical budget: title 8..54, act banners 62..102, five card rows from 116, button row at the bottom
        const float gap = 10.f;
        cardH = minOf(128.f, maxOf(104.f, (app.size().y - 116.f - 68.f - 4.f * gap) / 5.f));
        for (size_t c = 0; c < acts.size(); ++c) {
            float x = 30 + c * colW, y = 116;
            for (auto* d : app.levels.levelsOfAct(acts[c])) {
                cards.push_back({sf::FloatRect(x + 8, y, colW - 16, cardH), d, app.unlocked(d->id)});
                y += cardH + gap;
            }
        }
        // Main menu | stars badge | Watch ending, centred as one row at the bottom of the page
        std::string st = std::to_string(app.save.totalStars()) + " / " + std::to_string(3 * app.levels.campaign().size());
        const float bh = 38.f, bgap = 16.f, mw = 150.f, ew = 170.f;
        float sw = textWidth(app.fonts.ui(), st, 16) + 50.f;
        bool showEnd = app.campaignComplete();
        float total = mw + bgap + sw + (showEnd ? bgap + ew : 0.f);
        float bx = (app.size().x - total) / 2.f, by = app.size().y - 18.f - bh;
        back.rect = sf::FloatRect(bx, by, mw, bh);
        starsBadge = sf::FloatRect(bx + mw + bgap, by, sw, bh);
        ending.rect = sf::FloatRect(starsBadge.left + sw + bgap, by, ew, bh);
        ending.highlight = true;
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
        if (app.campaignComplete() && ending.contains(app.mouse)) { app.switchTo(app.makeFinale()); return; }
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
        {   // dark plaque behind the title so it never blends into the scenery
            float tw = roleWidth(f, TypeRole::Heading, "CAMPAIGN MAP", 34) + 70.f;
            sf::FloatRect tp(app.size().x / 2 - tw / 2, 8.f, tw, 46.f);
            drawRoundRect(w, sf::FloatRect(tp.left + 3.f, tp.top + 4.f, tp.width, tp.height), 14.f, sf::Color(0, 0, 0, 120), sf::Color::Transparent);
            drawRoundRect(w, tp, 14.f, sf::Color(28, 14, 14, 225), Theme::Ink(), 3.f);
        }
        drawRole(w, f, TypeRole::Heading, "CAMPAIGN MAP", app.size().x / 2, 9, 34, true);
        back.draw(w, f, app.mouse);
        // stars badge next to the menu button (kept away from the moon in the top-right corner)
        {
            std::string st = std::to_string(app.save.totalStars()) + " / " + std::to_string(3 * app.levels.campaign().size());
            sf::FloatRect b = starsBadge;
            drawPanel(w, b, Theme::Panel(), Theme::Ink());
            drawStar(w, sf::Vector2f(b.left + 19.f, b.top + b.height / 2.f), 11.5f, Theme::Ink());
            drawStar(w, sf::Vector2f(b.left + 19.f, b.top + b.height / 2.f), 9.f, Theme::Gold());
            drawText(w, f.ui(), st, b.left + 36.f, b.top + b.height / 2.f - 16 * 0.65f, 16, Theme::Gold());
        }
        if (app.campaignComplete()) ending.draw(w, f, app.mouse);
        auto acts = app.levels.acts();
        float colW = (app.size().x - 60) / maxOf<size_t>(1, acts.size());
        // act banners: medallion with an icon + the act title (one font size for all four so they look consistent)
        unsigned bannerSize = 16;
        for (size_t c = 0; c < acts.size(); ++c) {
            std::string t = "ACT " + std::to_string(acts[c]) + ": " + app.levels.actTitle(acts[c]);
            while (bannerSize > 11 && textWidth(f.heading(), t, bannerSize) > colW - 16 - 60) --bannerSize;
        }
        for (size_t c = 0; c < acts.size(); ++c) {
            sf::FloatRect b(30 + c * colW + 8, 62, colW - 16, 40);
            // signboard on two posts
            sf::RectangleShape post(sf::Vector2f(6.f, 12.f));
            post.setFillColor(sf::Color(120, 80, 40));
            post.setOutlineThickness(2.f);
            post.setOutlineColor(Theme::Ink());
            post.setPosition(b.left + 20, b.top + b.height);
            w.draw(post);
            post.setPosition(b.left + b.width - 26, b.top + b.height);
            w.draw(post);
            drawRoundRect(w, sf::FloatRect(b.left + 4, b.top + 5, b.width, b.height), 10.f, sf::Color(0, 0, 0, 130), sf::Color::Transparent);
            drawRoundRect(w, b, 10.f, Theme::Gold(), Theme::Ink(), 3.f);
            drawRoundRect(w, sf::FloatRect(b.left + 8, b.top + 4, b.width - 16, 6), 3.f, sf::Color(255, 255, 255, 70), sf::Color::Transparent);
            sf::CircleShape med(17.f, 32);
            med.setOrigin(17.f, 17.f);
            med.setPosition(b.left + 24, b.top + b.height / 2);
            med.setFillColor(Theme::Ink());
            med.setOutlineThickness(2.f);
            med.setOutlineColor(Theme::Ink());
            w.draw(med);
            drawText(w, f.symbols, actIcon(acts[c]), b.left + 24, b.top + b.height / 2 - 12, 18, Theme::Gold(), true);
            std::string title = "ACT " + std::to_string(acts[c]) + ": " + app.levels.actTitle(acts[c]);
            unsigned ts = bannerSize;
            drawText(w, f.heading(), title, b.left + 46 + (b.width - 46) / 2, b.top + b.height / 2 - ts * 0.65f, ts, Theme::Ink(), true);   // dark Changa One on the gold plate
        }
        // path lines between consecutive cards of the same act (drawn under the cards)
        for (size_t i = 0; i + 1 < cards.size(); ++i) {
            if (cards[i].d->act != cards[i + 1].d->act) continue;
            const sf::FloatRect& a = cards[i].r;
            const sf::FloatRect& b = cards[i + 1].r;
            bool lit = cards[i + 1].open;
            float x = a.left + a.width / 2;
            sf::RectangleShape path(sf::Vector2f(6.f, b.top - (a.top + a.height) + 12.f));
            path.setPosition(x - 3.f, a.top + a.height - 6.f);
            path.setFillColor(lit ? Theme::Gold() : sf::Color(84, 86, 104));
            path.setOutlineThickness(2.f);
            path.setOutlineColor(Theme::Ink());
            w.draw(path);
            sf::CircleShape dot(6.f, 16);
            dot.setOrigin(6.f, 6.f);
            dot.setPosition(x, (a.top + a.height + b.top) / 2);
            dot.setFillColor(lit ? Theme::Gold() : sf::Color(84, 86, 104));
            dot.setOutlineThickness(2.f);
            dot.setOutlineColor(Theme::Ink());
            w.draw(dot);
            if (lit) {   // a small spark travels down every unlocked path
                float ph = (float)std::fmod(app.time() * 0.7 + 0.37 * (double)i, 1.0);
                float y0 = a.top + a.height - 6.f, y1 = b.top + 6.f;
                sf::CircleShape spark(3.5f, 12);
                spark.setOrigin(3.5f, 3.5f);
                spark.setPosition(x, y0 + (y1 - y0) * ph);
                spark.setFillColor(sf::Color(255, 250, 220, (sf::Uint8)(230.f * std::sin(ph * 3.14159265f))));
                w.draw(spark);
            }
        }
        // the first unlocked level that has no stars yet is "next up": it pulses so players know where to go
        int nextIdx = -1;
        for (size_t i = 0; i < cards.size(); ++i)
            if (cards[i].open && app.save.stars(cards[i].d->id) == 0) { nextIdx = (int)i; break; }
        const double tm = app.time();
        for (int pass = 0; pass < 2; ++pass)            // pass 0: resting cards, pass 1: the lifted (hovered) card on top
        for (size_t i = 0; i < cards.size(); ++i) {
            Card& c = cards[i];
            float hv = i < hov.size() ? hov[i] : 0.f;
            if ((hv > 0.02f) != (pass == 1)) continue;
            bool hot = c.open && c.r.contains(app.mouse) && !briefing;
            bool isNext = (int)i == nextIdx && !briefing;
            int st = app.save.stars(c.d->id);
            sf::FloatRect r = c.r;                               // hovered cards lift and grow a little
            r.top -= 4.f * hv; r.left -= 2.f * hv; r.width += 4.f * hv;
            // each card shows this level's own dungeon wall; locked cards go dull grey with a padlock
            sf::FloatRect in(r.left + 3.f, r.top + 3.f, r.width - 6.f, r.height - 6.f);
            if (isNext) drawGlow(w, r, 10.f, Theme::Gold(), 0.55f + 0.45f * (float)std::sin(tm * 3.0));
            drawRoundRect(w, sf::FloatRect(r.left + 4.f, r.top + 5.f, r.width, r.height), 10.f, sf::Color(0, 0, 0, 130), sf::Color::Transparent);
            // the level's own vivid scene (drained to greyscale while locked), then a title ribbon, the medal and the stars
            tiles_.draw(w, in, (int)(c.r.width - 6.f), (int)(c.r.height - 6.f), c.d->id, c.d->act, !c.open);
            {   // dark ribbon along the bottom edge so the title is readable on any scene
                sf::FloatRect rb(in.left, in.top + in.height - 34.f, in.width, 34.f);
                sf::Color top(14, 6, 6, 0), bot(14, 6, 6, 225);
                sf::Vertex v[6] = {sf::Vertex(sf::Vector2f(rb.left, rb.top), top), sf::Vertex(sf::Vector2f(rb.left + rb.width, rb.top), top),
                                   sf::Vertex(sf::Vector2f(rb.left, rb.top + rb.height), bot),
                                   sf::Vertex(sf::Vector2f(rb.left + rb.width, rb.top), top),
                                   sf::Vertex(sf::Vector2f(rb.left + rb.width, rb.top + rb.height), bot),
                                   sf::Vertex(sf::Vector2f(rb.left, rb.top + rb.height), bot)};
                w.draw(v, 6, sf::Triangles);
            }
            if (hv > 0.02f) drawGlow(w, r, 10.f, Theme::Gold(), hv * 0.9f);
            drawRoundRect(w, r, 10.f, sf::Color::Transparent, (hot || isNext) ? Theme::Gold() : sf::Color(104, 58, 44), 4.f);   // stone frame
            drawRoundRect(w, sf::FloatRect(r.left - 1.5f, r.top - 1.5f, r.width + 3.f, r.height + 3.f), 11.f, sf::Color::Transparent, Theme::Ink(), 2.f);
            {   // number medal (green when playable, grey when locked) with the three stars under it
                sf::Vector2f bc(r.left + 30.f, r.top + 28.f);
                float mr = 18.f + 1.5f * hv + (isNext ? 1.2f * (float)std::sin(tm * 3.0) : 0.f);
                sf::CircleShape medal(mr, 28);
                medal.setOrigin(mr, mr);
                medal.setPosition(bc);
                medal.setFillColor(c.open ? sf::Color(78, 168, 84) : sf::Color(104, 104, 112));
                medal.setOutlineThickness(3.5f);
                medal.setOutlineColor(c.open ? sf::Color(244, 250, 232) : sf::Color(190, 190, 198));
                w.draw(medal);
                drawText(w, f.ui(), c.d->id, bc.x, bc.y - 9.f, c.d->id.size() > 3 ? 11 : 13, Theme::Text(), true);
                drawStarRow(w, r.left + 12.f, r.top + 52.f, st, 8.5f);
            }
            if (isNext) {                                        // "NEXT" tag in the top-right corner
                sf::FloatRect tag(r.left + r.width - 14.f - 54.f, r.top + 28.f - 11.f, 54.f, 22.f);
                drawRoundRect(w, tag, 8.f, Theme::Gold(), Theme::Ink(), 2.f);
                drawText(w, f.ui(), "NEXT", tag.left + tag.width / 2, tag.top + 3.f, 13, Theme::Ink(), true);
            }
            {   // title on the ribbon (shrunk to fit), with the best score or a play hint at the right
                std::string right = c.open ? (hot ? "CLICK TO PLAY" : (app.save.best(c.d->id) > 0 ? "best " + std::to_string(app.save.best(c.d->id)) : "")) : "LOCKED";
                float rw = right.empty() ? 0.f : textWidth(f.ui(), right, 12) + 12.f;
                unsigned hs = 15;
                while (hs > 11 && textWidth(f.heading(), c.d->title, hs) > r.width - 28.f - rw) --hs;
                float ty = r.top + r.height - 24.f;
                drawInkText(w, f.heading(), c.d->title, r.left + 12.f, ty - hs * 0.15f, hs, c.open ? Theme::Text() : Theme::Dim(), 2.f);
                if (!right.empty())
                    drawInkText(w, f.ui(), right, r.left + r.width - 12.f - textWidth(f.ui(), right, 12), ty + 1.f, 12, hot ? Theme::Gold() : Theme::Dim(), 2.f);
            }
            if (!c.open) Ui::padlock(w, sf::Vector2f(r.left + r.width - 46.f, r.top + r.height * 0.42f), 1.0f, 0.f, true);
        }
        if (briefing) {
            sf::RectangleShape shade(app.size());
            shade.setFillColor(sf::Color(0, 0, 0, 170));
            w.draw(shade);
            sf::FloatRect r(app.size().x / 2 - 330, 150, 660, 430);
            drawPanel(w, r, Theme::Panel(), Theme::Gold());
            float x = r.left + 30, y = r.top + 24, wd = r.width - 60;
            drawText(w, f.ui(), "LEVEL BRIEFING", x, y, 14, Theme::Gold());
            y += 26;
            y = drawWrapped(w, f.heading(), briefing->id + "  " + briefing->title, x, y, 28, Theme::Gold(), wd) + 10;
            drawText(w, f.ui(), "MISSION", x, y, 13, Theme::Gold());
            y = drawWrapped(w, f.regular, briefing->mission, x, y + 18, 16, Theme::Text(), wd) + 10;
            drawText(w, f.ui(), "CONCEPT", x, y, 13, Theme::Gold());
            y = drawWrapped(w, f.regular, briefing->concept_, x, y + 18, 16, Theme::Text(), wd) + 10;
            if (preview) {
                drawText(w, f.ui(), "SECURITY", x, y, 13, Theme::Gold());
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
public:
    const char* pageName() const override { return "Result"; }
private:
    Box<Level> level;
    List<Button> buttons;
    TextBox name;
    bool recorded = false;
    int rank = 0;
    double t = 0;              // seconds on this screen (drives the star and score animations)
    bool finale = false;       // true when this result completed the campaign for the first time
    DungeonBackground chamber_;  // the result chamber (treasure chamber on a win, trap chamber when caught)

public:
    ResultScreen(App& a, Box<Level> l) : Screen(a), level(mv(l)) {
        app.sfx(level->status == LevelStatus::Won ? Sfx::Win : Sfx::Lose);
        name.text = "Thief";
        name.maxLen = 16;
        if (!level->isEndless()) {
            bool wasComplete = app.campaignComplete();
            // a level played with an in-level cheat keeps its (capped) stars but never sets a best score
            app.save.record(level->def.id, level->stars(), (level->status == LevelStatus::Won && !level->cheat.used) ? level->finalScore() : 0);
            app.persist();
            finale = !wasComplete && app.campaignComplete();     // this win finished the whole campaign
        } else {
            app.save.hasEndless = false;
            app.persist();
        }
    }
    void layout() {
        buttons.clear();
        if (level->isEndless()) {
            if (!recorded && !level->cheat.used) buttons.push_back(Button{{}, "Save score", "savescore"});
            buttons.push_back(Button{{}, "Play again", "retry"});
            buttons.push_back(Button{{}, "Leaderboard", "leaderboard"});
            buttons.push_back(Button{{}, "Main menu", "menu"});
        } else {
            if (finale) buttons.push_back(Button{{}, "Campaign complete!", "finale"});
            buttons.push_back(Button{{}, "Retry", "retry"});
            const LevelDef* nx = app.levels.next(level->def.id);
            if (level->status == LevelStatus::Won && nx) buttons.push_back(Button{{}, "Next level", "next"});
            buttons.push_back(Button{{}, "Campaign map", "map"});
        }
        if (level->isEndless()) {
            float total = 0;
            for (auto& b : buttons) total += maxOf(175.f, textWidth(app.fonts.ui(), b.label, 18) * 1.12f + 34.f) + 15.f;
            float x = app.size().x / 2 - total / 2;
            for (auto& b : buttons) {
                float bw = maxOf(175.f, textWidth(app.fonts.ui(), b.label, 18) * 1.12f + 34.f);
                b.rect = sf::FloatRect(x, app.size().y - 140, bw, 46);
                x += bw + 15.f;
            }
        } else {   // campaign: big round icon buttons (each also has a text label underneath)
            bool wonNow = level->status == LevelStatus::Won;
            float cx = app.size().x / 2.f, floorY = app.size().y - 58.f;
            for (auto& b : buttons) {
                float r = 34.f, x = cx, y = app.size().y - 84.f;
                if (wonNow) {                                   // map | next (big) | retry along the bottom, like the level-clear page
                    if (b.id == "map") x = cx - 175.f;
                    else if (b.id == "retry") x = cx + 175.f;
                    else r = 46.f;
                } else if (b.id == "map") {                     // caught: exit in the bottom-left corner
                    x = 72.f;
                } else {                                        // caught: retry sits on the cell door
                    r = 52.f;
                    y = floorY - 56.f;
                }
                b.rect = sf::FloatRect(x - r, y - r, 2 * r, 2 * r);
            }
        }
        buttons[0].highlight = true;
    }
    int coinsPlayed_ = 0;
    void update(double dt) override {
        t += dt;
        // one coin ping for every star as it pops in
        if (level->status == LevelStatus::Won && !level->isEndless()) {
            int stars = level->stars();
            if (coinsPlayed_ < stars && t > 0.9 + 0.45 * coinsPlayed_) { app.sfx(Sfx::Coin); ++coinsPlayed_; }
        }
    }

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
                drawStar(w, sf::Vector2f(c.x + 4, c.y + 6), size + 4.f, sf::Color(0, 0, 0, 120), rot);
                drawStar(w, c, size + 4.f, Theme::Ink(), rot);
                drawStar(w, c, size, Theme::Gold(), rot);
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
                drawStar(w, c, size + 4.f, Theme::Ink(), rot);
                drawStar(w, c, size, sf::Color(70, 72, 110), rot);
            }
        }
    }

    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::TextEntered && level->isEndless() && !recorded && !level->cheat.used) { name.typeChar(e.text.unicode); return; }
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        layout();
        for (auto& b : buttons) {
            if (!b.contains(app.mouse)) continue;
            if (b.id == "retry") app.switchTo(app.makeLevel(level->def.id));
            else if (b.id == "next") app.switchTo(app.makeLevel(app.levels.next(level->def.id)->id));
            else if (b.id == "map") app.switchTo(app.makeMap());
            else if (b.id == "finale") app.switchTo(app.makeFinale());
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
    float backdropDim() const override { return level->isEndless() ? 0.40f : 0.f; }

    // wooden sign with the level's numbers and the score on a coin plaque
    void drawInfoSign(sf::RenderWindow& w, sf::FloatRect r) {
        const Fonts& f = app.fonts;
        const ScoreState& s = level->score;
        drawPanel(w, r, sf::Color(94, 58, 40, 246), Theme::Ink());
        drawRoundRect(w, sf::FloatRect(r.left + 6.f, r.top + 6.f, r.width - 12.f, r.height - 12.f), 10.f, sf::Color::Transparent, withAlpha(Theme::Gold(), 0.5f), 2.f);
        float x = r.left + 20.f, y = r.top + 18.f, wd = r.width - 40.f;
        drawInkText(w, f.ui(), "LEVEL " + level->def.id, x, y, 15, Theme::Gold(), 2.f);
        y = drawWrapped(w, f.ui(), level->def.title, x, y + 22.f, 19, Theme::Text(), wd) + 8.f;
        List<std::string> rows = {
            "Steps " + std::to_string(s.steps) + "  /  optimal " + std::to_string(s.optimal),
            "Alarm " + std::to_string(s.alarm) + " / " + std::to_string(s.capacity),
            "Penalties " + std::to_string(s.penalties) + (s.penaltyPoints ? "  (-" + std::to_string(s.penaltyPoints) + " pts)" : "")};
        for (auto& row : rows) { drawText(w, f.regular, row, x, y, 16, Theme::Text()); y += 23.f; }
        std::string notes = std::string(level->cheat.used ? "Cheat used (max 1 star)  " : "") + std::string(s.hintUsed ? "Hint used (max 2 stars)  " : "") +
                            (s.undos ? "Undos " + std::to_string(s.undos) : "");
        if (!notes.empty()) y = drawWrapped(w, f.regular, notes, x, y, 14, Theme::Dim(), wd) + 2.f;
        float shown = clamp01((float)(t - 1.2) / 1.0f);                       // the score counts up after the stars
        Ui::plaque(w, f, sf::FloatRect(r.left + 18.f, r.top + r.height - 54.f, r.width - 36.f, 36.f),
                   "Score " + std::to_string((int)(level->finalScore() * shown)), UiIcon::Coin, t);
    }

    // a sign for the longer message of the level (what happened / the cut-scene line)
    void drawNote(sf::RenderWindow& w, sf::FloatRect r, const std::string& head, const std::string& txt, bool warn) {
        const Fonts& f = app.fonts;
        drawPanel(w, r, sf::Color(40, 24, 22, 232), Theme::Ink());
        drawInkText(w, f.ui(), head, r.left + 18.f, r.top + 12.f, 15, warn ? Theme::Error() : Theme::Gold(), 2.f);
        drawWrapped(w, f.regular, txt, r.left + 18.f, r.top + 40.f, 16, warn ? Theme::Error() : Theme::Text(), r.width - 36.f, 3.f);
    }

    void drawRoundButtons(sf::RenderWindow& w) {
        const Fonts& f = app.fonts;
        for (auto& b : buttons) {
            int icon = b.id == "retry" ? UiIcon::Retry : b.id == "next" ? UiIcon::Play : b.id == "finale" ? UiIcon::Star : UiIcon::Exit;
            std::string label = b.id == "retry" ? "Retry" : b.id == "next" ? "Next level" : b.id == "finale" ? "Finale" : "Map";
            sf::Vector2f c(b.rect.left + b.rect.width / 2.f, b.rect.top + b.rect.height / 2.f);
            Ui::roundButton(w, f, c, b.rect.width / 2.f, icon, label, b.contains(app.mouse), t);
        }
    }

    // LEVEL CLEARED: a lit stone doorway, the thief cheering in it, stars across his legs, torches and two signs
    void drawPass(sf::RenderWindow& w) {
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2.f, floorY = app.size().y - 58.f;
        bool finalVault = level->def.id == "4.5";
        chamber_.draw(w, sf::FloatRect(0.f, 0.f, app.size().x, app.size().y), finalVault ? DungeonStyle::Vault : DungeonStyle::Treasure,
                      Dungeon::seedFromId(level->def.id), t, app.save.torch());
        Scenes::doorway(w, cx, 150.f, floorY - 2.f, t);
        Dungeon::torch(w, sf::Vector2f(cx - 300.f, 360.f), 1.5f, t, 0.f);
        Dungeon::torch(w, sf::Vector2f(cx + 300.f, 360.f), 1.5f, t, 2.f);
        drawBigStars(w, cx, 330.f, level->stars());                       // the stars hang above his head (rays behind him)
        Characters::robber(w, sf::Vector2f(cx, floorY - 4.f), 3.9f, t, RobberPose::Cheer, 1, app.save.outfit());
        Ui::plaque(w, f, sf::FloatRect(cx - 95.f, 10.f, 190.f, 34.f), "Level " + level->def.id, UiIcon::Star, t);
        std::string title = finalVault ? "FINAL VAULT UNLOCKED" : "WELL DONE!";
        Ui::burstTitle(w, f, sf::Vector2f(cx, 108.f), title, finalVault ? 34 : 46, sf::Color(100, 224, 86), sf::Color(206, 92, 48), t, t);
        drawInfoSign(w, sf::FloatRect(cx + 262.f, 250.f, 360.f, 236.f));
        if (!level->winText.empty()) drawNote(w, sf::FloatRect(cx - 622.f, 250.f, 360.f, 132.f), "WELL PLAYED", level->winText, false);
        if (finalVault && level->heap()) {
            std::string arr;
            for (int v : level->heap()->data()) arr += std::to_string(v) + "  ";
            drawInkText(w, f.ui(), "Sorted treasure: " + arr, cx + 262.f, 506.f, 15, Theme::Balanced(), 2.f);
            drawStar(w, sf::Vector2f(cx + 262.f + 11.f, 545.f), 11.f, Theme::Ink());          // achievement: stars as shapes, lettering in Titan One
            drawStar(w, sf::Vector2f(cx + 262.f + 11.f, 545.f), 8.5f, Theme::Gold());
            drawRole(w, f, TypeRole::Victory, "ACHIEVEMENT: FINAL VAULT UNLOCKED", cx + 262.f + 30.f, 532.f, 17, false);
        }
        drawRoundButtons(w);
    }

    // CAUGHT: siren and spotlight, the thief behind bars with his hands up, an angry guard, retry on the cell door
    void drawBusted(sf::RenderWindow& w) {
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2.f, floorY = app.size().y - 58.f;
        chamber_.draw(w, sf::FloatRect(0.f, 0.f, app.size().x, app.size().y), DungeonStyle::Trap, Dungeon::seedFromId(level->def.id), t, app.save.torch());
        sf::RectangleShape dark(app.size());
        dark.setFillColor(sf::Color(10, 4, 8, 70));
        w.draw(dark);
        Scenes::spotlight(w, cx, floorY, t);
        Scenes::siren(w, sf::Vector2f(cx, 46.f), 1.25f, t);
        Scenes::cellBack(w, cx, 360.f, floorY - 2.f);
        Characters::guard(w, sf::Vector2f(cx - 410.f, floorY - 4.f), 4.2f, t, GuardPose::Angry, 1);
        Characters::robber(w, sf::Vector2f(cx, floorY - 8.f), 3.7f, t, RobberPose::Busted, 1, app.save.outfit());
        Scenes::cellBars(w, cx, 360.f, floorY - 2.f);
        Ui::burstTitle(w, f, sf::Vector2f(cx, 122.f), "BUSTED!", 52, sf::Color(255, 98, 82), sf::Color(176, 44, 36), t, t);
        Ui::plaque(w, f, sf::FloatRect(cx - 95.f, 196.f, 190.f, 34.f), "Level " + level->def.id, UiIcon::Cross, t);
        drawInfoSign(w, sf::FloatRect(cx + 262.f, 250.f, 360.f, 236.f));
        if (!level->message.empty()) drawNote(w, sf::FloatRect(cx - 622.f, 250.f, 360.f, 150.f), "WHAT HAPPENED", level->message, true);
        drawRoundButtons(w);
    }

    void drawEndless(sf::RenderWindow& w) {
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2, y = 70;
        drawRole(w, f, TypeRole::Heading, "THE VAULT COLLAPSED", cx, y - 4.f, 46, true);
        y += 64;
        drawText(w, f.regular, "Survived " + std::to_string((int)level->elapsed) + " s", cx, y, 22, Theme::Text(), true);
        y += 34;
        drawText(w, f.ui(), "Score " + std::to_string(level->finalScore()), cx, y, 26, Theme::Gold(), true);
        y += 50;
        if (level->cheat.used) {                // cheated runs cannot enter the leaderboard
            drawText(w, f.ui(), "Cheat used: this run is not eligible for the leaderboard", cx, y, 18, Theme::Error(), true);
            y += 40;
        } else if (!recorded) {
            drawText(w, f.regular, "Your name:", cx - 160, y + 8, 16, Theme::Text());
            name.rect = sf::FloatRect(cx - 60, y, 220, 36);
            name.focused = true;
            name.draw(w, f);
            y += 50;
        } else {
            drawText(w, f.regular, rank ? "Leaderboard rank #" + std::to_string(rank) : "Not in the top 10 this time", cx, y, 18, Theme::Ok(), true);
            y += 40;
        }
        y += 10;
        if (!level->message.empty()) {
            drawPanel(w, sf::FloatRect(cx - 390.f, y - 8.f, 780.f, 58.f), sf::Color(40, 22, 22, 228), Theme::Ink());
            drawWrapped(w, f.regular, level->message, cx - 372, y + 2.f, 17, Theme::Error(), 744);
        }
        for (auto& b : buttons) b.draw(w, f, app.mouse);
    }

    void draw(sf::RenderWindow& w) override {
        layout();
        if (level->isEndless()) drawEndless(w);
        else if (level->status == LevelStatus::Won) drawPass(w);
        else drawBusted(w);
    }
};

// ============================================================================
class LeaderboardScreen : public Screen {
public:
    const char* pageName() const override { return "Leaderboard"; }
private:
    Button back{{}, "Back", "back"};

public:
    explicit LeaderboardScreen(App& a) : Screen(a) {}
    void handle(const sf::Event& e) override {
        if ((e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) ||
            (e.type == sf::Event::MouseButtonPressed && back.contains(app.mouse)))
            app.switchTo(app.makeMenu());
    }
    float backdropDim() const override { return 0.55f; }
    void draw(sf::RenderWindow& w) override {
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2, y = 60;
        drawRole(w, f, TypeRole::Heading, "ENDLESS LEADERBOARD", cx, y - 2.f, 40, true);
        y += 70;
        auto& e = app.leaderboard.entries();
        drawPanel(w, sf::FloatRect(cx - 300, y - 20, 600, maxOf<size_t>(1, e.size()) * 36.f + 34), Theme::Panel(), Theme::Ink());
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
public:
    const char* pageName() const override { return "Settings"; }
private:
    Slider speed;
    Button debug{{}, "", "debug"}, sound{{}, "", "sound"}, report{{}, "Benchmark report (charts)", "report"}, reset{{}, "Reset campaign progress", "reset"}, back{{}, "Back", "back"};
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
        sound.label = std::string("Music and sound effects: ") + (app.sound.muted() ? "OFF" : "ON") + "   (F2)";
        sound.rect = sf::FloatRect(cx - 220, 330, 440, 44);
        report.rect = sf::FloatRect(cx - 220, 390, 440, 44);
        reset.rect = sf::FloatRect(cx - 220, 450, 440, 44);
        back.rect = sf::FloatRect(cx - 80, app.size().y - 100, 160, 44);
    }
    void handle(const sf::Event& e) override {
        layout();
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) { app.persist(); app.switchTo(app.makeMenu()); }
        if (e.type == sf::Event::MouseButtonPressed) {
            if (speed.press(app.mouse)) app.save.speed = 0.25 + 2.75 * speed.value;
            else if (debug.contains(app.mouse)) app.debugValidate = !app.debugValidate;
            else if (sound.contains(app.mouse)) app.sound.toggleMute();
            else if (report.contains(app.mouse)) { app.persist(); app.switchTo(app.makeReport()); }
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
    float backdropDim() const override { return 0.55f; }
    void draw(sf::RenderWindow& w) override {
        layout();
        const Fonts& f = app.fonts;
        drawRole(w, f, TypeRole::Heading, "SETTINGS", app.size().x / 2, 62, 42, true);
        drawPanel(w, sf::FloatRect(app.size().x / 2 - 350, 130, 700, 500), Theme::Panel(), Theme::Ink());
        speed.draw(w, f, speedLabel(app.save.speed));
        debug.draw(w, f, app.mouse);
        sound.draw(w, f, app.mouse);
        report.draw(w, f, app.mouse);
        reset.draw(w, f, app.mouse);
        drawWrapped(w, f.regular,
                    "Controls: click rooms to select or answer, drag a room onto its parent to rotate it, drag tokens "
                    "onto rooms, mouse wheel to zoom, right-drag or drag the background to pan. Keys: Space play/pause, "
                    "Left/Right step through events, Z undo, H hint, F fit, Esc menu.",
                    app.size().x / 2 - 320, 516, 15, Theme::Dim(), 640);
        back.draw(w, f, app.mouse);
    }
};

// ============================================================================
// Finale: shown once when the last campaign level is won (and replayable from
// the map). The robber escapes along the street with his loot bag while police
// lights flash behind him and coins rain down.
// ============================================================================
// Gem shop: three items (Master Key, thief outfits, torch colours). The prices and every rule live in
// SaveManager (game layer, unit-tested); this screen only draws the cards and forwards clicks.
class ShopScreen : public Screen {
public:
    const char* pageName() const override { return "Shop"; }
private:
    double t = 0;
    float hov_[ShopItem::Count] = {0.f, 0.f, 0.f};     // smoothed 0..1 hover amount of each card (drives the animations)
    double toastT = 0, coinT = 0;
    std::string toast;
    bool toastOk = true;
    int coinCard = 0;
    Button back{{}, "Main menu", "menu"};

    // names and colours of the styles (chosen by switch: no static tables)
    static std::string outfitName(int s) {
        switch (s) { case 1: return "Crimson"; case 2: return "Royal"; case 3: return "Golden"; default: return "Classic"; }
    }
    static std::string torchName(int s) {
        switch (s) { case 1: return "Blue"; case 2: return "Emerald"; case 3: return "Violet"; case 4: return "Rose"; default: return "Classic orange"; }
    }
    static sf::Color outfitColor(int s) {
        switch (s) { case 1: return sf::Color(214, 58, 58); case 2: return sf::Color(126, 78, 200); case 3: return sf::Color(255, 208, 90); default: return sf::Color(245, 245, 245); }
    }
    static sf::Color torchColor(int s) {
        switch (s) { case 1: return sf::Color(40, 140, 255); case 2: return sf::Color(36, 200, 98); case 3: return sf::Color(168, 78, 255); case 4: return sf::Color(255, 60, 140); default: return sf::Color(255, 112, 28); }
    }
    static std::string itemTitle(int item) {
        switch (item) { case ShopItem::MasterKey: return "MASTER KEY"; case ShopItem::Outfit: return "THIEF OUTFITS"; default: return "TORCH COLOURS"; }
    }
    static std::string itemDescription(int item) {
        switch (item) {
            case ShopItem::MasterKey: return "Opens every campaign level for good, so you can jump straight to any act. Stars and scores still have to be earned by playing.";
            case ShopItem::Outfit: return "Dress the thief in a crimson, royal or golden outfit. Only the colours change, never the game.";
            default: return "Light every torch in the vault in blue, emerald, violet or rose. Looks only: no effect on play.";
        }
    }
    // small pink gem (the shop currency)
    static void gemIcon(sf::RenderTarget& w, sf::Vector2f c, float s) {
        sf::ConvexShape g(6);
        const sf::Vector2f p[6] = {sf::Vector2f(0.f, -1.f), sf::Vector2f(0.85f, -0.38f), sf::Vector2f(0.85f, 0.38f),
                                   sf::Vector2f(0.f, 1.f), sf::Vector2f(-0.85f, 0.38f), sf::Vector2f(-0.85f, -0.38f)};
        for (int k = 0; k < 6; ++k) g.setPoint(k, sf::Vector2f(c.x + p[k].x * s, c.y + p[k].y * s));
        g.setFillColor(sf::Color(238, 78, 124));
        g.setOutlineThickness(2.f);
        g.setOutlineColor(Theme::Ink());
        w.draw(g);
        sf::ConvexShape top(3);
        top.setPoint(0, sf::Vector2f(c.x, c.y - s));
        top.setPoint(1, sf::Vector2f(c.x + 0.85f * s, c.y - 0.38f * s));
        top.setPoint(2, sf::Vector2f(c.x - 0.85f * s, c.y - 0.38f * s));
        top.setFillColor(sf::Color(255, 160, 192));
        w.draw(top);
    }
    // icon + text as one group centred on cx
    void currencyLabel(sf::RenderTarget& w, float cx, float cy, bool stars, const std::string& text, unsigned size, sf::Color col) {
        const Fonts& f = app.fonts;
        float tw = textWidth(f.ui(), text, size), gw = 28.f + tw, gx = cx - gw / 2.f;
        if (stars) {
            drawStar(w, sf::Vector2f(gx + 11.f, cy), 14.f, Theme::Ink());
            drawStar(w, sf::Vector2f(gx + 11.f, cy), 11.f, Theme::Gold());
        } else {
            gemIcon(w, sf::Vector2f(gx + 11.f, cy), 12.f);
        }
        drawInkText(w, f.ui(), text, gx + 28.f, cy - size * 0.66f, size, col, 2.f);
    }

    sf::FloatRect cardRect(int i) const {
        float cw = 400.f, gap = 30.f, total = 3.f * cw + 2.f * gap;
        return sf::FloatRect((app.size().x - total) / 2.f + i * (cw + gap), 132.f, cw, 556.f);
    }
    sf::FloatRect previewRect(int i) const { sf::FloatRect r = cardRect(i); return sf::FloatRect(r.left + 20.f, r.top + 78.f, r.width - 40.f, 176.f); }
    sf::FloatRect buttonRect(int i) const { sf::FloatRect r = cardRect(i); return sf::FloatRect(r.left + 30.f, r.top + r.height - 76.f, r.width - 60.f, 50.f); }
    int styleCount(int item) const { return item == ShopItem::Outfit ? ShopItem::OutfitStyles : ShopItem::TorchStyles; }
    sf::Vector2f swatchCentre(int item, int k) const {
        sf::FloatRect r = cardRect(item);
        float gap = 50.f, x0 = r.left + r.width / 2.f - gap * (float)(styleCount(item) - 1) / 2.f;
        return sf::Vector2f(x0 + gap * (float)k, r.top + 372.f);
    }
    int swatchAt(int item, sf::Vector2f p) const {
        if (item == ShopItem::MasterKey) return -1;
        for (int k = 0; k < styleCount(item); ++k) {
            sf::Vector2f c = swatchCentre(item, k), d(p.x - c.x, p.y - c.y);
            if (d.x * d.x + d.y * d.y <= 22.f * 22.f) return k;
        }
        return -1;
    }
    Button buyButton(int item) const {
        Button b{{}, "", "buy"};
        b.rect = buttonRect(item);
        bool stars = SaveManager::paysInStars(item);
        int cost = SaveManager::price(item), have = stars ? app.save.starsAvailable() : app.save.gems();
        std::string unit = stars ? "stars" : "gems";
        if (app.save.canBuy(item)) {
            b.label = "Buy for " + std::to_string(cost) + " " + unit;
            b.highlight = true;
        } else {
            b.enabled = false;
            b.label = "Need " + std::to_string(cost - have) + " more " + unit;
        }
        return b;
    }
    void layout() { back.rect = sf::FloatRect(app.size().x / 2.f - 75.f, app.size().y - 56.f, 150.f, 38.f); }
    void say(const std::string& s, bool ok) { toast = s; toastOk = ok; toastT = 3.0; }

public:
    explicit ShopScreen(App& a) : Screen(a) {}
    float backdropDim() const override { return 0.62f; }
    void update(double dt) override {
        t += dt;
        for (int i = 0; i < ShopItem::Count; ++i) {
            float target = cardRect(i).contains(app.mouse) ? 1.f : 0.f;
            hov_[i] += (target - hov_[i]) * (float)minOf(1.0, dt * 10.0);
        }
        if (toastT > 0.0) toastT -= dt;
        if (coinT > 0.0) coinT -= dt;
    }
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) { app.switchTo(app.makeMenu()); return; }
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        layout();
        if (back.contains(app.mouse)) { app.switchTo(app.makeMenu()); return; }
        for (int item = 0; item < ShopItem::Count; ++item) {
            if (!app.save.owns(item)) {
                Button b = buyButton(item);
                if (b.contains(app.mouse)) {
                    if (b.enabled && app.save.buy(item)) {
                        app.persist();
                        app.sfx(Sfx::Buy);
                        coinT = 1.4;
                        coinCard = item;
                        say(item == ShopItem::MasterKey ? "Master Key bought - every level is open!"
                            : item == ShopItem::Outfit ? "New outfits unlocked - pick one below!" : "Torch colours unlocked - pick one below!", true);
                    } else {
                        app.sfx(Sfx::Locked);
                        say("Not enough " + std::string(SaveManager::paysInStars(item) ? "stars" : "gems") + " yet - earn more stars in the campaign.", false);
                    }
                    return;
                }
            }
            int k = swatchAt(item, app.mouse);
            if (k >= 0) {
                if (!app.save.owns(item)) { app.sfx(Sfx::Locked); say(std::string("Buy the ") + (item == ShopItem::Outfit ? "outfits" : "torch colours") + " first.", false); return; }
                if (item == ShopItem::Outfit) app.save.equipOutfit(k);
                else app.save.equipTorch(k);
                app.persist();
                return;
            }
        }
    }

    void drawPreview(sf::RenderWindow& w, int item, sf::FloatRect pv) {
        drawRoundRect(w, pv, 12.f, sf::Color(26, 15, 17, 245), Theme::Ink(), 3.f);
        sf::Vector2f c(pv.left + pv.width / 2.f, pv.top + pv.height / 2.f);
        bool owned = app.save.owns(item);
        if (item == ShopItem::MasterKey) {
            float open = owned ? 1.f : 0.5f + 0.5f * (float)std::sin(t * 2.0);
            open = open + (1.f - open) * hov_[item];                                   // the shackle springs open under the mouse
            c.y -= 6.f * hov_[item] * (float)std::sin(t * 9.0);                      // and the lock wiggles
            drawGlow(w, sf::FloatRect(c.x - 50.f, c.y - 50.f, 100.f, 100.f), 50.f, Theme::Gold(), 0.35f);
            Ui::padlock(w, sf::Vector2f(c.x, c.y + 8.f), 2.0f, open, false);
        } else if (item == ShopItem::Outfit) {
            int shown = owned ? app.save.outfit() : 1 + ((int)(t / 1.4)) % 3;      // unowned: cycle through the new outfits
            sf::RectangleShape floor(sf::Vector2f(pv.width - 28.f, 4.f));
            floor.setPosition(pv.left + 14.f, pv.top + pv.height - 26.f);
            floor.setFillColor(sf::Color(96, 66, 52));
            w.draw(floor);
            Characters::robber(w, sf::Vector2f(c.x, pv.top + pv.height - 22.f - 10.f * hov_[item] * std::fabs((float)std::sin(t * 7.0))), 1.9f + 0.15f * hov_[item], t,
                               hov_[item] > 0.5f ? RobberPose::Cheer : RobberPose::Walk, 1, shown);          // cheers and hops when hovered
        } else {
            int shown = owned ? app.save.torch() : 1 + ((int)(t / 1.4)) % 4;
            float ts = 1.4f + 0.25f * hov_[item];                                        // flames flare up under the mouse
            Dungeon::torch(w, sf::Vector2f(c.x - 62.f, c.y + 24.f), ts, t, 0.f, shown);
            Dungeon::torch(w, sf::Vector2f(c.x + 62.f, c.y + 24.f), ts, t, 2.f, shown);
        }
    }

    void draw(sf::RenderWindow& w) override {
        layout();
        const Fonts& f = app.fonts;
        float cx = app.size().x / 2.f;
        {   // title plaque, same style as the campaign map
            float tw = textWidth(f.ui(), "GEM SHOP", 32) + 120.f;
            sf::FloatRect tp(cx - tw / 2.f, 8.f, tw, 46.f);
            drawRoundRect(w, sf::FloatRect(tp.left + 3.f, tp.top + 4.f, tp.width, tp.height), 14.f, sf::Color(0, 0, 0, 120), sf::Color::Transparent);
            drawRoundRect(w, tp, 14.f, sf::Color(28, 14, 14, 225), Theme::Ink(), 3.f);
            drawRole(w, f, TypeRole::Heading, "GEM SHOP", cx, 8, 36, true);
            gemIcon(w, sf::Vector2f(tp.left + 36.f, tp.top + 23.f), 15.f);
            gemIcon(w, sf::Vector2f(tp.left + tp.width - 36.f, tp.top + 23.f), 15.f);
        }
        {   // balances: two chips side by side, with a one-line explanation of how gems are earned
            float cy = 82.f;
            sf::FloatRect a(cx - 270.f, cy - 18.f, 250.f, 36.f), b(cx + 20.f, cy - 18.f, 250.f, 36.f);
            drawRoundRect(w, a, 14.f, sf::Color(28, 14, 14, 225), Theme::Ink(), 3.f);
            drawRoundRect(w, b, 14.f, sf::Color(28, 14, 14, 225), Theme::Ink(), 3.f);
            currencyLabel(w, a.left + a.width / 2.f, cy, true, "Stars: " + std::to_string(app.save.starsAvailable()), 18, Theme::Gold());
            currencyLabel(w, b.left + b.width / 2.f, cy, false, "Gems: " + std::to_string(app.save.gems()), 18, sf::Color(255, 150, 190));
            drawText(w, f.regular, "You earn 1 gem for every star you win in a level. Spending never lowers your campaign stars.", cx, 108.f, 13, Theme::Dim(), true);
        }
        sf::View base = w.getView();
        // floating gems drift down the whole page
        for (int k = 0; k < 10; ++k) {
            float ph = (float)std::fmod(t * (0.05 + 0.03 * hash01(k)) + hash01(k + 5), 1.0);
            gemIcon(w, sf::Vector2f(30.f + hash01(k + 17) * (app.size().x - 60.f) + 14.f * (float)std::sin(t + k), -20.f + ph * (app.size().y + 40.f)), 6.f + 4.f * hash01(k + 3));
        }
        for (int item = 0; item < ShopItem::Count; ++item) {
            sf::FloatRect r = cardRect(item);
            bool owned = app.save.owns(item);
            {   // cards slide up one after the other, then grow a little and lift while hovered
                float en = clamp01((float)((t - 0.12 * item) / 0.55));
                float slide = (1.f - easeOutBack(en)) * 90.f;
                float sc = 1.f + 0.035f * hov_[item];
                sf::Vector2f cc(r.left + r.width / 2.f, r.top + r.height / 2.f);
                sf::View v = base;
                v.setSize(base.getSize().x / sc, base.getSize().y / sc);
                sf::Vector2f oc = base.getCenter();
                v.setCenter(cc.x + (oc.x - cc.x) / sc, cc.y + (oc.y - cc.y) / sc + slide / sc + 8.f * hov_[item]);
                w.setView(v);
            }
            if (owned) drawGlow(w, r, 12.f, Theme::Gold(), 0.35f + 0.15f * (float)std::sin(t * 3.0));
            if (hov_[item] > 0.01f) drawGlow(w, r, 14.f, Theme::Gold(), 0.5f * hov_[item]);
            drawPanel(w, r, Theme::Panel(), Theme::Ink());
            drawRoundRect(w, sf::FloatRect(r.left + 6.f, r.top + 6.f, r.width - 12.f, r.height - 12.f), 10.f, sf::Color::Transparent, withAlpha(Theme::Gold(), 0.45f), 2.f);
            drawInkText(w, f.ui(), itemTitle(item), r.left + r.width / 2.f, r.top + 20.f, 26, Theme::Gold(), 3.f, true);
            drawText(w, f.regular, SaveManager::paysInStars(item) ? "Costs stars" : "Costs gems", r.left + r.width / 2.f, r.top + 54.f, 14, Theme::Dim(), true);
            if (hov_[item] > 0.02f) {                                              // a diagonal shine sweeps over the hovered card
                float sx = r.left - 60.f + (float)std::fmod(t * 0.9, 1.0) * (r.width + 120.f);
                for (int b = 0; b < 3; ++b) {
                    sf::ConvexShape band(4);
                    float x0 = sx + (float)b * 14.f;
                    band.setPoint(0, sf::Vector2f(minOf(maxOf(x0, r.left), r.left + r.width), r.top + 8.f));
                    band.setPoint(1, sf::Vector2f(minOf(maxOf(x0 + 12.f, r.left), r.left + r.width), r.top + 8.f));
                    band.setPoint(2, sf::Vector2f(minOf(maxOf(x0 - 28.f, r.left), r.left + r.width), r.top + r.height - 8.f));
                    band.setPoint(3, sf::Vector2f(minOf(maxOf(x0 - 40.f, r.left), r.left + r.width), r.top + r.height - 8.f));
                    band.setFillColor(sf::Color(255, 240, 190, (sf::Uint8)(34.f * hov_[item])));
                    w.draw(band);
                }
            }
            drawPreview(w, item, previewRect(item));
            if (owned || hov_[item] > 0.02f) {                                      // twinkling stars around the preview
                sf::FloatRect pv = previewRect(item);
                for (int k = 0; k < 5; ++k) {
                    float tw = 0.5f + 0.5f * (float)std::sin(t * 3.0 + k * 1.7 + item);
                    drawStar(w, sf::Vector2f(pv.left + 14.f + hash01(k + item * 9) * (pv.width - 28.f), pv.top + 12.f + hash01(k + 40 + item * 9) * (pv.height - 24.f)),
                             3.f + 5.f * tw, withAlpha(Theme::Gold(), (owned ? 0.55f : 0.9f * hov_[item]) * tw), (float)(t * 60.0));
                }
            }
            // description (wrapped, at most four lines)
            List<std::string> lines = wrapText(f.regular, itemDescription(item), 15, r.width - 56.f);
            for (size_t k = 0; k < lines.size() && k < 4; ++k)
                drawText(w, f.regular, lines[k], r.left + r.width / 2.f, r.top + 268.f + (float)k * 20.f, 15, Theme::Text(), true);
            // style swatches (outfits / torches); the equipped one has a gold ring
            if (item != ShopItem::MasterKey) {
                int equipped = item == ShopItem::Outfit ? app.save.outfit() : app.save.torch();
                int hover = swatchAt(item, app.mouse);
                for (int k = 0; k < styleCount(item); ++k) {
                    sf::Vector2f sc = swatchCentre(item, k);
                    bool sel = owned ? k == equipped : k == 0, hot = hover == k;
                    sf::CircleShape ring(20.f + (hot ? 3.f + 1.5f * (float)std::sin(t * 10.0) : 0.f), 24);          // hovered colours bounce
                    ring.setOrigin(ring.getRadius(), ring.getRadius());
                    ring.setPosition(sc);
                    ring.setFillColor(item == ShopItem::Outfit ? outfitColor(k) : torchColor(k));
                    ring.setOutlineThickness(sel ? 4.f : 3.f);
                    ring.setOutlineColor(sel ? Theme::Gold() : Theme::Ink());
                    w.draw(ring);
                    if (!owned && k > 0) {   // locked until bought: dim the colour and show a small padlock
                        sf::CircleShape dim(20.f, 24);
                        dim.setOrigin(20.f, 20.f);
                        dim.setPosition(sc);
                        dim.setFillColor(sf::Color(40, 30, 34, 150));
                        w.draw(dim);
                        Ui::padlock(w, sc, 0.42f, 0.f, true);
                    }
                    if (sel && owned) drawText(w, f.symbols, "\xE2\x9C\x93", sc.x, sc.y - 10.f, 18, Theme::Ink(), true);   // check mark: colour is never the only signal
                }
                int nameIdx = hover >= 0 ? hover : (owned ? equipped : 0);
                std::string nm = (item == ShopItem::Outfit ? "Outfit: " + outfitName(nameIdx) : "Torch: " + torchName(nameIdx));
                drawInkText(w, f.ui(), nm, r.left + r.width / 2.f, r.top + 404.f, 16, Theme::Text(), 2.f, true);
            } else {
                drawInkText(w, f.ui(), owned ? "Permanent - saved with your progress" : "One purchase, valid forever", r.left + r.width / 2.f,
                            r.top + 372.f, 15, owned ? Theme::Ok() : Theme::Dim(), 2.f, true);
            }
            // price row + buy button (or the OWNED badge)
            float py = r.top + r.height - 104.f;
            if (owned) {
                drawInkText(w, f.symbols, "\xE2\x9C\x93  OWNED", r.left + r.width / 2.f, r.top + r.height - 74.f, 24, Theme::Ok(), 3.f, true);
            } else {
                bool stars = SaveManager::paysInStars(item);
                currencyLabel(w, r.left + r.width / 2.f, py, stars, std::to_string(SaveManager::price(item)) + (stars ? " STARS" : " GEMS"), 22,
                              stars ? Theme::Gold() : sf::Color(255, 150, 190));
                Button bb = buyButton(item);
                if (bb.enabled) drawGlow(w, bb.rect, 12.f, Theme::Gold(), 0.18f + 0.14f * (float)std::sin(t * 4.0) + 0.3f * hov_[item]);   // "buy me" pulse
                bb.draw(w, f, app.mouse);
            }
            if (coinT > 0.0 && coinCard == item) {   // coins rain over the card that was just bought
                for (int k = 0; k < 12; ++k) {
                    float ph = (float)std::fmod((1.4 - coinT) * 0.9 + hash01(k) * 0.6, 1.0);
                    Cartoon::coin(w, f.ui(), sf::Vector2f(r.left + 30.f + hash01(k + 30) * (r.width - 60.f), r.top + 40.f + ph * 300.f), 9.f,
                                  (float)(t * 6.0 + k), (float)minOf(1.0, coinT * 2.0) * (1.f - ph));
                }
            }
            w.setView(base);
        }
        w.setView(base);
        back.draw(w, f, app.mouse);
        if (toastT > 0.0) {
            float a = (float)minOf(1.0, toastT * 2.0);
            drawInkText(w, f.ui(), toast, cx, app.size().y - 98.f, 18, withAlpha(toastOk ? Theme::Ok() : Theme::Error(), a), 2.5f, true);
        }
    }
};

class FinaleScreen : public Screen {
public:
    const char* pageName() const override { return "Finale"; }
private:
    double t = 0;
    Button mapBtn{{}, "Campaign map", "map"}, menuBtn{{}, "Main menu", "menu"};

public:
    explicit FinaleScreen(App& a) : Screen(a) {}
    void layout() {
        float cx = app.size().x / 2.f, y = app.size().y - 110.f;
        mapBtn.rect = sf::FloatRect(cx - 195.f, y, 180.f, 46.f);
        menuBtn.rect = sf::FloatRect(cx + 15.f, y, 180.f, 46.f);
        menuBtn.highlight = true;
    }
    void handle(const sf::Event& e) override {
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) { app.switchTo(app.makeMenu()); return; }
        if (e.type != sf::Event::MouseButtonPressed || e.mouseButton.button != sf::Mouse::Left) return;
        layout();
        if (mapBtn.contains(app.mouse)) app.switchTo(app.makeMap());
        else if (menuBtn.contains(app.mouse)) app.switchTo(app.makeMenu());
    }
    void update(double dt) override { t += dt; }
    void draw(sf::RenderWindow& w) override {
        layout();
        const Fonts& f = app.fonts;
        sf::Vector2f sz = app.size();
        float cx = sz.x / 2.f;
        // coins raining from the sky (positions come from a hash of the coin index)
        for (int i = 0; i < 40; ++i) {
            float speed = 90.f + 120.f * hash01(i + 40);
            float start = hash01(i + 80) * 6.f;
            double age = t - start;
            if (age < 0) continue;
            float y = (float)std::fmod(age * speed, (double)sz.y + 80.0) - 40.f;
            float x = hash01(i) * sz.x + 18.f * (float)std::sin(age * 2.0 + i);
            Cartoon::coin(w, f.ui(), sf::Vector2f(x, y), 9.f + 5.f * hash01(i + 120), (float)(age * 4.0 + i), 0.9f);
        }
        // title burst + text
        float pop = easeOutBack(clamp01((float)t / 0.6f));
        Cartoon::burst(w, f.ui(), sf::Vector2f(cx, 150.f), 120.f * pop, Theme::Gold(), "", 0, (float)std::sin(t * 1.5) * 5.f);
        drawInkText(w, f.ui(), "CAMPAIGN", cx, 102.f, (unsigned)(10 + 30 * pop), Theme::Text(), 4.f, true);
        drawInkText(w, f.ui(), "COMPLETE!", cx, 142.f, (unsigned)(12 + 36 * pop), Theme::Text(), 4.f, true);
        // summary board
        float boardA = clamp01((float)(t - 0.6) / 0.5f);
        if (boardA > 0.f) {
            int total = 0, stars = app.save.totalStars(), maxStars = 3 * (int)app.levels.campaign().size();
            for (auto& d : app.levels.campaign()) total += app.save.best(d.id);
            sf::FloatRect b(cx - 300.f, 300.f, 600.f, 210.f);
            drawPanel(w, b, withAlpha(Theme::Panel(), boardA), withAlpha(Theme::Ink(), boardA));
            drawText(w, f.ui(), "All 20 vaults cracked - the Living Vault is yours.", cx, b.top + 18.f, 19,
                     withAlpha(Theme::Text(), boardA), true);
            for (int i = 0; i < 3; ++i) {
                sf::Vector2f c(cx - 60.f + 60.f * i, b.top + 84.f);
                float k = easeOutBack(clamp01((float)(t - 0.9 - 0.2 * i) / 0.4f));
                drawStar(w, c, 26.f * k, Theme::Ink(), (float)(t * 20.0));
                drawStar(w, c, 22.f * k, Theme::Gold(), (float)(t * 20.0));
            }
            drawText(w, f.ui(), "Stars " + std::to_string(stars) + " / " + std::to_string(maxStars) +
                                    "      Total best score " + std::to_string(total),
                     cx, b.top + 124.f, 18, withAlpha(Theme::Gold(), boardA), true);
            drawText(w, f.regular,
                     stars < maxStars ? "Replay levels without hints to collect the missing stars."
                                      : "Every star collected. A perfect heist!",
                     cx, b.top + 160.f, 15, withAlpha(Theme::Dim(), boardA), true);
        }
        // the getaway: robber runs right along the street, police lights chase from behind
        float streetY = sz.y - 150.f;
        float run = (float)std::fmod(t * 140.0, (double)sz.x + 300.0) - 150.f;
        bool red = std::sin(t * 12.0) > 0;
        sf::FloatRect car(run - 260.f, streetY - 38.f, 120.f, 34.f);
        drawRoundRect(w, sf::FloatRect(car.left + 4.f, car.top + 5.f, car.width, car.height), 10.f, sf::Color(0, 0, 0, 110),
                      sf::Color::Transparent);
        drawRoundRect(w, car, 10.f, sf::Color(240, 240, 250), Theme::Ink(), 3.f);
        drawRoundRect(w, sf::FloatRect(car.left + 28.f, car.top - 16.f, 62.f, 18.f), 6.f, sf::Color(240, 240, 250), Theme::Ink(), 3.f);
        drawText(w, f.ui(), "POLICE", car.left + car.width / 2.f, car.top + 8.f, 13, Theme::Ink(), true);
        for (int k = 0; k < 2; ++k) {
            sf::CircleShape lamp(7.f, 16);
            lamp.setOrigin(7.f, 7.f);
            lamp.setPosition(car.left + 46.f + 26.f * k, car.top - 20.f);
            lamp.setFillColor((k == 0) == red ? sf::Color(255, 60, 60) : sf::Color(60, 120, 255));
            lamp.setOutlineThickness(2.f);
            lamp.setOutlineColor(Theme::Ink());
            w.draw(lamp);
            sf::CircleShape wheel(11.f, 20);
            wheel.setOrigin(11.f, 11.f);
            wheel.setPosition(car.left + 26.f + 68.f * k, car.top + car.height);
            wheel.setFillColor(Theme::Ink());
            w.draw(wheel);
        }
        sf::CircleShape glow(60.f, 30);
        glow.setOrigin(60.f, 60.f);
        glow.setPosition(car.left + 59.f, car.top - 20.f);
        glow.setFillColor(red ? sf::Color(255, 60, 60, 40) : sf::Color(60, 120, 255, 40));
        w.draw(glow);
        Cartoon::robber(w, sf::Vector2f(run, streetY), 1.6f, t * 1.6, true, 1, app.save.outfit());
        if (std::fmod(t, 3.0) < 1.2)
            Cartoon::burst(w, f.ui(), sf::Vector2f(run + 70.f, streetY - 120.f), 44.f, Theme::Red(), "SEE YA!", 15, -6.f);
        mapBtn.draw(w, f, app.mouse);
        menuBtn.draw(w, f, app.mouse);
    }
};

} // namespace

Box<Screen> App::makeFinale() { return makeBox<FinaleScreen>(*this); }

Box<Screen> App::makeMenu() { return makeBox<MenuScreen>(*this); }
Box<Screen> App::makeMap() { return makeBox<MapScreen>(*this); }
Box<Screen> App::makeResult(Box<Level> l) { return makeBox<ResultScreen>(*this, mv(l)); }
Box<Screen> App::makeLeaderboard() { return makeBox<LeaderboardScreen>(*this); }
Box<Screen> App::makeSettings() { return makeBox<SettingsScreen>(*this); }
Box<Screen> App::makeShop() { return makeBox<ShopScreen>(*this); }
