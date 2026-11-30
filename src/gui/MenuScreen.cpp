// The main menu of App (final design, chosen by the user): D1's brick vault cut-away tinted slate-violet, the Escape Network drawn over it (gold route
// from the vault to the exit), the logo, a board of four navy-and-gold planks (Start Campaign, Bob's Notebook, Story, Options), a continue card, the
// Black Market crate (gem shop), the detailed story Bob at the bottom left, the WANTED poster, and small Exit / Help icons.
#include <cmath>
#include "App.h"
#include "BobArt.h"
#include "Cartoon.h"
#include "Characters.h"
#include "Patrol.h"
#include "Scenes.h"
#include "Theme.h"
#include "UiKit.h"

namespace {

// a WANTED poster with Bob's mugshot
void poster(sf::RenderTarget& w, const Fonts& f, sf::Vector2f c, float s, float rot) {
    sf::Transform tr;
    tr.translate(c).rotate(rot).scale(s, s);
    sf::RenderStates rs(tr);
    sf::RectangleShape sh(sf::Vector2f(130.f, 170.f));
    sh.setOrigin(65.f, 85.f);
    sh.setPosition(6.f, 7.f);
    sh.setFillColor(sf::Color(0, 0, 0, 120));
    w.draw(sh, rs);
    sf::RectangleShape paper(sf::Vector2f(130.f, 170.f));
    paper.setOrigin(65.f, 85.f);
    paper.setFillColor(sf::Color(236, 222, 180));
    paper.setOutlineThickness(3.f);
    paper.setOutlineColor(Theme::Ink());
    w.draw(paper, rs);
    sf::Text title;
    title.setFont(f.victory());
    title.setString("WANTED");
    title.setCharacterSize(26);
    title.setFillColor(sf::Color(150, 40, 40));
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width / 2.f, 0.f);
    title.setPosition(0.f, -78.f);
    w.draw(title, rs);
    sf::CircleShape pin(5.f);
    pin.setOrigin(5.f, 5.f);
    pin.setPosition(0.f, -84.f);
    pin.setFillColor(sf::Color(200, 60, 50));
    w.draw(pin, rs);
    BobArt::head(w, Pal::Colour(), c + sf::Vector2f(0.f, 10.f * s), 0.2f * s * 1.7f, BobExpr::Grin, 1, 0.f, 0.0);
    sf::Text rew;
    rew.setFont(f.victory());
    rew.setString("$$$");
    rew.setCharacterSize(22);
    rew.setFillColor(sf::Color(150, 40, 40));
    sf::FloatRect rb = rew.getLocalBounds();
    rew.setOrigin(rb.left + rb.width / 2.f, 0.f);
    rew.setPosition(0.f, 50.f);
    w.draw(rew, rs);
}

}  // namespace

// the gem on the black-market crate (a cut gem: six facets)
static void gem(sf::RenderTarget& w, sf::Vector2f c, float s) {
    sf::ConvexShape g(6);
    const sf::Vector2f p[6] = {sf::Vector2f(0.f, -1.f), sf::Vector2f(0.85f, -0.38f), sf::Vector2f(0.85f, 0.38f), sf::Vector2f(0.f, 1.f), sf::Vector2f(-0.85f, 0.38f), sf::Vector2f(-0.85f, -0.38f)};
    for (int k = 0; k < 6; ++k) g.setPoint((size_t)k, sf::Vector2f(c.x + p[k].x * s, c.y + p[k].y * s));
    g.setFillColor(sf::Color(238, 78, 124));
    g.setOutlineThickness(3.f);
    g.setOutlineColor(Theme::Ink());
    w.draw(g);
    sf::ConvexShape top(3);
    top.setPoint(0, sf::Vector2f(c.x, c.y - s));
    top.setPoint(1, sf::Vector2f(c.x + 0.85f * s, c.y - 0.38f * s));
    top.setPoint(2, sf::Vector2f(c.x - 0.85f * s, c.y - 0.38f * s));
    top.setFillColor(sf::Color(255, 170, 200));
    w.draw(top);
}

