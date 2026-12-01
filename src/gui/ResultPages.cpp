// The two result pages of App: WELL DONE (a night street in front of the landmark of the act: Bob cheers under three stars, confetti, panels slide in) and
// BUSTED (a jail cell under a flashing siren, Bob behind bars, Inspector Vex gloating; panels teach what went wrong).  Both always show: success / failure, the stars, the reference answer and a short
// explanation (Section 6.1 of the brief), on signs next to the scene.
#include <cmath>
#include "App.h"
#include "Cartoon.h"
#include "Characters.h"
#include "ComicArt.h"
#include "Dungeon.h"
#include "Scenes.h"
#include "Theme.h"
#include "UiKit.h"

namespace {

// tints everything drawn so far towards midnight indigo (the D1 dungeon bricks are brown; D2 is night blue)
void indigoTint(sf::RenderTarget& w, sf::Vector2f size, sf::Color c) {
    sf::RectangleShape r(size);
    r.setFillColor(c);
    w.draw(r, sf::RenderStates(sf::BlendMultiply));
}

void bigStars(sf::RenderTarget& w, float cx, float cy, int earned, bool won, double t) {
    if (won && earned > 0) {                                                       // slowly turning light rays
        float a = clamp01((float)(t - 0.2) / 0.6f);
        for (int k = 0; k < 16; ++k) {
            float ang = (float)(t * 12.0) + (float)k * 22.5f;
            sf::ConvexShape ray(3);
            float r0 = 30.f, r1 = 210.f, half = 4.f * 3.14159265f / 180.f, rad = ang * 3.14159265f / 180.f;
            ray.setPoint(0, sf::Vector2f(cx + r0 * std::cos(rad), cy + r0 * std::sin(rad)));
            ray.setPoint(1, sf::Vector2f(cx + r1 * std::cos(rad - half), cy + r1 * std::sin(rad - half)));
            ray.setPoint(2, sf::Vector2f(cx + r1 * std::cos(rad + half), cy + r1 * std::sin(rad + half)));
            ray.setFillColor(withAlpha(Theme::Gold(), a * 0.10f));
            w.draw(ray);
        }
    }
    for (int i = 0; i < 3; ++i) {
        float start = 0.35f + 0.35f * (float)i;
        float k = easeOutBack(clamp01((float)(t - start) / 0.45f));
        if (k <= 0.f) continue;
        float size = (i == 1 ? 46.f : 38.f) * k;
        sf::Vector2f c(cx + (float)(i - 1) * 105.f, cy + (i == 1 ? -8.f : 6.f));
        float rot = (1.f - clamp01((float)(t - start) / 0.45f)) * -140.f;
        if (i < earned) {
            sf::CircleShape halo(size * 1.25f, 32);
            halo.setOrigin(size * 1.25f, size * 1.25f);
            halo.setPosition(c);
            halo.setFillColor(withAlpha(Theme::Gold(), 0.12f + 0.06f * (float)std::sin(t * 4.0 + (double)i)));
            w.draw(halo);
            drawStar(w, sf::Vector2f(c.x + 4.f, c.y + 6.f), size + 4.f, sf::Color(0, 0, 0, 120), rot);
            drawStar(w, c, size + 4.f, Theme::Ink(), rot);
            drawStar(w, c, size, Theme::Gold(), rot);
            drawStar(w, sf::Vector2f(c.x, c.y - size * 0.08f), size * 0.55f, sf::Color(255, 236, 160), rot);
            float land = (float)(t - start - 0.3);
            if (land > 0.f && land < 0.7f)                                          // twinkles burst when the star lands
                for (int s2 = 0; s2 < 8; ++s2) {
                    float ang = (float)s2 * 45.f * 3.14159265f / 180.f + (float)i;
                    float d = size * (1.1f + 1.6f * land);
                    drawStar(w, sf::Vector2f(c.x + d * std::cos(ang), c.y + d * std::sin(ang)), 6.f * (1.f - land / 0.7f), sf::Color(255, 230, 140), land * 300.f);
                }
        } else {
            drawStar(w, c, size + 4.f, Theme::Ink(), rot);
            drawStar(w, c, size, sf::Color(70, 72, 110), rot);
        }
    }
}

// a sign with one or more headed paragraphs; returns the y below the last one
struct Para { std::string head, body; sf::Color headCol, bodyCol; };

float signHeight(const Fonts& f, float width, const Para* paras, int n, unsigned bodySize) {       // how tall a sign must be for its text
    float h = 24.f;
    for (int i = 0; i < n; ++i) {
        if (paras[i].body.empty()) continue;
        List<std::string> lines = wrapText(f.regular, paras[i].body, bodySize, width - 36.f);
        h += (paras[i].head.empty() ? 0.f : 24.f) + (float)lines.size() * ((float)bodySize + 6.f) + (paras[i].head.empty() ? 4.f : 10.f);
    }
    return h + 6.f;
}

float sign(sf::RenderTarget& w, const Fonts& f, sf::FloatRect r, const Para* paras, int n, unsigned bodySize, sf::Color fill) {
    r.height = signHeight(f, r.width, paras, n, bodySize);
    drawPanel(w, r, fill, Theme::Ink());
    drawRoundRect(w, sf::FloatRect(r.left + 6.f, r.top + 6.f, r.width - 12.f, r.height - 12.f), 10.f, sf::Color::Transparent, withAlpha(Theme::Gold(), 0.5f), 2.f);
    float y = r.top + 14.f;
    for (int i = 0; i < n; ++i) {
        if (paras[i].body.empty()) continue;
        if (!paras[i].head.empty()) drawInkText(w, f.ui(), paras[i].head, r.left + 18.f, y, 15, paras[i].headCol, 2.f);
        y = drawWrapped(w, f.regular, paras[i].body, r.left + 18.f, y + (paras[i].head.empty() ? 0.f : 24.f), bodySize, paras[i].bodyCol, r.width - 36.f, 3.f) + (paras[i].head.empty() ? 4.f : 10.f);
    }
    return y;
}

}  // namespace

