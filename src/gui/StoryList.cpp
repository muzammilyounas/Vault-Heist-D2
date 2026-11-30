#include <cmath>
#include "App.h"
#include "../core/Algo.h"
#include "CityScene.h"
#include "Cartoon.h"
#include "Theme.h"
#include "UiKit.h"
#include "ViewClip.h"

// ---------------------------------------------------------------------------------------------------------------------------------------------
// The story list: every scene of the story as a poster with a small thumbnail of its REAL picture (drawn by ComicArt into a mapped view), grouped like a
// cinema programme.  Clicking a poster plays the scene; the F keys still work.
// ---------------------------------------------------------------------------------------------------------------------------------------------
void App::drawStoryThumb(int id, sf::FloatRect dst) {
    const ComicTiles& tl = comic_.tiles();
    ViewMap map(win_, dst, 1280.f, 604.f);
    sf::FloatRect r(0.f, 0.f, 1280.f, 604.f);
    sf::RectangleShape bg(sf::Vector2f(1280.f, 604.f));
    bg.setFillColor(sf::Color(10, 8, 30));
    win_.draw(bg);
    if (id == 0) ComicArt::flashback(0, win_, r, 3.f, time_, tl, fonts_, true);
    else if (id == 1) ComicArt::intro(0, win_, r, 3.f, time_, tl, fonts_, true);
    else if (id >= 2 && id <= 6) ComicArt::act(id - 1, win_, r, 3.f, time_, tl, fonts_);
    else if (id == 7) ComicArt::finale(0, win_, r, 3.f, time_, tl, fonts_, true);
    else logo_.draw(win_, fonts_, sf::Vector2f(640.f, 330.f), 0.95f, time_);
}