// the black market: a wooden crate with its lid propped open, a gem shining inside, and a sign hanging above it on two chains
static void blackMarket(sf::RenderTarget& w, const Fonts& f, sf::FloatRect r, double time, bool hot, int gems) {
    sf::Vector2f c(r.left + r.width / 2.f, r.top + r.height);
    if (hot) drawGlow(w, r, 14.f, Theme::Gold(), 0.55f);
    sf::FloatRect sign(c.x - 76.f, r.top - 8.f, 152.f, 30.f);
    for (int i = 0; i < 2; ++i) { sf::RectangleShape ch(sf::Vector2f(3.f, 30.f)); ch.setPosition(sign.left + 18.f + 112.f * (float)i, sign.top - 24.f); ch.setFillColor(sf::Color(150, 150, 176)); w.draw(ch); }
    drawRoundRect(w, sign, 6.f, sf::Color(26, 24, 60), Theme::Gold(), 3.f);
    drawInkText(w, f.ui(), "BLACK MARKET", sign.left + sign.width / 2.f, sign.top + 3.f, 17, Theme::Gold(), 2.f, true);
    float sway = 2.f * (float)std::sin(time * 1.5);
    sf::FloatRect crate(c.x - 62.f, c.y - 62.f, 124.f, 62.f);                                 // the crate
    drawRoundRect(w, crate, 4.f, sf::Color(112, 80, 62), Theme::Ink(), 4.f);
    for (int i = 1; i < 3; ++i) { sf::RectangleShape pl(sf::Vector2f(crate.width - 6.f, 3.f)); pl.setPosition(crate.left + 3.f, crate.top + 20.f * (float)i); pl.setFillColor(sf::Color(70, 48, 40)); w.draw(pl); }
    sf::ConvexShape lid(4);                                                                   // the open lid leaning back
    lid.setPoint(0, sf::Vector2f(crate.left - 2.f, crate.top)); lid.setPoint(1, sf::Vector2f(crate.left + 124.f + 2.f, crate.top));
    lid.setPoint(2, sf::Vector2f(crate.left + 112.f, crate.top - 40.f + sway)); lid.setPoint(3, sf::Vector2f(crate.left + 12.f, crate.top - 40.f + sway));
    lid.setFillColor(sf::Color(132, 96, 74));
    lid.setOutlineThickness(4.f);
    lid.setOutlineColor(Theme::Ink());
    w.draw(lid);
    drawGlow(w, sf::FloatRect(c.x - 30.f, crate.top - 40.f, 60.f, 60.f), 30.f, sf::Color(255, 120, 170), 0.35f);
    gem(w, sf::Vector2f(c.x, crate.top - 14.f + 3.f * (float)std::sin(time * 2.0)), 20.f);
    drawStar(w, sf::Vector2f(c.x + 22.f, crate.top - 30.f), 5.f + 3.f * (float)std::sin(time * 4.0), sf::Color(255, 244, 200), (float)(time * 60.0));
    sf::FloatRect chip(c.x - 40.f, c.y + 6.f, 80.f, 24.f);                                    // the gem count
    drawRoundRect(w, chip, 10.f, sf::Color(20, 16, 52, 235), Theme::Ink(), 2.f);
    gem(w, sf::Vector2f(chip.left + 16.f, chip.top + 12.f), 8.f);
    drawInkText(w, f.ui(), std::to_string(gems), chip.left + 56.f, chip.top + 2.f, 17, sf::Color(255, 160, 196), 2.f, true);
}

