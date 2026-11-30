#include "Characters.h"
#include "BobArt.h"
#include <cmath>
#include "../core/Algo.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

float pi() { return 3.14159265f; }

sf::Color C(float r, float g, float b, float a = 255.f) {
    auto cl = [](float v) { return (sf::Uint8)(v < 0.f ? 0.f : v > 255.f ? 255.f : v); };
    return sf::Color(cl(r), cl(g), cl(b), cl(a));
}

void ellipse(sf::RenderTarget& t, sf::Vector2f c, float rx, float ry, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f,
             float rotDeg = 0.f) {
    if (rx <= 0.f || ry <= 0.f) return;
    sf::CircleShape s(1.f, 28);
    s.setOrigin(1.f, 1.f);
    s.setScale(rx, ry);
    s.setRotation(rotDeg);
    s.setPosition(c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th / (rx < ry ? rx : ry) : 0.f);       // the outline scales with the shape
    s.setOutlineColor(edge);
    t.draw(s);
}

void circle(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    ellipse(t, c, r, r, fill, edge, th);
}

void thickLine(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color col) {
    float dx = b.x - a.x, dy = b.y - a.y, len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.01f) return;
    sf::RectangleShape s(sf::Vector2f(len, w));
    s.setOrigin(0.f, w / 2.f);
    s.setPosition(a);
    s.setRotation(std::atan2(dy, dx) * 180.f / pi());
    s.setFillColor(col);
    t.draw(s);
}

// a limb: ink outline first, then the coloured stroke, rounded at both ends
void limb(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color col, sf::Color ink, float outline) {
    thickLine(t, a, b, w + 2.f * outline, ink);
    circle(t, a, w / 2.f + outline, ink);
    circle(t, b, w / 2.f + outline, ink);
    thickLine(t, a, b, w, col);
    circle(t, a, w / 2.f, col);
    circle(t, b, w / 2.f, col);
}

void poly(sf::RenderTarget& t, const sf::Vector2f* p, int n, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::ConvexShape s((std::size_t)n);
    for (int i = 0; i < n; ++i) s.setPoint((std::size_t)i, p[i]);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

sf::Color shade(sf::Color c, float k) {                  // k < 0 darker, k > 0 lighter
    return k >= 0.f ? lighten(c, k) : darken(c, -k);
}

} // namespace

// Bob is drawn by BobArt::walker (the detailed story Bob); scale 1 = about 75 px tall.
void Characters::robber(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int pose, int facing, int outfit) {
    BobArt::walker(t, feet, scale, time, pose, facing, outfit);
}