void App::drawStoryList(sf::Vector2f mouse) {
    const float W = (float)kW, H = (float)kH;
    const char* titles[9] = {"PREVIOUSLY...", "THE NEWS", "KNOW THE CITY", "RUN FOR IT", "DIG IN", "PLAN THE HEIST", "BREAK THROUGH", "THE ESCAPE", "THE CREDITS"};
    const char* kinds[9] = {"Flashback  -  3 panels", "Intro  -  5 panels", "Act 1  -  slide", "Act 2  -  slide", "Act 3  -  slide", "Act 4  -  slide", "Act 5  -  slide", "Finale  -  5 panels", "Roll the credits"};
    sf::RectangleShape wall(sf::Vector2f(W, H));                                        // the cinema lobby: a velvet wall with soft stripes
    wall.setFillColor(sf::Color(30, 8, 34));
    win_.draw(wall);
    for (float x = 0.f; x < W; x += 64.f) { sf::RectangleShape st(sf::Vector2f(32.f, H)); st.setPosition(x, 0.f); st.setFillColor(sf::Color(255, 255, 255, 5)); win_.draw(st); }
    for (int side = 0; side < 2; ++side) {                                              // red curtains hang at both edges and sway very slowly
        float sw = 26.f + 4.f * (float)std::sin(time_ * 0.8 + side);
        for (int k = 0; k < 5; ++k) {
            sf::RectangleShape f(sf::Vector2f(sw / 5.f + 1.f, H));
            f.setPosition(side == 0 ? (float)k * sw / 5.f : W - sw + (float)k * sw / 5.f, 0.f);
            f.setFillColor(sf::Color((sf::Uint8)(110 + 18 * (k % 2)), 14, 36));
            win_.draw(f);
        }
    }
    float sign = easeOutBack(clamp01((float)(screenAge_ / 0.5)));                       // the marquee drops in
    float sy = (sign - 1.f) * 90.f;
    drawRoundRect(win_, sf::FloatRect(380.f, 8.f + sy, 520.f, 70.f), 12.f, sf::Color(20, 6, 26), Theme::Gold(), 4.f);
    drawRole(win_, fonts_, TypeRole::Heading, "NOW SHOWING", 640.f, 12.f + sy, 40);
    drawText(win_, fonts_.regular, "Pick a scene to watch it again.  Esc or SKIP leaves a scene.", 640.f, 58.f + sy, 13, Theme::Dim(), true);
    for (int i = 0; i < 26; ++i) {                                                      // bulbs chase around the sign
        float u = (float)i / 26.f, x, y;
        if (u < 0.5f) { x = 380.f + 520.f * (u * 2.f); y = 8.f; } else { x = 900.f - 520.f * ((u - 0.5f) * 2.f); y = 78.f; }
        y += sy;
        bool on = (int)(time_ * 8.0 + i) % 3 == 0;
        sf::CircleShape b(4.f, 10); b.setOrigin(4.f, 4.f); b.setPosition(x, y); b.setFillColor(on ? sf::Color(255, 230, 140) : sf::Color(120, 90, 50)); win_.draw(b);
        if (on) drawGlow(win_, sf::FloatRect(x - 8.f, y - 8.f, 16.f, 16.f), 10.f, sf::Color(255, 220, 120), 0.5f);
    }
    List<Button> bs = buttons();
    for (int i = 0; i < 9; ++i) {
        const Button& b = bs[(size_t)i];
        bool hot = b.contains(mouse) && b.enabled;
        float en = easeOutBack(clamp01((float)((screenAge_ - 0.25 - 0.06 * i) / 0.4)));   // posters fly up one after another
        if (en <= 0.01f) continue;
        sf::FloatRect r = b.rect;
        r.top += (1.f - en) * 60.f;
        if (hot) { r.left -= 5.f; r.top -= 6.f; r.width += 10.f; r.height += 12.f; }
        sf::FloatRect th(r.left + 9.f, r.top + 9.f, r.width - 18.f, r.height - 68.f);
        drawRoundRect(win_, sf::FloatRect(r.left + 5.f, r.top + 8.f, r.width, r.height), 12.f, sf::Color(0, 0, 0, 130), sf::Color::Transparent);
        if (hot) drawGlow(win_, r, 14.f, Theme::Gold(), 0.7f);
        drawRoundRect(win_, r, 12.f, sf::Color(250, 244, 222), hot ? Theme::Gold() : Theme::Ink(), 4.f);
        drawStoryThumb(i, th);
        if (hot) {                                                                      // a light glint sweeps over the picture
            float u = (float)std::fmod(time_ * 0.9, 1.6) - 0.3f;
            float x0 = th.left + th.width * u, w = 46.f;
            float a0 = maxOf(x0, th.left), a1 = minOf(x0 + w, th.left + th.width);
            if (a1 > a0) { sf::RectangleShape g(sf::Vector2f(a1 - a0, th.height)); g.setPosition(a0, th.top); g.setFillColor(sf::Color(255, 255, 255, 46)); win_.draw(g); }
        }
        drawRoundRect(win_, th, 4.f, sf::Color::Transparent, Theme::Ink(), 2.f);
        float by = r.top + r.height - 54.f;
        drawText(win_, fonts_.ui(), titles[i], r.left + 18.f, by, 22, sf::Color(40, 30, 70));
        drawText(win_, fonts_.regular, kinds[i], r.left + 18.f, by + 28.f, 13, sf::Color(130, 100, 120));
        sf::FloatRect pb(r.left + r.width - 74.f, r.top + r.height - 42.f, 58.f, 28.f);   // the PLAY tag
        drawRoundRect(win_, pb, 8.f, hot ? Theme::Gold() : sf::Color(190, 52, 60), Theme::Ink(), 2.f);
        drawText(win_, fonts_.ui(), "PLAY", pb.left + pb.width / 2.f, pb.top + 3.f, 15, hot ? Theme::Ink() : sf::Color(255, 244, 220), true);
        sf::CircleShape tk(15.f, 20);                                                   // a ticket number on the corner
        tk.setOrigin(15.f, 15.f); tk.setPosition(r.left + 6.f, r.top + 6.f);
        tk.setFillColor(Theme::Gold()); tk.setOutlineThickness(3.f); tk.setOutlineColor(Theme::Ink()); win_.draw(tk);
        drawText(win_, fonts_.ui(), std::to_string(i + 1), r.left + 6.f, r.top - 6.f, 17, Theme::Ink(), true);
    }
    Ui::plank(win_, fonts_, bs[9].rect, bs[9].label, bs[9].contains(mouse), false, 18);
}