void App::drawResult(sf::Vector2f mouse) {
    if (!level_) return;
    if (level_->status == LevelStatus::Won) drawWellDone(mouse); else drawBusted(mouse);
}

// ---------------------------------------------------------------------------------------------------------------------------------------------
// WELL DONE: Bob cheers on a night street in front of the landmark of the act.  Animations (all driven by the age of the screen):
//   the title bursts in with a turning ray fan, the three stars drop in one after another and twinkle, confetti and coins fall for as long as the page
//   is open, two soft searchlights sweep the sky, the side panels slide in, the numbers count up, Bob bounces on a shadow, the "Next mission" plate pulses.
// ---------------------------------------------------------------------------------------------------------------------------------------------
namespace {
float slide(double t, double start, double len) { return 1.f - easeOutBack(clamp01((float)((t - start) / len))); }     // 1 = off screen, 0 = in place

void confetti(sf::RenderTarget& w, double t, float W, float H) {
    for (int i = 0; i < 46; ++i) {
        float speed = 0.16f + 0.18f * hash01(i * 3 + 1), ph = (float)std::fmod(t * speed + hash01(i * 3 + 2), 1.0);
        float x = 40.f + hash01(i * 3 + 3) * (W - 80.f) + 22.f * (float)std::sin(t * 1.6 + i);
        float y = -20.f + ph * (H * 0.86f);
        float a = (ph < 0.08f ? ph / 0.08f : ph > 0.85f ? (1.f - ph) / 0.15f : 1.f) * clamp01((float)(t - 0.5) / 0.6f);
        const sf::Color cols[5] = {sf::Color(255, 200, 61), sf::Color(255, 110, 150), sf::Color(110, 220, 255), sf::Color(250, 250, 255), sf::Color(150, 255, 170)};
        sf::Color c = cols[i % 5];
        if (i % 4 == 0) {                                                       // a spinning coin
            float k = (float)std::fabs(std::cos(t * 5.0 + i));
            sf::CircleShape coin(7.f, 18);
            coin.setOrigin(7.f, 7.f);
            coin.setScale(0.25f + 0.75f * k, 1.f);
            coin.setPosition(x, y);
            coin.setFillColor(withAlpha(Theme::Gold(), a));
            coin.setOutlineThickness(1.5f);
            coin.setOutlineColor(withAlpha(Theme::Ink(), a));
            w.draw(coin);
        } else {                                                                // a tumbling paper strip
            sf::RectangleShape r(sf::Vector2f(10.f, 5.f));
            r.setOrigin(5.f, 2.5f);
            r.setScale(1.f, (float)std::cos(t * 4.0 + i * 1.7));
            r.setRotation((float)(t * 120.0 + i * 40.0));
            r.setPosition(x, y);
            r.setFillColor(withAlpha(c, a));
            w.draw(r);
        }
    }
}

void searchlight(sf::RenderTarget& w, sf::Vector2f src, double t, float phase, float W) {
    float a = 1.57f + 0.5f * (float)std::sin(t * 0.5 + phase) * (src.x < W / 2.f ? 1.f : -1.f);
    sf::ConvexShape cone(3);
    cone.setPoint(0, src);
    cone.setPoint(1, src + sf::Vector2f(std::cos(a - 0.10f), std::sin(a - 0.10f)) * 900.f);
    cone.setPoint(2, src + sf::Vector2f(std::cos(a + 0.10f), std::sin(a + 0.10f)) * 900.f);
    cone.setFillColor(sf::Color(255, 250, 220, 20));
    w.draw(cone);
}
}  // namespace