void Characters::guard(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int pose, int facing) {
    sf::Color ink = Theme::Ink();
    const float u = scale * 0.85f, f = facing < 0 ? -1.f : 1.f, ol = 2.4f * scale, T = (float)time;
    sf::Color uniform(48, 74, 150), uniformDark(34, 52, 112), skin(240, 196, 156), gold(250, 198, 54);
    float tremble = pose == GuardPose::Angry ? 1.1f * u * std::sin(T * 36.f) : 0.f;
    float bob = pose == GuardPose::Stand ? 0.8f * u * std::sin(T * 2.f) : 0.f;
    sf::Vector2f p(feet.x + tremble, feet.y);
    auto P = [&](float dx, float dy) { return sf::Vector2f(p.x + f * dx * u, p.y + dy * u - bob); };
    ellipse(t, sf::Vector2f(feet.x, feet.y), 26.f * u, 6.f * u, C(0, 0, 0, 90));
    // legs and boots
    for (int side = -1; side <= 1; side += 2) {
        limb(t, P(side * 8.f, -28.f), P(side * 8.5f, -9.f), 11.f * u, uniformDark, ink, ol);
        ellipse(t, P(side * 8.5f + 2.f, -4.f), 10.f * u, 5.4f * u, C(34, 30, 36), ink, ol);
    }
    // torso (broad, with a belly), buttons, belt, badge
    {
        float w = 40.f * u, h = 34.f * u;
        sf::Vector2f c = P(0.f, -44.f);
        sf::FloatRect body(c.x - w / 2.f, c.y - h / 2.f, w, h);
        drawRoundRect(t, body, 13.f * u, uniform, ink, ol * 1.1f);
        sf::RectangleShape sh(sf::Vector2f(w * 0.26f, h - 2.f * ol));
        sh.setPosition(f > 0 ? body.left + w * 0.74f - ol : body.left + ol, body.top + ol);
        sh.setFillColor(C(0, 0, 0, 40));
        t.draw(sh);
        for (int k = 0; k < 3; ++k) circle(t, sf::Vector2f(c.x, body.top + (9.f + 8.f * k) * u), 2.2f * u, gold, ink, ol * 0.5f);
        sf::RectangleShape belt(sf::Vector2f(w, 5.f * u));
        belt.setPosition(body.left, body.top + h - 7.f * u);
        belt.setFillColor(C(30, 26, 32));
        belt.setOutlineThickness(ol * 0.7f);
        belt.setOutlineColor(ink);
        t.draw(belt);
        sf::RectangleShape buckle(sf::Vector2f(8.f * u, 6.f * u));
        buckle.setOrigin(4.f * u, 0.f);
        buckle.setPosition(c.x, body.top + h - 7.5f * u);
        buckle.setFillColor(gold);
        buckle.setOutlineThickness(ol * 0.6f);
        buckle.setOutlineColor(ink);
        t.draw(buckle);
    }
    // arms
    if (pose == GuardPose::Angry) {                                                  // arms crossed over the chest
        limb(t, P(-19.f, -52.f), P(12.f, -42.f), 10.f * u, uniform, ink, ol);
        limb(t, P(19.f, -52.f), P(-12.f, -41.f), 10.f * u, shade(uniform, 0.08f), ink, ol);
        circle(t, P(13.f, -42.f), 5.2f * u, skin, ink, ol * 0.8f);
        circle(t, P(-13.f, -41.f), 5.2f * u, skin, ink, ol * 0.8f);
    } else {                                                                        // arms down, baton in the near hand
        sf::Vector2f h = P(25.f, -28.f);
        limb(t, P(19.f, -54.f), h, 10.f * u, uniform, ink, ol);
        limb(t, P(-19.f, -54.f), P(-25.f, -28.f), 10.f * u, uniformDark, ink, ol);
        thickLine(t, sf::Vector2f(h.x, h.y - 2.f * u), sf::Vector2f(h.x + f * 4.f * u, h.y + 24.f * u), 5.f * u + 2.f * ol, ink);
        thickLine(t, sf::Vector2f(h.x, h.y - 2.f * u), sf::Vector2f(h.x + f * 4.f * u, h.y + 24.f * u), 5.f * u, C(96, 64, 44));
        circle(t, h, 5.2f * u, skin, ink, ol * 0.8f);
        circle(t, P(-25.f, -27.f), 5.2f * u, skin, ink, ol * 0.8f);
    }
    // head: big round face, thick moustache, small eyes
    sf::Vector2f hc = P(0.f, -72.f);
    ellipse(t, P(-18.f, -70.f), 4.4f * u, 5.f * u, skin, ink, ol * 0.9f);
    ellipse(t, P(18.f, -70.f), 4.4f * u, 5.f * u, skin, ink, ol * 0.9f);
    ellipse(t, hc, 19.5f * u, 18.f * u, skin, ink, ol * 1.15f);
    ellipse(t, P(-11.f, -64.f), 4.6f * u, 2.8f * u, C(255, 130, 120, 90));
    ellipse(t, P(11.f, -64.f), 4.6f * u, 2.8f * u, C(255, 130, 120, 90));
    bool angry = pose == GuardPose::Angry;
    for (int side = -1; side <= 1; side += 2) {
        sf::Vector2f e = P(side * 8.f, -73.f);
        ellipse(t, e, 4.8f * u, angry ? 4.2f * u : 4.f * u, C(252, 252, 248), ink, ol * 0.6f);
        circle(t, sf::Vector2f(e.x + f * 1.4f * u, e.y + 0.4f * u), 2.1f * u, C(34, 24, 22));
        thickLine(t, sf::Vector2f(e.x - side * 7.f * u, e.y - (angry ? 8.5f : 6.f) * u), sf::Vector2f(e.x + side * 3.f * u, e.y - (angry ? 3.5f : 7.f) * u), 3.2f * u, C(70, 46, 32));   // brows
    }
    ellipse(t, P(1.f, -66.f), 3.2f * u, 2.6f * u, C(228, 160, 126), ink, ol * 0.5f);              // nose
    ellipse(t, P(-4.8f, -63.f), 6.2f * u, 2.5f * u, C(70, 46, 32), ink, ol * 0.6f, 8.f);           // moustache
    ellipse(t, P(4.8f, -63.f), 6.2f * u, 2.5f * u, C(70, 46, 32), ink, ol * 0.6f, -8.f);
    ellipse(t, P(0.f, -56.5f), angry ? 4.2f * u : 3.2f * u, angry ? 2.8f * u : 1.6f * u, C(80, 28, 30), ink, ol * 0.6f);   // mouth
    // police cap with a gold badge
    {
        sf::Vector2f dome[13];
        for (int k = 0; k < 13; ++k) {
            float a = pi() + pi() * k / 12.f;
            dome[k] = sf::Vector2f(hc.x + std::cos(a) * 20.f * u, hc.y - 8.f * u + std::sin(a) * 15.f * u);
        }
        poly(t, dome, 13, uniform, ink, ol * 1.1f);
        sf::FloatRect band(hc.x - 21.f * u, hc.y - 11.f * u, 42.f * u, 8.f * u);
        drawRoundRect(t, band, 3.f * u, uniformDark, ink, ol);
        circle(t, sf::Vector2f(hc.x, hc.y - 21.f * u), 5.2f * u, gold, ink, ol * 0.8f);
        drawStar(t, sf::Vector2f(hc.x, hc.y - 21.f * u), 3.4f * u, ink);
    }
}
