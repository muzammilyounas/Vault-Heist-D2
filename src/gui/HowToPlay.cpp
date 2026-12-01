#include <cmath>
#include "App.h"
#include "BobArt.h"
#include "Characters.h"
#include "CityScene.h"
#include "Cartoon.h"
#include "Theme.h"
#include "UiKit.h"
#include "ViewClip.h"

// ---------------------------------------------------------------------------------------------------------------------------------------------
// HOW TO PLAY: six illustrated panels (goal, your moves, colours and symbols, heat, stars, keys).  Every panel is drawn in its own 360 x 250 space (ViewMap) and mapped onto
// whatever rectangle it is shown in (a grid of six, or one big panel per page), so both layouts share the same drawing code.
// ---------------------------------------------------------------------------------------------------------------------------------------------
namespace {
void keycap(sf::RenderTarget& w, const Fonts& f, sf::Vector2f p, float width, const std::string& label, bool hot) {
    drawRoundRect(w, sf::FloatRect(p.x, p.y + 3.f, width, 28.f), 6.f, sf::Color(0, 0, 0, 120), sf::Color::Transparent);
    drawRoundRect(w, sf::FloatRect(p.x, p.y - (hot ? 0.f : 1.f), width, 28.f), 6.f, hot ? sf::Color(255, 226, 150) : sf::Color(236, 236, 246), Theme::Ink(), 2.f);
    drawText(w, f.ui(), label, p.x + width / 2.f, p.y + 3.f, 15, Theme::Ink(), true);
}
}  // namespace