void App::drawMenu(sf::Vector2f mouse) {
    const float W = (float)kW, H = (float)kH, cx = W / 2.f;
    const sf::Vector2f size(W, H);
    menuCutaway_.draw(win_, size, time_, save_.outfit(), save_.torch());
    sf::RectangleShape tint(size);                                  // the vault bricks of Deliverable 1, tinted slate-violet like the intro
    tint.setFillColor(sf::Color(118, 124, 214));
    win_.draw(tint, sf::RenderStates(sf::BlendMultiply));
    DungeonRoom rooms[12];
    int nr = DungeonCutaway::rooms(W, H, rooms);
    auto node = [&](int i) { return sf::Vector2f(rooms[i].x + rooms[i].w * 0.5f, DungeonCutaway::floorY(rooms[i]) - 26.f); };
    const sf::Vector2f exitPos(W - 60.f, 50.f);
    poster(win_, fonts_, sf::Vector2f(rooms[2].x + 90.f, rooms[2].y + 100.f), 1.1f, -4.f);
    // ---- the Escape Network over the vault: chambers are vertices, passages are edges, the gold route climbs from the vault to the exit ----
    for (int a = 0; a < nr; ++a)
        for (int b = a + 1; b < nr; ++b) {
            bool sameRow = std::fabs(rooms[a].y - rooms[b].y) < 1.f, nextRow = std::fabs(rooms[a].y + rooms[a].h - rooms[b].y) < 2.f;
            bool touch = sameRow ? std::fabs(rooms[a].x + rooms[a].w - rooms[b].x) < 3.f : (nextRow && rooms[a].x < rooms[b].x + rooms[b].w && rooms[b].x < rooms[a].x + rooms[a].w);
            if (!touch) continue;
            sf::Vector2f p = node(a), q = node(b), d = q - p;
            float len = std::sqrt(d.x * d.x + d.y * d.y);
            for (float u = 0.f; u < len; u += 16.f) {
                sf::RectangleShape dash(sf::Vector2f(8.f, 3.f));
                dash.setOrigin(0.f, 1.5f);
                dash.setPosition(p + d / len * u);
                dash.setRotation(std::atan2(d.y, d.x) * 180.f / 3.14159265f);
                dash.setFillColor(sf::Color(200, 200, 255, 38));
                win_.draw(dash);
            }
        }
    const int route[7] = {9, 10, 7, 6, 3, 1, -1};                   // -1 = the exit sign outside the building
    const int routeLen = nr > 10 ? 7 : 0;
    for (int k = 0; k + 1 < routeLen; ++k) {
        sf::Vector2f p = node(route[k]), q = route[k + 1] < 0 ? exitPos : node(route[k + 1]), d = q - p;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        for (float u = (float)std::fmod(time_ * 40.0, 22.0) - 22.f; u < len; u += 22.f) {
            float u0 = u < 0.f ? 0.f : u, u1 = u + 12.f > len ? len : u + 12.f;
            if (u1 <= u0) continue;
            sf::RectangleShape dash(sf::Vector2f(u1 - u0, 5.f));
            dash.setOrigin(0.f, 2.5f);
            dash.setPosition(p + d / len * u0);
            dash.setRotation(std::atan2(d.y, d.x) * 180.f / 3.14159265f);
            dash.setFillColor(sf::Color(255, 210, 70, 200));
            win_.draw(dash);
        }
    }
    for (int i = 0; i < nr; ++i) {
        bool onRoute = false;
        for (int k = 0; k < routeLen; ++k) if (route[k] == i) onRoute = true;
        sf::CircleShape v(onRoute ? 11.f : 7.f, 20);
        v.setOrigin(v.getRadius(), v.getRadius());
        v.setPosition(node(i));
        v.setFillColor(onRoute ? sf::Color(255, 214, 80) : sf::Color(190, 190, 235));
        v.setOutlineThickness(3.f);
        v.setOutlineColor(Theme::Ink());
        win_.draw(v);
    }
    sf::RectangleShape shade(size);
    shade.setFillColor(sf::Color(6, 4, 24, 100));
    win_.draw(shade);
    // ---- the stars chip, the logo, Bob ----
    {
        std::string stars = "Stars: " + std::to_string(save_.totalStars()) + " / " + std::to_string(3 * (int)levels_.campaign().size());
        float tw = textWidth(fonts_.ui(), stars, 17);
        sf::FloatRect chip(18.f, 14.f, 58.f + tw, 34.f);
        drawRoundRect(win_, chip, 12.f, sf::Color(18, 14, 52, 230), Theme::Ink(), 3.f);
        drawStar(win_, sf::Vector2f(chip.left + 24.f, chip.top + 17.f), 13.f, Theme::Ink());
        drawStar(win_, sf::Vector2f(chip.left + 24.f, chip.top + 17.f), 10.f, Theme::Gold());
        drawInkText(win_, fonts_.ui(), stars, chip.left + 44.f, chip.top + 17.f - 11.f, 17, Theme::Gold(), 2.f);
    }
    { logo_.draw(win_, fonts_, sf::Vector2f(cx, 176.f), 0.45f, time_); drawRole(win_, fonts_, TypeRole::Heading, "THE ESCAPE NETWORK", cx, 322.f, 32); }
    {
        const Pal pal = Pal::Colour();
        const float bobY = 3.f * (float)std::sin(time_ * 1.6);
        // the detailed Bob of the story: a bust at the bottom left, smirking at the menu, his loot sack beside him
        BobArt::sack(win_, pal, fonts_, sf::Vector2f(70.f, H - 4.f), 0.62f);
        BobArt::torso(win_, pal, sf::Vector2f(205.f, H - 24.f + bobY), 0.8f, 1, false, time_);
        BobArt::head(win_, pal, sf::Vector2f(209.f, H - 117.f + bobY), 0.8f, BobExpr::Smirk, 1, 0.8f, time_);
    }
    // ---- the board and its four planks ----
    List<Button> bs = buttons();
    {
        float top = bs[0].rect.top, bottom = bs[3].rect.top + bs[3].rect.height;
        drawRoundRect(win_, sf::FloatRect(cx - 176.f, top - 20.f, 352.f, bottom - top + 40.f), 18.f, sf::Color(10, 10, 36, 215), sf::Color(200, 160, 60), 3.f);
    }
    for (size_t i = 0; i < bs.size(); ++i) {
        const Button& b = bs[i];
        bool hot = b.enabled && b.contains(mouse);
        sf::Vector2f c(b.rect.left + b.rect.width / 2.f, b.rect.top + b.rect.height / 2.f);
        if (b.id == "#shop") {
            blackMarket(win_, fonts_, b.rect, time_, hot, save_.gems());
            continue;
        }
        if (b.id == "#start" && b.label == "Continue") {             // the continue card: where Bob is on the route
            const List<LevelDef>& camp = levels_.campaign();
            const LevelDef& d = camp[(size_t)currentMission()];
            bool fresh = save_.totalStars() == 0;
            drawRoundRect(win_, sf::FloatRect(b.rect.left, b.rect.top + 4.f, b.rect.width, b.rect.height), 14.f, Theme::Ink(), sf::Color::Transparent);
            drawRoundRect(win_, b.rect, 14.f, sf::Color(20, 22, 60, 240), hot ? sf::Color(255, 226, 140) : sf::Color(200, 160, 60), 3.f);
            drawText(win_, fonts_.ui(), fresh ? "NEW GAME" : "CONTINUE", b.rect.left + 14.f, b.rect.top + 6.f, 15, Theme::Gold());
            drawText(win_, fonts_.ui(), d.id + "  " + ellipsize(fonts_.ui(), d.title, 20, b.rect.width - 70.f), b.rect.left + 14.f, b.rect.top + 26.f, 20, Theme::Text());
            for (size_t k = 0; k < camp.size(); ++k) {                // ten dots: the route so far
                sf::Vector2f dp(b.rect.left + 20.f + 20.5f * (float)k, b.rect.top + b.rect.height - 26.f);
                bool cleared = save_.stars(camp[k].id) > 0, cur = (int)k == currentMission();
                sf::CircleShape dot(cur ? 7.f : 5.f, 16);
                dot.setOrigin(dot.getRadius(), dot.getRadius());
                dot.setPosition(dp);
                dot.setFillColor(cleared ? sf::Color(120, 226, 150) : cur ? Theme::Gold() : sf::Color(70, 70, 110));
                dot.setOutlineThickness(2.f);
                dot.setOutlineColor(Theme::Ink());
                win_.draw(dot);
            }
            drawText(win_, fonts_.regular, "Act " + std::to_string(d.act) + " : " + d.actTitle, b.rect.left + 14.f, b.rect.top + b.rect.height - 18.f, 12, Theme::Dim());
            continue;
        }
        if (b.id == "#help" || b.id == "#exit") {
            Ui::roundButton(win_, fonts_, c, b.rect.width / 2.f, b.id == "#exit" ? UiIcon::Exit : UiIcon::Bulb, b.id == "#exit" ? "EXIT" : "HELP", hot, time_);
            continue;
        }
        Ui::plank(win_, fonts_, b.rect, b.label, hot, b.highlight, 24);
    }
}