void App::drawWellDone(sf::Vector2f mouse) {
    const ScoreState& s = level_->score;
    const float W = (float)kW, H = (float)kH, cx = W / 2.f;
    const double t = screenAge_;
    const MissionStory* ms = story_.loaded() ? story_.mission(level_->def.id) : nullptr;
    // the world: the act's backdrop (skyline, landmark) over the whole screen, darkened, a street at the bottom
    sf::RectangleShape base(sf::Vector2f(W, H));
    base.setFillColor(sf::Color(10, 8, 30));
    win_.draw(base);
    if (const sf::Texture* bg = actBackdrop(level_->def.act)) {
        sf::Sprite sp(*bg);
        sp.setScale(W / 840.f, H / 500.f);
        win_.draw(sp);
    }
    sf::RectangleShape shade(sf::Vector2f(W, H));
    shade.setFillColor(sf::Color(8, 6, 30, 105));
    win_.draw(shade);
    searchlight(win_, sf::Vector2f(60.f, -20.f), t, 0.f, W);
    searchlight(win_, sf::Vector2f(W - 60.f, -20.f), t, 2.f, W);
    // the pools of light under the stars and on the street
    drawGlow(win_, sf::FloatRect(cx - 220.f, 140.f, 440.f, 300.f), 120.f, Theme::Gold(), 0.16f + 0.05f * (float)std::sin(t * 2.0));
    // title: a turning ray fan and the burst that pops in
    {
        float a = clamp01((float)(t - 0.1) / 0.5f);
        for (int k = 0; k < 14; ++k) {
            float ang = (float)(t * 18.0) + (float)k * 25.7f, rad = ang * 3.14159265f / 180.f;
            sf::ConvexShape ray(3);
            ray.setPoint(0, sf::Vector2f(cx, 100.f));
            ray.setPoint(1, sf::Vector2f(cx + 520.f * std::cos(rad - 0.07f), 100.f + 220.f * std::sin(rad - 0.07f)));
            ray.setPoint(2, sf::Vector2f(cx + 520.f * std::cos(rad + 0.07f), 100.f + 220.f * std::sin(rad + 0.07f)));
            ray.setFillColor(withAlpha(Theme::Gold(), a * 0.07f));
            win_.draw(ray);
        }
    }
    Ui::plaque(win_, fonts_, sf::FloatRect(cx - 95.f, 10.f, 190.f, 34.f), "Mission " + level_->def.id, UiIcon::Star, t);
    Ui::burstTitle(win_, fonts_, sf::Vector2f(cx, 108.f), "WELL DONE!", 46, Theme::Gold(), sf::Color(74, 46, 140), t, t);
    // the street, Bob on his shadow, the stars above him
    {
        sf::RectangleShape road(sf::Vector2f(W, 118.f));
        road.setPosition(0.f, H - 118.f);
        road.setFillColor(sf::Color(30, 28, 56, 235));
        win_.draw(road);
        for (float x = 20.f; x < W; x += 110.f) { sf::RectangleShape d(sf::Vector2f(56.f, 5.f)); d.setPosition(x, H - 46.f); d.setFillColor(sf::Color(236, 206, 96)); win_.draw(d); }
        sf::RectangleShape curb(sf::Vector2f(W, 5.f));
        curb.setPosition(0.f, H - 118.f);
        curb.setFillColor(sf::Color(150, 146, 176));
        win_.draw(curb);
        float hop = std::fabs((float)std::sin(t * 6.0));
        sf::CircleShape sh(70.f - 10.f * hop, 30);
        sh.setOrigin(70.f - 10.f * hop, 70.f - 10.f * hop);
        sh.setScale(1.f, 0.22f);
        sh.setPosition(cx, H - 104.f);
        sh.setFillColor(sf::Color(0, 0, 0, 110));
        win_.draw(sh);
    }
    Characters::robber(win_, sf::Vector2f(cx, H - 108.f), 4.5f, t, RobberPose::Cheer, 1, save_.outfit());
    bigStars(win_, cx, 300.f, level_->stars(), true, t);
    confetti(win_, t, W, H);
    // the left panel: the reference answer and why it works (slides in from the left)
    const sf::Color noteFill(16, 14, 44, 236);
    {
        float off = slide(t, 0.7, 0.7) * -420.f;
        Para left[2] = {{"REFERENCE ANSWER", level_->reference, Theme::Gold(), Theme::Text()}, {"WHY IT WORKS", level_->winText, Theme::Balanced(), Theme::Text()}};
        sign(win_, fonts_, sf::FloatRect(24.f + off, 168.f, 372.f, 0.f), left, 2, 15, noteFill);
    }
    // the right side: the numbers on a card (count up), Bob's line in a speech bubble (slide in from the right)
    {
        float off = slide(t, 0.9, 0.7) * 420.f;
        sf::FloatRect card(884.f + off, 168.f, 372.f, 196.f);
        drawRoundRect(win_, sf::FloatRect(card.left + 5.f, card.top + 6.f, card.width, card.height), 16.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
        drawRoundRect(win_, card, 16.f, noteFill, sf::Color(200, 160, 60), 3.f);
        float k = clamp01((float)((t - 1.2) / 1.0));                                      // the numbers count up
        auto cnt = [&](int v) { return std::to_string((int)((float)v * k + 0.5f)); };
        drawText(win_, fonts_.ui(), "MISSION " + level_->def.id, card.left + 20.f, card.top + 12.f, 15, Theme::Gold());
        drawText(win_, fonts_.ui(), ellipsize(fonts_.ui(), level_->def.title, 24, card.width - 40.f), card.left + 20.f, card.top + 32.f, 24, Theme::Text());
        struct Row { std::string label, value; };
        Row rows[4];
        int nr = 0;
        rows[nr++] = {"HEAT", cnt(s.heat) + " / " + std::to_string(s.capacity)};
        rows[nr++] = {"MISTAKES", cnt(s.mistakes)};
        if (s.routeLevel) rows[nr++] = {"ROUTE COST", cnt(s.routeCost) + " (best " + std::to_string(s.optimal) + ")"};
        rows[nr++] = {"ACTIONS", cnt(level_->actions)};
        for (int i = 0; i < nr; ++i) {
            float ry = card.top + 72.f + (float)i * 26.f;
            drawText(win_, fonts_.ui(), rows[i].label, card.left + 20.f, ry, 14, Theme::Dim());
            drawText(win_, fonts_.ui(), rows[i].value, card.left + card.width - 20.f - textWidth(fonts_.ui(), rows[i].value, 18), ry - 2.f, 18, Theme::Gold());
        }
        if (s.assisted) drawText(win_, fonts_.regular, "Run / Step used: at most 1 star", card.left + 20.f, card.top + card.height - 24.f, 13, Theme::Warning());
    }
    if (ms) {
        float off = slide(t, 1.1, 0.7) * 420.f;
        List<std::string> lines = wrapText(fonts_.ui(), ms->win, 17, 320.f);
        float bh = 54.f + (float)lines.size() * 24.f;
        sf::FloatRect bub(884.f + off, 394.f, 372.f, bh);
        sf::ConvexShape tail(3);
        tail.setPoint(0, sf::Vector2f(bub.left + 2.f, bub.top + bh - 40.f));
        tail.setPoint(1, sf::Vector2f(bub.left + 2.f, bub.top + bh - 10.f));
        tail.setPoint(2, sf::Vector2f(bub.left - 120.f, bub.top + bh + 40.f));
        tail.setFillColor(sf::Color(252, 248, 236));
        tail.setOutlineThickness(5.f);
        tail.setOutlineColor(Theme::Ink());
        win_.draw(tail);
        drawRoundRect(win_, sf::FloatRect(bub.left + 5.f, bub.top + 6.f, bub.width, bub.height), 22.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
        drawRoundRect(win_, bub, 22.f, sf::Color(252, 248, 236), Theme::Ink(), 5.f);
        sf::RectangleShape cover(sf::Vector2f(10.f, 34.f));
        cover.setPosition(bub.left - 3.f, bub.top + bh - 38.f);
        cover.setFillColor(sf::Color(252, 248, 236));
        win_.draw(cover);
        drawText(win_, fonts_.ui(), "BOB SAYS", bub.left + 22.f, bub.top + 12.f, 15, sf::Color(190, 52, 60));
        for (size_t i = 0; i < lines.size(); ++i) drawText(win_, fonts_.ui(), lines[i], bub.left + 22.f, bub.top + 36.f + (float)i * 24.f, 17, sf::Color(40, 30, 56));
    }
    // the plates: the next one pulses gently
    List<Button> bs = buttons();
    for (size_t i = 0; i < bs.size(); ++i) {
        Button b = bs[i];
        float rise = slide(t, 1.4 + 0.12 * (double)i, 0.5) * 120.f;
        b.rect.top += rise;
        if (b.highlight) { float pulse = 0.5f + 0.5f * (float)std::sin(t * 3.0); drawGlow(win_, b.rect, 14.f, Theme::Gold(), 0.20f + 0.25f * pulse); }
        Ui::plank(win_, fonts_, b.rect, b.label, b.enabled && bs[i].contains(mouse), b.highlight, 22, b.enabled);
    }
    if (newPageOpen_ && t > 1.8) drawNewPagePopup(mouse);                                         // the first clear: a new page of Bob's notebook
    if (pageFly_ >= 0.0) {                                                                         // the page flies into the notebook corner
        float k = clamp01((float)(pageFly_ / 0.7));
        float e = k * k * (3.f - 2.f * k);
        sf::Vector2f from(640.f, 390.f), to(70.f, 690.f);
        sf::Vector2f c = from + (to - from) * e;
        c.y -= 120.f * (float)std::sin(e * 3.14159265f);
        float sc = 1.f - 0.82f * e;
        sf::Transform tr;
        tr.translate(c).rotate(-2.f - 360.f * e).scale(sc, sc);
        if (const MissionStory* fm = story_.mission(levelId_)) drawNotePage(tr, *fm, 1.f, 1.f);
        for (int i = 0; i < 6; ++i) drawStar(win_, c + sf::Vector2f((float)i * 18.f * e, -(float)i * 8.f * e), 7.f * (1.f - (float)i / 6.f), withAlpha(Theme::Gold(), 0.8f * (1.f - e)), (float)(i * 40));
    }
}

// ---------------------------------------------------------------------------------------------------------------------------------------------
// BUSTED: the jail cell under a flashing siren (slate bricks, spotlight), Bob behind the bars with his hands up, Inspector Vex gloating outside with a speech
// bubble.  The panels teach: what went wrong (the last mistakes, in plain words), the reference answer, the numbers and the rule to remember.
// ---------------------------------------------------------------------------------------------------------------------------------------------
void App::drawBusted(sf::Vector2f mouse) {
    const ScoreState& s = level_->score;
    const float W = (float)kW, H = (float)kH, cx = W / 2.f;
    const double t = screenAge_;
    const MissionStory* ms = story_.loaded() ? story_.mission(level_->def.id) : nullptr;
    const ActStory* as = story_.loaded() ? story_.act(level_->def.act) : nullptr;
    const bool red = std::fmod(t, 0.6) < 0.3;
    // ---- the scene ----
    chamber_.draw(win_, sf::FloatRect(0.f, 0.f, W, H), DungeonStyle::Trap, Dungeon::seedFromId(level_->def.id), t, 0);
    indigoTint(win_, sf::Vector2f(W, H), sf::Color(120, 120, 220));
    sf::RectangleShape dark(sf::Vector2f(W, H));                                       // the whole room flashes dark red and dark blue with the siren
    dark.setFillColor(red ? sf::Color(60, 6, 20, 70) : sf::Color(6, 8, 40, 70));
    win_.draw(dark);
    Scenes::spotlight(win_, cx, H - 58.f, t);
    Scenes::siren(win_, sf::Vector2f(cx, 46.f), 1.25f, t);
    Scenes::cellBack(win_, cx, 360.f, H - 60.f);
    const float vexScale = 1.25f;
    const sf::Vector2f vexFeet(205.f, H - 66.f);
    ComicArt::vex(win_, vexFeet, vexScale, (float)t * 0.f, true);
    float shake = 3.f * (float)std::sin(t * 30.0) * clamp01((float)(1.0 - t));          // Bob trembles when the door shuts
    Characters::robber(win_, sf::Vector2f(cx + shake, H - 66.f), 3.6f, t, RobberPose::Busted, 1, save_.outfit());
    Scenes::cellBars(win_, cx, 360.f, H - 60.f);
    Ui::burstTitle(win_, fonts_, sf::Vector2f(cx, 122.f), "BUSTED!", 52, sf::Color(255, 98, 82), sf::Color(120, 30, 40), t, t);
    Ui::plaque(win_, fonts_, sf::FloatRect(cx - 95.f, 196.f, 190.f, 34.f), "Mission " + level_->def.id, UiIcon::Cross, t);
    // ---- what went wrong: the last mistakes of the run, taken from the execution record ("MISTAKE: reason (heat a/b)") ----
    List<std::string> mistakes;                                                         // the last three DIFFERENT mistakes, newest first
    for (int i = (int)level_->history.size() - 1; i >= 0 && mistakes.size() < 3; --i) {
        const std::string& h = level_->history[(size_t)i];
        if (h.compare(0, 9, "MISTAKE: ") != 0) continue;
        std::string why = h.substr(9);
        size_t cut = why.rfind(" (heat");
        if (cut != std::string::npos) why = why.substr(0, cut);
        bool dup = false;
        for (size_t k = 0; k < mistakes.size(); ++k) if (mistakes[k] == why) dup = true;
        if (!dup) mistakes.push_back(why);
    }
    const std::string headline = "The heat meter filled up (" + std::to_string(s.heat) + " / " + std::to_string(s.capacity) + ") and the guards closed in.";
    // ---- the panels, sliding in ----
    const sf::Color noteFill(16, 14, 44, 236);
    float yb = 168.f;
    {
        float off = (1.f - easeOutBack(clamp01((float)((t - 0.5) / 0.7)))) * -420.f;
        Para left[6];
        int nl = 0;
        left[nl++] = {"WHAT WENT WRONG", headline, Theme::Error(), sf::Color(255, 214, 206)};
        for (size_t i = 0; i < mistakes.size(); ++i) left[nl++] = {i == 0 ? "YOUR LAST MISTAKES" : "", "x  " + mistakes[i], Theme::Error(), sf::Color(255, 190, 180)};
        left[nl++] = {"THE REFERENCE ANSWER", level_->reference, Theme::Gold(), Theme::Text()};
        yb = sign(win_, fonts_, sf::FloatRect(24.f + off, 168.f, 372.f, 0.f), left, nl, 15, noteFill);
        if (as && !as->taunt.empty()) {                                                  // Vex's taunt in a speech bubble, its tail pointing down at his head
            std::string taunt = as->taunt;
            if (taunt.compare(0, 5, "VEX: ") == 0) taunt = taunt.substr(5);
            List<std::string> lines = wrapText(fonts_.ui(), taunt, 17, 316.f);
            float bh = 52.f + (float)lines.size() * 24.f;
            float headY = vexFeet.y - 190.f * vexScale;
            sf::FloatRect bub(24.f + off, headY - bh - 30.f, 372.f, bh);
            if (bub.top < yb + 12.f) bub.top = yb + 12.f;
            sf::ConvexShape tail(3);
            tail.setPoint(0, sf::Vector2f(bub.left + 70.f, bub.top + bub.height - 4.f));
            tail.setPoint(1, sf::Vector2f(bub.left + 130.f, bub.top + bub.height - 4.f));
            tail.setPoint(2, sf::Vector2f(vexFeet.x + off + 6.f, headY + 18.f));
            tail.setFillColor(sf::Color(252, 248, 236));
            tail.setOutlineThickness(4.f);
            tail.setOutlineColor(Theme::Ink());
            win_.draw(tail);
            drawRoundRect(win_, sf::FloatRect(bub.left + 5.f, bub.top + 6.f, bub.width, bub.height), 20.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
            drawRoundRect(win_, bub, 20.f, sf::Color(252, 248, 236), Theme::Ink(), 5.f);
            sf::ConvexShape root(3);
            root.setPoint(0, sf::Vector2f(bub.left + 76.f, bub.top + bub.height - 6.f));
            root.setPoint(1, sf::Vector2f(bub.left + 124.f, bub.top + bub.height - 6.f));
            root.setPoint(2, sf::Vector2f(bub.left + 100.f, bub.top + bub.height + 14.f));
            root.setFillColor(sf::Color(252, 248, 236));
            win_.draw(root);
            drawText(win_, fonts_.ui(), "INSPECTOR VEX", bub.left + 20.f, bub.top + 10.f, 15, sf::Color(40, 70, 170));
            for (size_t i = 0; i < lines.size(); ++i) drawText(win_, fonts_.ui(), lines[i], bub.left + 20.f, bub.top + 34.f + (float)i * 24.f, 17, sf::Color(40, 30, 56));
        }
    }
    {
        float off = (1.f - easeOutBack(clamp01((float)((t - 0.7) / 0.7)))) * 420.f;
        sf::FloatRect card(884.f + off, 168.f, 372.f, 176.f);
        drawRoundRect(win_, sf::FloatRect(card.left + 5.f, card.top + 6.f, card.width, card.height), 16.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
        drawRoundRect(win_, card, 16.f, noteFill, sf::Color(200, 160, 60), 3.f);
        drawText(win_, fonts_.ui(), "MISSION " + level_->def.id, card.left + 20.f, card.top + 12.f, 15, Theme::Gold());
        drawText(win_, fonts_.ui(), ellipsize(fonts_.ui(), level_->def.title, 24, card.width - 40.f), card.left + 20.f, card.top + 32.f, 24, Theme::Text());
        struct Row { std::string label, value; sf::Color col; };
        Row rows[4];
        int nr = 0;
        rows[nr++] = {"HEAT", std::to_string(s.heat) + " / " + std::to_string(s.capacity), Theme::Error()};
        rows[nr++] = {"MISTAKES", std::to_string(s.mistakes), Theme::Gold()};
        if (s.routeLevel) rows[nr++] = {"ROUTE COST", std::to_string(s.routeCost) + " (best " + std::to_string(s.optimal) + ")", Theme::Gold()};
        rows[nr++] = {"ACTIONS", std::to_string(level_->actions), Theme::Gold()};
        for (int i = 0; i < nr; ++i) {
            float ry = card.top + 72.f + (float)i * 25.f;
            drawText(win_, fonts_.ui(), rows[i].label, card.left + 20.f, ry, 14, Theme::Dim());
            drawText(win_, fonts_.ui(), rows[i].value, card.left + card.width - 20.f - textWidth(fonts_.ui(), rows[i].value, 18), ry - 2.f, 18, rows[i].col);
        }
        if (ms) {
            Para r[1] = {{"REMEMBER: " + ms->page.algorithm, ms->page.rule, Theme::Balanced(), Theme::Text()}};
            float yy = sign(win_, fonts_, sf::FloatRect(884.f + off, 364.f, 372.f, 0.f), r, 1, 15, noteFill);
            drawText(win_, fonts_.regular, "Press Hint (H) in a mission for a reminder.", 884.f + off + 186.f, yy + 14.f, 13, Theme::Dim(), true);
        }
    }
    // ---- the plates: Retry is the gold one ----
    List<Button> bs = buttons();
    for (size_t i = 0; i < bs.size(); ++i) {
        Button b = bs[i];
        b.rect.top += (1.f - easeOutBack(clamp01((float)((t - 1.2 - 0.12 * (double)i) / 0.5)))) * 120.f;
        if (b.highlight) { float pulse = 0.5f + 0.5f * (float)std::sin(t * 3.0); drawGlow(win_, b.rect, 14.f, Theme::Gold(), 0.20f + 0.25f * pulse); }
        Ui::plank(win_, fonts_, b.rect, b.label, b.enabled && bs[i].contains(mouse), b.highlight, 22, b.enabled);
    }
}