void App::drawHowPanel(int i, sf::FloatRect dst, bool hot) {
    const double t = time_;
    const float sx = dst.width / 360.f, sy = dst.height / 250.f;                             // the frame is drawn at screen size first (crisp corners), then the content is mapped
    drawRoundRect(win_, dst, 16.f * sx, sf::Color(14, 14, 44, 240), hot ? sf::Color(255, 226, 140) : Theme::Gold(), 3.f);
    drawRoundRect(win_, sf::FloatRect(dst.left + 5.f * sx, dst.top + 5.f * sy, 350.f * sx, 36.f * sy), 11.f * sx, hot ? sf::Color(60, 52, 130) : sf::Color(40, 36, 96), sf::Color::Transparent);
    ViewMap map(win_, dst, 360.f, 250.f);
    sf::CircleShape badge(13.f, 20);                                                      // the panel number in a gold badge
    badge.setOrigin(13.f, 13.f);
    badge.setPosition(24.f, 22.f);
    badge.setFillColor(Theme::Gold());
    badge.setOutlineThickness(2.f);
    badge.setOutlineColor(Theme::Ink());
    win_.draw(badge);
    drawText(win_, fonts_.ui(), std::to_string(i + 1), 24.f, 11.f, 18, Theme::Ink(), true);
    const char* titles[6] = {"THE GOAL", "YOUR MOVES", "COLOURS AND SYMBOLS", "HEAT", "STARS", "KEYS"};    // a local table: no file-scope constants
    drawText(win_, fonts_.ui(), titles[i], 48.f, 9.f, 20, Theme::Text());

    if (i == 0) {                                                                      // the goal: Bob walks the route from the vault to the airfield
        const sf::Vector2f v[5] = {sf::Vector2f(40.f, 150.f), sf::Vector2f(120.f, 100.f), sf::Vector2f(190.f, 160.f), sf::Vector2f(260.f, 100.f), sf::Vector2f(320.f, 140.f)};
        for (int k = 0; k + 1 < 5; ++k) { sf::Vector2f a = v[k], b = v[k + 1], d = b - a; float len = std::sqrt(d.x * d.x + d.y * d.y); sf::RectangleShape r(sf::Vector2f(len, 10.f)); r.setOrigin(0.f, 5.f); r.setPosition(a); r.setRotation(std::atan2(d.y, d.x) * 57.29578f); r.setFillColor(sf::Color(58, 58, 70)); win_.draw(r); }
        for (int k = 0; k + 1 < 5; ++k) { sf::Vector2f a = v[k], b = v[k + 1]; for (int q = 0; q < 6; ++q) { sf::Vector2f p = a + (b - a) * ((float)q / 6.f); sf::RectangleShape d(sf::Vector2f(5.f, 2.f)); d.setPosition(p); d.setFillColor(sf::Color(232, 200, 84)); win_.draw(d); } }
        for (int k = 0; k < 5; ++k) { sf::CircleShape c(11.f, 16); c.setOrigin(11.f, 11.f); c.setPosition(v[k]); c.setFillColor(k == 0 ? Theme::Red() : k == 4 ? Theme::Moon() : sf::Color(150, 150, 190)); c.setOutlineThickness(3.f); c.setOutlineColor(Theme::Ink()); win_.draw(c); }
        drawText(win_, fonts_.ui(), "VAULT", v[0].x, v[0].y + 14.f, 12, Theme::Red(), true);
        drawText(win_, fonts_.ui(), "AIRFIELD", v[4].x, v[4].y + 14.f, 12, Theme::Moon(), true);
        float u = (float)std::fmod(t * 0.18, 1.0) * 4.f;
        int seg = (int)u > 3 ? 3 : (int)u;
        sf::Vector2f p = v[seg] + (v[seg + 1] - v[seg]) * (u - (float)seg);
        Characters::robber(win_, sf::Vector2f(p.x, p.y + 12.f), 0.5f, t, RobberPose::Walk, 1, save_.outfit());
        drawWrapped(win_, fonts_.regular, "Bob has the loot. Cross the city of districts (vertices) and streets (edges) to the airfield, and learn ten graph algorithms on the way.", 18.f, 188.f, 13, Theme::Text(), 324.f, 2.f);
    } else if (i == 1) {                                                               // moves: a click ripples on a district; the control plates
        sf::Vector2f d(96.f, 98.f);
        for (int k = 0; k < 2; ++k) { sf::CircleShape c(24.f, 20); c.setOrigin(24.f, 24.f); c.setPosition(d); c.setFillColor(sf::Color(0, 0, 0, 0)); c.setOutlineThickness(2.f); float ph = (float)std::fmod(t * 0.9 + k * 0.5, 1.f); c.setScale(0.5f + ph, 0.5f + ph); c.setOutlineColor(sf::Color(255, 220, 90, (sf::Uint8)(220.f * (1.f - ph)))); win_.draw(c); }
        sf::CircleShape c(16.f, 16); c.setOrigin(16.f, 16.f); c.setPosition(d); c.setFillColor(sf::Color(150, 150, 190)); c.setOutlineThickness(3.f); c.setOutlineColor(Theme::Ink()); win_.draw(c);
        sf::ConvexShape cur(3);                                                           // the mouse pointer
        float bounce = 4.f * (float)std::sin(t * 4.0);
        cur.setPoint(0, d + sf::Vector2f(6.f, 4.f + bounce)); cur.setPoint(1, d + sf::Vector2f(6.f, 34.f + bounce)); cur.setPoint(2, d + sf::Vector2f(26.f, 24.f + bounce));
        cur.setFillColor(sf::Color(250, 250, 250)); cur.setOutlineThickness(2.f); cur.setOutlineColor(Theme::Ink()); win_.draw(cur);
        drawWrapped(win_, fonts_.regular, "Click a district or a street to make your move.", 150.f, 66.f, 14, Theme::Text(), 196.f, 3.f);
        const char* names[4] = {"Run", "Step", "Restart", "Hint"};
        const char* what[4] = {"the game plays the next correct moves", "one correct move", "start the mission again", "a reminder of the idea"};
        for (int k = 0; k < 4; ++k) { Ui::plank(win_, fonts_, sf::FloatRect(16.f, 138.f + 26.f * (float)k, 78.f, 22.f), names[k], false, false, 13); drawText(win_, fonts_.regular, what[k], 102.f, 140.f + 26.f * (float)k, 12, Theme::Dim()); }
    } else if (i == 2) {                                                               // colours: the six marks with their symbols and words
        const int marks[6] = {Mark::None, Mark::Current, Mark::Frontier, Mark::Visited, Mark::Accepted, Mark::Rejected};
        for (int k = 0; k < 6; ++k) {
            float x = 20.f + (float)(k % 2) * 170.f, y = 52.f + (float)(k / 2) * 44.f;
            sf::CircleShape c(13.f, 18); c.setOrigin(13.f, 13.f); c.setPosition(x + 14.f, y + 14.f); c.setFillColor(Theme::markColor(marks[k])); c.setOutlineThickness(3.f); c.setOutlineColor(Theme::Ink()); win_.draw(c);
            drawText(win_, fonts_.symbols, Theme::markGlyph(marks[k]), x + 14.f, y + 5.f, 14, Theme::onMark(marks[k]), true);
            drawText(win_, fonts_.ui(), Theme::markWord(marks[k]), x + 36.f, y + 6.f, 16, Theme::Text());
        }
        for (int k = 0; k < 2; ++k) {                                                       // the same two states as roads: a solid accepted road, a broken rejected road
            float x = 20.f + (float)k * 170.f;
            sf::RectangleShape road(sf::Vector2f(130.f, 9.f));
            road.setPosition(x, 196.f);
            road.setFillColor(sf::Color(58, 58, 70));
            road.setOutlineThickness(2.f);
            road.setOutlineColor(Theme::Ink());
            win_.draw(road);
            for (int q = 0; q < 8; ++q) { if (k == 1 && q % 2) continue; sf::RectangleShape d(sf::Vector2f(k == 0 ? 17.f : 10.f, 3.f)); d.setPosition(x + (float)q * 17.f + 2.f, 199.f); d.setFillColor(k == 0 ? Theme::markColor(Mark::Accepted) : Theme::markColor(Mark::Rejected)); win_.draw(d); }
            drawText(win_, fonts_.regular, k == 0 ? "accepted: solid road" : "rejected: broken road", x, 210.f, 12, Theme::Dim());
        }
        drawText(win_, fonts_.regular, "Every state also has a symbol and a line style.", 18.f, 230.f, 12, Theme::Dim());
    } else if (i == 3) {                                                               // heat: the meter fills and the siren blinks
        float fill = (float)(0.5 + 0.5 * std::sin(t * 0.8));
        drawRoundRect(win_, sf::FloatRect(26.f, 62.f, 308.f, 30.f), 10.f, sf::Color(22, 20, 52), Theme::Ink(), 3.f);
        for (int k = 0; k < 20; ++k) { float q = (float)(k + 1) / 20.f; if (q > fill) break; sf::Color c = q < 0.5f ? sf::Color(90, 200, 120) : q < 0.8f ? sf::Color(250, 190, 60) : sf::Color(240, 70, 70); drawRoundRect(win_, sf::FloatRect(30.f + (float)k * 15.2f, 66.f, 13.f, 22.f), 2.f, c, sf::Color::Transparent, 0.f); }
        bool red = fill > 0.8f && std::fmod(t, 0.5) < 0.25;
        sf::CircleShape dome(11.f, 16); dome.setOrigin(11.f, 11.f); dome.setPosition(330.f, 52.f); dome.setFillColor(red ? sf::Color(255, 70, 70) : sf::Color(120, 40, 50)); dome.setOutlineThickness(2.f); dome.setOutlineColor(Theme::Ink()); win_.draw(dome);
        drawWrapped(win_, fonts_.regular, "Every mistake fills the alarm meter, and on route missions so does the travel cost of your route. When it is full, the guards catch you.", 18.f, 108.f, 14, Theme::Text(), 324.f, 3.f);
        drawRoundRect(win_, sf::FloatRect(18.f, 188.f, 324.f, 44.f), 10.f, sf::Color(40, 36, 96), Theme::Gold(), 2.f);
        drawText(win_, fonts_.ui(), "route capacity = ceil(1.5 x best cost) + 2", 180.f, 196.f, 16, Theme::Gold(), true);
        drawText(win_, fonts_.regular, "other missions: a fixed budget", 180.f, 216.f, 11, Theme::Dim(), true);
    } else if (i == 4) {                                                               // stars
        const int n[4] = {3, 2, 1, 0};
        const char* txt[4] = {"optimal and no mistakes", "within 1.25x the cost, one mistake", "done before the heat ran out", "failed: restart any time"};
        for (int k = 0; k < 4; ++k) {
            for (int s = 0; s < 3; ++s) { sf::Vector2f c(34.f + (float)s * 26.f, 66.f + (float)k * 34.f); drawStar(win_, c, 11.f, Theme::Ink()); drawStar(win_, c, 9.f, s < n[k] ? Theme::Gold() : sf::Color(70, 72, 110)); }
            drawText(win_, fonts_.regular, txt[k], 116.f, 58.f + (float)k * 34.f, 13, Theme::Text());
        }
        drawWrapped(win_, fonts_.regular, "Run, Step and cheats cap a mission at 1 star. Missions unlock one after another with at least 1 star.", 18.f, 200.f, 12, Theme::Dim(), 324.f, 2.f);
    } else {                                                                           // keys
        const char* ks[6] = {"Space", "R", "H", "M", "Esc", "F11"};
        const char* what[6] = {"Step", "Restart", "Hint", "Mute", "Back", "Full screen"};
        for (int k = 0; k < 6; ++k) {
            float x = 22.f + (float)(k % 2) * 170.f, y = 58.f + (float)(k / 2) * 52.f;
            bool pressed = (int)(t * 0.8) % 6 == k && std::fmod(t * 0.8, 1.0) < 0.3;
            keycap(win_, fonts_, sf::Vector2f(x, y), k == 0 ? 62.f : k == 5 || k == 4 ? 48.f : 36.f, ks[k], pressed);
            drawText(win_, fonts_.regular, what[k], x + (k == 0 ? 72.f : k == 5 || k == 4 ? 58.f : 46.f), y + 5.f, 14, Theme::Text());
        }
        drawText(win_, fonts_.regular, "The Story plank on the menu replays every scene.", 18.f, 214.f, 12, Theme::Dim());
    }
}

