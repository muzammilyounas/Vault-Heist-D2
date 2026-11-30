#include "UiKit.h"
#include <cmath>
#include "../core/Algo.h"
#include "Cartoon.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

float pi() { return 3.14159265f; }

sf::Color C(float r, float g, float b, float a = 255.f) {
    auto cl = [](float v) { return (sf::Uint8)(v < 0.f ? 0.f : v > 255.f ? 255.f : v); };
    return sf::Color(cl(r), cl(g), cl(b), cl(a));
}

void circle(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f,
            std::size_t pts = 32) {
    if (r <= 0.f) return;
    sf::CircleShape s(r, pts);
    s.setOrigin(r, r);
    s.setPosition(c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void rect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    if (w <= 0.f || h <= 0.f) return;
    sf::RectangleShape s(sf::Vector2f(w, h));
    s.setPosition(x, y);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void thickLine(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color c) {
    float dx = b.x - a.x, dy = b.y - a.y, len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.01f) return;
    sf::RectangleShape s(sf::Vector2f(len, w));
    s.setOrigin(0.f, w / 2.f);
    s.setPosition(a);
    s.setRotation(std::atan2(dy, dx) * 180.f / pi());
    s.setFillColor(c);
    t.draw(s);
}

void tri(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::ConvexShape s(3);
    s.setPoint(0, a);
    s.setPoint(1, b);
    s.setPoint(2, c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

// polyline arc (degrees, 0 = right, clockwise on screen) drawn as thick segments; ink under, colour over
void arc(sf::RenderTarget& t, sf::Vector2f c, float r, float a0, float a1, float w, sf::Color col, sf::Color ink) {
    int n = 18;
    for (int pass = 0; pass < 2; ++pass)
        for (int k = 0; k < n; ++k) {
            float p0 = (a0 + (a1 - a0) * k / n) * pi() / 180.f, p1 = (a0 + (a1 - a0) * (k + 1) / n) * pi() / 180.f;
            sf::Vector2f u(c.x + r * std::cos(p0), c.y + r * std::sin(p0)), v(c.x + r * std::cos(p1), c.y + r * std::sin(p1));
            if (pass == 0) thickLine(t, u, v, w + 4.f, ink);
            else thickLine(t, u, v, w, col);
        }
}

void glyph(sf::RenderTarget& t, sf::Vector2f c, float r, int icon, double time) {
    sf::Color ink = Theme::Ink(), yellow = C(255, 222, 70);
    switch (icon) {
        case UiIcon::Clock: {
            circle(t, c, r * 0.72f, C(250, 248, 238), ink, 2.f);
            for (int k = 0; k < 12; ++k) {
                float a = k * pi() / 6.f;
                thickLine(t, sf::Vector2f(c.x + std::cos(a) * r * 0.6f, c.y + std::sin(a) * r * 0.6f),
                          sf::Vector2f(c.x + std::cos(a) * r * 0.68f, c.y + std::sin(a) * r * 0.68f), 1.5f, ink);
            }
            thickLine(t, c, sf::Vector2f(c.x, c.y - r * 0.5f), 2.4f, ink);
            thickLine(t, c, sf::Vector2f(c.x + r * 0.3f, c.y + r * 0.1f), 2.4f, ink);
            break;
        }
        case UiIcon::Coin:
            circle(t, c, r * 0.72f, C(250, 196, 50), ink, 2.f);
            circle(t, c, r * 0.46f, C(255, 224, 110), C(200, 140, 20), 1.6f);
            break;
        case UiIcon::Star:
            drawStar(t, c, r * 0.8f, ink);
            drawStar(t, c, r * 0.66f, Theme::Gold());
            break;
        case UiIcon::Lock:
            rect(t, c.x - r * 0.38f, c.y - r * 0.05f, r * 0.76f, r * 0.58f, yellow, ink, 2.f);
            arc(t, sf::Vector2f(c.x, c.y - r * 0.05f), r * 0.26f, 180.f, 360.f, 3.f, C(200, 204, 222), ink);
            break;
        case UiIcon::Play:
            tri(t, sf::Vector2f(c.x - r * 0.28f, c.y - r * 0.5f), sf::Vector2f(c.x - r * 0.28f, c.y + r * 0.5f), sf::Vector2f(c.x + r * 0.5f, c.y), yellow, ink, 2.6f);
            break;
        case UiIcon::Retry: {
            float R = r * 0.42f, a1 = 300.f * pi() / 180.f;
            arc(t, c, R, 40.f, 300.f, r * 0.2f, yellow, ink);
            sf::Vector2f P(c.x + R * std::cos(a1), c.y + R * std::sin(a1)), T(-std::sin(a1), std::cos(a1)), N(std::cos(a1), std::sin(a1));
            float L = r * 0.32f, Wd = r * 0.27f;                       // arrowhead pointing along the clockwise direction
            tri(t, P + T * L, P + N * Wd, P - N * Wd, yellow, ink, 2.f);
            break;
        }
        case UiIcon::Exit:
            rect(t, c.x - r * 0.1f, c.y - r * 0.46f, r * 0.46f, r * 0.92f, sf::Color::Transparent, ink, 3.5f);
            rect(t, c.x - r * 0.1f, c.y - r * 0.46f, r * 0.46f, r * 0.92f, sf::Color::Transparent, yellow, 1.6f);
            thickLine(t, sf::Vector2f(c.x - r * 0.52f, c.y), sf::Vector2f(c.x + r * 0.16f, c.y), 5.f, ink);
            thickLine(t, sf::Vector2f(c.x - r * 0.46f, c.y), sf::Vector2f(c.x + r * 0.1f, c.y), 2.8f, yellow);
            tri(t, sf::Vector2f(c.x - r * 0.58f, c.y), sf::Vector2f(c.x - r * 0.34f, c.y - r * 0.2f), sf::Vector2f(c.x - r * 0.34f, c.y + r * 0.2f), yellow, ink, 1.8f);
            break;
        case UiIcon::Bulb:
            circle(t, sf::Vector2f(c.x, c.y - r * 0.1f), r * 0.44f, yellow, ink, 2.2f);
            rect(t, c.x - r * 0.2f, c.y + r * 0.28f, r * 0.4f, r * 0.24f, C(190, 194, 214), ink, 1.8f);
            for (int k = 0; k < 5; ++k) {                                    // little rays
                float a = (-150.f + k * 30.f) * pi() / 180.f;
                thickLine(t, sf::Vector2f(c.x + std::cos(a) * r * 0.58f, c.y - r * 0.1f + std::sin(a) * r * 0.58f),
                          sf::Vector2f(c.x + std::cos(a) * r * 0.76f, c.y - r * 0.1f + std::sin(a) * r * 0.76f), 2.f, yellow);
            }
            break;
        case UiIcon::Cross:
            thickLine(t, sf::Vector2f(c.x - r * 0.38f, c.y - r * 0.38f), sf::Vector2f(c.x + r * 0.38f, c.y + r * 0.38f), r * 0.34f + 4.f, ink);
            thickLine(t, sf::Vector2f(c.x + r * 0.38f, c.y - r * 0.38f), sf::Vector2f(c.x - r * 0.38f, c.y + r * 0.38f), r * 0.34f + 4.f, ink);
            thickLine(t, sf::Vector2f(c.x - r * 0.38f, c.y - r * 0.38f), sf::Vector2f(c.x + r * 0.38f, c.y + r * 0.38f), r * 0.34f, C(255, 120, 50));
            thickLine(t, sf::Vector2f(c.x + r * 0.38f, c.y - r * 0.38f), sf::Vector2f(c.x - r * 0.38f, c.y + r * 0.38f), r * 0.34f, C(255, 120, 50));
            break;
        case UiIcon::Ghost: {                                                 // white ghost with a wavy hem and two eyes
            for (int pass = 0; pass < 2; ++pass) {
                float grow = pass == 0 ? 2.6f : 0.f;
                sf::Color col = pass == 0 ? ink : C(244, 248, 255);
                circle(t, sf::Vector2f(c.x, c.y - r * 0.12f), r * 0.4f + grow, col);
                rect(t, c.x - r * 0.4f - grow, c.y - r * 0.12f, r * 0.8f + 2.f * grow, r * 0.46f + grow, col);
                for (int k = 0; k < 3; ++k) circle(t, sf::Vector2f(c.x - r * 0.267f + k * r * 0.267f, c.y + r * 0.34f), r * 0.135f + grow, col, sf::Color::Transparent, 0.f, 12);
            }
            circle(t, sf::Vector2f(c.x - r * 0.15f, c.y - r * 0.14f), r * 0.07f, ink, sf::Color::Transparent, 0.f, 10);
            circle(t, sf::Vector2f(c.x + r * 0.15f, c.y - r * 0.14f), r * 0.07f, ink, sf::Color::Transparent, 0.f, 10);
            break;
        }
        case UiIcon::Eye: {                                                   // an almond-shaped eye with a purple iris
            sf::CircleShape eye(1.f, 28);
            eye.setOrigin(1.f, 1.f);
            eye.setScale(r * 0.46f, r * 0.27f);
            eye.setPosition(c);
            eye.setFillColor(C(250, 250, 244));
            eye.setOutlineThickness(2.4f / (r * 0.27f));
            eye.setOutlineColor(ink);
            t.draw(eye);
            circle(t, c, r * 0.2f, C(170, 70, 200), ink, 1.6f, 20);
            circle(t, c, r * 0.09f, ink, sf::Color::Transparent, 0.f, 12);
            circle(t, sf::Vector2f(c.x - r * 0.06f, c.y - r * 0.07f), r * 0.04f, C(255, 255, 255), sf::Color::Transparent, 0.f, 8);
            break;
        }
        case UiIcon::Key: {                                                   // a golden key
            thickLine(t, sf::Vector2f(c.x - r * 0.1f, c.y), sf::Vector2f(c.x + r * 0.5f, c.y), r * 0.2f + 4.f, ink);
            rect(t, c.x + r * 0.34f, c.y, r * 0.1f + 4.f, r * 0.26f, ink);
            thickLine(t, sf::Vector2f(c.x - r * 0.1f, c.y), sf::Vector2f(c.x + r * 0.5f, c.y), r * 0.2f, yellow);
            rect(t, c.x + r * 0.36f, c.y + r * 0.02f, r * 0.1f, r * 0.22f, yellow);
            circle(t, sf::Vector2f(c.x - r * 0.3f, c.y), r * 0.24f, yellow, ink, 2.4f, 20);
            circle(t, sf::Vector2f(c.x - r * 0.3f, c.y), r * 0.09f, ink, sf::Color::Transparent, 0.f, 12);
            break;
        }
        default: {                                                            // siren dome with a sweeping glint
            rect(t, c.x - r * 0.5f, c.y + r * 0.16f, r * 1.0f, r * 0.3f, C(70, 72, 92), ink, 2.f);
            sf::ConvexShape dome(10);
            for (int k = 0; k < 10; ++k) {
                float a = pi() * (k / 9.f);
                dome.setPoint(k, sf::Vector2f(c.x - r * 0.46f * std::cos(a), c.y + r * 0.16f - r * 0.6f * std::sin(a)));
            }
            dome.setFillColor(C(236, 50, 44));
            dome.setOutlineThickness(2.4f);
            dome.setOutlineColor(ink);
            t.draw(dome);
            float g = 0.5f + 0.5f * (float)std::sin(time * 8.0);
            circle(t, sf::Vector2f(c.x - r * 0.18f, c.y - r * 0.18f), r * 0.1f + r * 0.05f * g, C(255, 220, 220, 230), sf::Color::Transparent, 0, 10);
            break;
        }
    }
}

} // namespace

void Ui::badge(sf::RenderTarget& t, sf::Vector2f c, float r, int icon, double time, bool hot) {
    sf::Color ink = Theme::Ink();
    circle(t, sf::Vector2f(c.x + 2.f, c.y + 3.f), r, C(0, 0, 0, 110));                              // soft drop shadow
    circle(t, c, r, hot ? C(250, 250, 240) : C(236, 242, 226), ink, 3.f);                            // white rim
    circle(t, c, r - 4.f, hot ? C(110, 200, 100) : C(78, 168, 84), ink, 2.f);                        // green face
    circle(t, sf::Vector2f(c.x - r * 0.25f, c.y - r * 0.4f), r * 0.28f, C(255, 255, 255, 60));      // shine
    glyph(t, c, r, icon, time);
}

void Ui::plaque(sf::RenderTarget& t, const Fonts& fonts, sf::FloatRect r, const std::string& text, int icon, double time) {
    sf::Color ink = Theme::Ink();
    drawRoundRect(t, sf::FloatRect(r.left + 3.f, r.top + 4.f, r.width, r.height), 10.f, C(0, 0, 0, 110), sf::Color::Transparent);
    drawRoundRect(t, r, 10.f, C(70, 150, 76), ink, 3.f);
    drawRoundRect(t, sf::FloatRect(r.left + 4.f, r.top + 3.f, r.width - 8.f, r.height * 0.3f), 6.f, C(255, 255, 255, 40), sf::Color::Transparent);
    float br = r.height * 0.62f;
    badge(t, sf::Vector2f(r.left + br * 0.7f, r.top + r.height / 2.f), br, icon, time);
    float avail = r.width - br * 1.5f - 10.f;                                   // the room right of the badge
    unsigned size = (unsigned)(r.height * 0.72f);
    while (size > 10 && roleWidth(fonts, TypeRole::Hud, text, size) > avail) --size;   // never clip or overlap the badge
    drawRole(t, fonts, TypeRole::Hud, text, r.left + br * 1.5f + avail / 2.f, r.top + r.height / 2.f - (float)size * 0.66f, size, true);
}

void Ui::burstTitle(sf::RenderTarget& t, const Fonts& fonts, sf::Vector2f c, const std::string& text, unsigned size, sf::Color textColor,
                    sf::Color burstColor, double age, double time) {
    float k = easeOutBack(clamp01((float)(age / 0.45)));
    if (k <= 0.01f) return;
    float w = roleWidth(fonts, TypeRole::Victory, text, size) + 90.f;
    float rad = (w * 0.5f + 20.f) * k;
    // flattened starburst: draw a few spikes scaled horizontally via two spiky layers
    for (int layer = 0; layer < 3; ++layer) {
        float grow = layer == 0 ? 1.12f : layer == 1 ? 1.06f : 1.f;
        sf::Color col = layer == 0 ? C(0, 0, 0, 90) : layer == 1 ? Theme::Ink() : burstColor;
        float off = layer == 0 ? 6.f : 0.f;
        for (int s = 0; s < 18; ++s) {
            float a0 = (s * 20.f + (float)time * 6.f) * pi() / 180.f, aMid = a0 + 0.17f, a1 = a0 + 0.349f;
            float outer = (s % 2 ? 1.0f : 0.78f) * grow, inner = 0.62f * grow;
            sf::ConvexShape kite(3);
            kite.setPoint(0, sf::Vector2f(c.x + off + std::cos(a0) * rad * inner, c.y + off * 0.8f + std::sin(a0) * size * 1.35f * inner * k));
            kite.setPoint(1, sf::Vector2f(c.x + off + std::cos(aMid) * rad * outer, c.y + off * 0.8f + std::sin(aMid) * size * 1.35f * outer * k));
            kite.setPoint(2, sf::Vector2f(c.x + off + std::cos(a1) * rad * inner, c.y + off * 0.8f + std::sin(a1) * size * 1.35f * inner * k));
            kite.setFillColor(col);
            t.draw(kite);
        }
        sf::CircleShape core(1.f, 40);
        core.setOrigin(1.f, 1.f);
        core.setScale(rad * 0.66f * grow, size * 0.9f * grow * k);
        core.setPosition(c.x + off, c.y + off * 0.8f);
        core.setFillColor(col);
        t.draw(core);
    }
    (void)textColor;                                                    // the lettering is the Titan One gold gradient (cached, scaled for the pop-in)
    fonts.type.drawGradient(t, fonts.victory(), text, sf::Vector2f(c.x, c.y - (float)size * 0.04f * k), size, Typography::style(TypeRole::Victory, 1), k);
}

void Ui::roundButton(sf::RenderTarget& t, const Fonts& fonts, sf::Vector2f c, float radius, int icon, const std::string& label, bool hot,
                     double time) {
    sf::Color ink = Theme::Ink();
    float pulse = hot ? 1.06f : 1.f + 0.015f * (float)std::sin(time * 3.0);
    float r = radius * pulse;
    circle(t, sf::Vector2f(c.x + 3.f, c.y + 5.f), r, C(0, 0, 0, 120));
    circle(t, c, r, C(250, 252, 244), ink, 3.5f);
    circle(t, c, r - 5.f, hot ? C(120, 212, 108) : C(74, 164, 80), ink, 2.4f);
    circle(t, sf::Vector2f(c.x - r * 0.25f, c.y - r * 0.42f), r * 0.3f, C(255, 255, 255, 55));
    glyph(t, c, r * 1.05f, icon, time);
    drawRole(t, fonts, TypeRole::Button, label, c.x, c.y + r + 6.f, 18, true);
}

void Ui::padlock(sf::RenderTarget& t, sf::Vector2f c, float s, float open01, bool gray) {
    sf::Color ink = Theme::Ink();
    sf::Color body = gray ? C(126, 126, 140) : C(250, 196, 50), light = gray ? C(168, 168, 182) : C(255, 230, 120);
    float lift = clamp01(open01) * 15.f * s;
    // shackle: two posts plus an arch; it lifts and swings when opened
    sf::Vector2f top(c.x, c.y - 6.f * s - lift);
    rect(t, c.x - 14.f * s - 3.f, c.y - 8.f * s - lift * 0.5f, 6.f * s + 2.f, 12.f * s + lift * 0.5f, ink);
    arc(t, top, 14.f * s, 180.f, 360.f, 6.f * s, gray ? C(188, 190, 204) : C(214, 218, 236), ink);
    if (open01 < 0.5f) rect(t, c.x + 14.f * s - 3.f * s - 1.f, c.y - 8.f * s, 6.f * s + 2.f, 12.f * s, ink);
    drawRoundRect(t, sf::FloatRect(c.x - 24.f * s, c.y - 4.f * s, 48.f * s, 38.f * s), 7.f * s, body, ink, 3.f);
    drawRoundRect(t, sf::FloatRect(c.x - 20.f * s, c.y - 1.f * s, 40.f * s, 8.f * s), 4.f * s, light, sf::Color::Transparent);
    circle(t, sf::Vector2f(c.x, c.y + 12.f * s), 5.f * s, ink, sf::Color::Transparent, 0.f, 16);
    rect(t, c.x - 2.f * s, c.y + 14.f * s, 4.f * s, 10.f * s, ink);
}

void Ui::hintBoard(sf::RenderTarget& t, const Fonts& fonts, sf::FloatRect r, const std::string& text, double time) {
    sf::Color ink = Theme::Ink();
    drawRoundRect(t, sf::FloatRect(r.left + 4.f, r.top + 6.f, r.width, r.height), 14.f, C(0, 0, 0, 120), sf::Color::Transparent);
    drawRoundRect(t, r, 14.f, C(64, 146, 72), ink, 4.f);
    drawRoundRect(t, sf::FloatRect(r.left + 6.f, r.top + 6.f, r.width - 12.f, r.height - 12.f), 10.f, C(76, 164, 84), C(150, 216, 130), 2.f);
    badge(t, sf::Vector2f(r.left + 36.f, r.top + r.height / 2.f), 24.f, UiIcon::Bulb, time);
    drawWrapped(t, fonts.regular, text, r.left + 74.f, r.top + 12.f, 16, C(255, 250, 226), r.width - 92.f, 3.f);
}

void Ui::iris(sf::RenderTarget& t, sf::Vector2f size, float open01) {
    open01 = clamp01(open01);
    if (open01 >= 0.999f) return;
    sf::Color dark(12, 6, 6, 255);
    float diag = std::sqrt(size.x * size.x + size.y * size.y);
    float r = open01 * diag * 0.5f;
    if (r < 2.f) {
        sf::RectangleShape all(size);
        all.setFillColor(dark);
        t.draw(all);
        return;
    }
    sf::CircleShape hole(r, 72);                    // transparent disc; its thick outline covers everything outside it
    hole.setOrigin(r, r);
    hole.setPosition(size.x / 2.f, size.y / 2.f);
    hole.setFillColor(sf::Color::Transparent);
    hole.setOutlineThickness(diag);
    hole.setOutlineColor(dark);
    t.draw(hole);
    sf::CircleShape rim(r, 72);                     // brass ring around the opening, like a vault door
    rim.setOrigin(r, r);
    rim.setPosition(size.x / 2.f, size.y / 2.f);
    rim.setFillColor(sf::Color::Transparent);
    rim.setOutlineThickness(-6.f);
    rim.setOutlineColor(C(250, 196, 50, 220));
    t.draw(rim);
}

void Ui::gemAltar(sf::RenderTarget& t, sf::Vector2f b, float s, double time) {
    sf::Color ink = Theme::Ink();
    // altar: two stone steps and a slab
    rect(t, b.x - 76.f * s, b.y - 26.f * s, 152.f * s, 26.f * s, C(146, 118, 94), ink, 3.f);
    rect(t, b.x - 54.f * s, b.y - 52.f * s, 108.f * s, 26.f * s, C(160, 130, 104), ink, 3.f);
    rect(t, b.x - 44.f * s, b.y - 62.f * s, 88.f * s, 11.f * s, C(190, 160, 128), ink, 3.f);
    for (int k = 1; k < 4; ++k) rect(t, b.x - 76.f * s + k * 38.f * s, b.y - 24.f * s, 2.f, 22.f * s, C(0, 0, 0, 60));
    // the gem bobs gently and pulses
    float bob = 5.f * s * (float)std::sin(time * 2.0);
    sf::Vector2f g(b.x, b.y - 62.f * s - 34.f * s + bob);
    float pulse = 0.75f + 0.25f * (float)std::sin(time * 3.0);
    circle(t, g, 62.f * s * pulse, C(255, 90, 140, 22));
    circle(t, g, 42.f * s * pulse, C(255, 120, 160, 34));
    sf::Vector2f p[6] = {sf::Vector2f(0.f, -32.f), sf::Vector2f(27.f, -12.f), sf::Vector2f(27.f, 12.f),
                         sf::Vector2f(0.f, 32.f), sf::Vector2f(-27.f, 12.f), sf::Vector2f(-27.f, -12.f)};
    sf::ConvexShape gem(6);
    for (int k = 0; k < 6; ++k) gem.setPoint(k, sf::Vector2f(g.x + p[k].x * s, g.y + p[k].y * s));
    gem.setFillColor(C(238, 78, 124));
    gem.setOutlineThickness(3.5f);
    gem.setOutlineColor(ink);
    t.draw(gem);
    tri(t, sf::Vector2f(g.x, g.y - 32.f * s), sf::Vector2f(g.x + 27.f * s, g.y - 12.f * s), sf::Vector2f(g.x - 27.f * s, g.y - 12.f * s), C(255, 150, 186));   // top facet
    tri(t, sf::Vector2f(g.x - 27.f * s, g.y - 12.f * s), sf::Vector2f(g.x + 27.f * s, g.y - 12.f * s), sf::Vector2f(g.x, g.y + 32.f * s), C(214, 56, 104));   // lower facets
    thickLine(t, sf::Vector2f(g.x - 27.f * s, g.y - 12.f * s), sf::Vector2f(g.x + 27.f * s, g.y - 12.f * s), 2.f, ink);
    thickLine(t, sf::Vector2f(g.x, g.y - 12.f * s), sf::Vector2f(g.x, g.y + 32.f * s), 2.f, ink);
    tri(t, sf::Vector2f(g.x - 14.f * s, g.y - 18.f * s), sf::Vector2f(g.x - 4.f * s, g.y - 26.f * s), sf::Vector2f(g.x - 6.f * s, g.y - 14.f * s), C(255, 236, 244));
    float tw = 0.5f + 0.5f * (float)std::sin(time * 4.0);                    // twinkling sparkles
    Cartoon::spiky(t, sf::Vector2f(g.x + 30.f * s, g.y - 28.f * s), (6.f + 7.f * tw) * s, 1.8f * s, 4, C(255, 246, 214), 0.f);
    Cartoon::spiky(t, sf::Vector2f(g.x - 34.f * s, g.y + 18.f * s), (4.f + 6.f * (1.f - tw)) * s, 1.4f * s, 4, C(255, 246, 214), 0.f);
}

void Ui::plank(sf::RenderTarget& w, const Fonts& f, sf::FloatRect r, const std::string& label, bool hot, bool primary, unsigned size, bool enabled) {
    if (!enabled) {                                                          // a dimmed plate: nothing to click
        float rr = r.height / 2.f > 16.f ? 16.f : r.height / 2.f;
        drawRoundRect(w, r, rr, sf::Color(20, 20, 44), sf::Color(90, 84, 110), 2.f);
        drawInkText(w, f.ui(), label, r.left + r.width / 2.f, r.top + r.height / 2.f - (float)size * 0.66f, size, sf::Color(120, 116, 150), 0.f, true);
        return;
    }
    float rad = r.height / 2.f > 16.f ? 16.f : r.height / 2.f;
    drawRoundRect(w, sf::FloatRect(r.left, r.top + 4.f, r.width, r.height), rad, Theme::Ink(), sf::Color::Transparent);
    sf::Color fill = primary ? (hot ? sf::Color(255, 220, 110) : Theme::Gold()) : (hot ? sf::Color(52, 56, 120) : sf::Color(24, 26, 66));
    drawRoundRect(w, r, rad, fill, hot || primary ? sf::Color(255, 226, 140) : sf::Color(200, 160, 60), 3.f);
    drawRoundRect(w, sf::FloatRect(r.left + 8.f, r.top + 4.f, r.width - 16.f, r.height * 0.2f), r.height * 0.1f, sf::Color(255, 255, 255, primary ? 70 : 22), sf::Color::Transparent);
    drawInkText(w, f.ui(), label, r.left + r.width / 2.f, r.top + r.height / 2.f - (float)size * 0.66f, size, primary ? sf::Color(60, 36, 12) : Theme::Text(), primary ? 0.f : 2.f, true);
}