void App::drawInstructions(sf::Vector2f mouse) {
    CityScene::draw(win_, sf::Vector2f((float)kW, (float)kH), 0, time_, RobberPose::Idle, 0.9f, false);
    sf::RectangleShape dim(sf::Vector2f((float)kW, (float)kH));
    dim.setFillColor(sf::Color(6, 4, 24, 170));
    win_.draw(dim);
    drawRole(win_, fonts_, TypeRole::Heading, "HOW TO PLAY", 640.f, 10.f, 44);
    drawText(win_, fonts_.regular, "Six things to know before you run.", 640.f, 68.f, 13, Theme::Dim(), true);
    for (int i = 0; i < 6; ++i) {
        float en = easeOutBack(clamp01((float)((screenAge_ - 0.08 * i) / 0.4)));
        sf::FloatRect r(52.f + (float)(i % 3) * 400.f, 92.f + (float)(i / 3) * 306.f + (1.f - en) * 60.f, 376.f, 282.f);
        bool hot = r.contains(mouse);
        if (hot) { r.left -= 5.f; r.top -= 6.f; r.width += 10.f; r.height += 12.f; drawGlow(win_, r, 12.f, Theme::Gold(), 0.35f); }
        if (en > 0.01f) drawHowPanel(i, r, hot);
    }
    List<Button> bs = buttons();
    for (size_t i = 0; i < bs.size(); ++i) Ui::plank(win_, fonts_, bs[i].rect, bs[i].label, bs[i].contains(mouse), false, 20);
}
