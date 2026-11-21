#include "Characters.h"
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

void Characters::robber(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int pose, int facing, int outfit) {
    sf::Color ink = Theme::Ink();
    sf::Color shirt(246, 246, 246), stripe(34, 30, 38), pants(52, 54, 82), cap(206, 62, 54);
    switch (outfit) {
        case 1: shirt = sf::Color(224, 70, 66); stripe = sf::Color(255, 226, 190); pants = sf::Color(70, 30, 40); cap = sf::Color(160, 30, 40); break;
        case 2: shirt = sf::Color(140, 92, 214); stripe = sf::Color(255, 206, 70); pants = sf::Color(46, 32, 84); cap = sf::Color(96, 54, 160); break;
        case 3: shirt = sf::Color(255, 214, 100); stripe = sf::Color(150, 98, 30); pants = sf::Color(96, 64, 26); cap = sf::Color(255, 182, 36); break;
        default: break;
    }
    const float u = scale * 0.85f;                               // all offsets below are in "u" units
    const float f = facing < 0 ? -1.f : 1.f;
    const float ol = 2.4f * scale;                               // outline thickness
    const float T = (float)time;
    float bob = 0.f, shakeX = 0.f, phase = 0.f;
    if (pose == RobberPose::Walk) { bob = 2.4f * u * std::fabs(std::sin(T * 9.f)); phase = std::sin(T * 9.f); }
    else if (pose == RobberPose::Cheer) bob = 4.f * u * std::fabs(std::sin(T * 5.f));
    else if (pose == RobberPose::Busted) shakeX = 1.3f * u * std::sin(T * 32.f);
    else bob = 0.9f * u * std::sin(T * 2.4f);
    sf::Vector2f p(feet.x + shakeX, feet.y);
    auto P = [&](float dx, float dy) { return sf::Vector2f(p.x + f * dx * u, p.y + dy * u - bob); };     // dx is mirrored with the facing

    // ground shadow
    ellipse(t, sf::Vector2f(feet.x, feet.y), 22.f * u, 5.f * u, C(0, 0, 0, 90));

    // loot sack behind the body (on the far side)
    {
        sf::Vector2f b = P(-17.f, -38.f);
        ellipse(t, b, 12.5f * u, 13.5f * u, C(206, 168, 108), ink, ol);
        ellipse(t, sf::Vector2f(b.x - f * 3.f * u, b.y - 3.f * u), 4.f * u, 6.f * u, C(232, 200, 150, 150));            // highlight
        sf::Vector2f tie[3] = {P(-23.f, -50.f), P(-11.f, -50.f), P(-17.f, -58.f)};
        poly(t, tie, 3, C(190, 150, 94), ink, ol * 0.8f);
        circle(t, P(-17.f, -37.f), 4.6f * u, C(250, 198, 54), ink, ol * 0.6f);                                      // gold coin on the sack
    }
    // far arm (behind the torso)
    sf::Color glove = C(250, 250, 244);
    sf::Vector2f farS = P(-13.f, -44.f), nearS = P(13.f, -44.f);
    if (pose == RobberPose::Cheer) {
        sf::Vector2f h = P(-16.f, -29.f);                                                // hand on the hip
        limb(t, farS, P(-22.f, -36.f), 8.f * u, shirt, ink, ol);
        limb(t, P(-22.f, -36.f), h, 8.f * u, shirt, ink, ol);
        circle(t, h, 5.4f * u, glove, ink, ol * 0.8f);
    } else if (pose == RobberPose::Busted) {
        float j = 1.5f * u * std::sin(T * 28.f);
        sf::Vector2f h = P(-23.f + j * 0.2f, -77.f + j);
        limb(t, farS, P(-24.f, -58.f), 8.f * u, shirt, ink, ol);
        limb(t, P(-24.f, -58.f), h, 8.f * u, shirt, ink, ol);
        circle(t, h, 5.6f * u, glove, ink, ol * 0.8f);
        for (int k = 0; k < 3; ++k) circle(t, sf::Vector2f(h.x + (k - 1) * 4.2f * u, h.y - 5.f * u), 2.2f * u, glove, ink, ol * 0.6f);
    } else {
        float sw = pose == RobberPose::Walk ? phase * 7.f : 0.f;
        sf::Vector2f h = P(-17.f + sw * 0.6f, -29.f - std::fabs(sw) * 0.2f);
        limb(t, farS, h, 8.f * u, shade(shirt, -0.12f), ink, ol);
        circle(t, h, 5.2f * u, glove, ink, ol * 0.8f);
    }
    // legs and shoes
    for (int side = -1; side <= 1; side += 2) {
        float sw = pose == RobberPose::Walk ? phase * 6.5f * side : 0.f;
        float lift = pose == RobberPose::Walk ? maxOf(0.f, (float)(side * phase)) * 3.f : 0.f;
        sf::Vector2f hip = P(side * 6.f, -25.f), ankle = P(side * 6.5f + sw, -8.f - lift);
        limb(t, hip, ankle, 9.f * u, pants, ink, ol);
        sf::Vector2f shoe = P(side * 6.5f + sw + 2.f, -4.f - lift);
        ellipse(t, shoe, 8.6f * u, 4.8f * u, C(78, 52, 40), ink, ol);
        ellipse(t, sf::Vector2f(shoe.x - f * 1.f * u, shoe.y - 2.f * u), 4.5f * u, 1.4f * u, C(160, 120, 96, 170));
    }
    // torso: striped shirt, belt and buckle
    {
        float w = 28.f * u, h = 25.f * u;
        sf::Vector2f c = P(0.f, -36.f);
        sf::FloatRect body(c.x - w / 2.f, c.y - h / 2.f, w, h);
        drawRoundRect(t, body, 9.f * u, shirt, ink, ol);
        for (int k = 0; k < 3; ++k) {                                                          // horizontal stripes
            float y = body.top + (5.5f + 7.5f * k) * u;
            sf::RectangleShape st(sf::Vector2f(w - 2.f * ol - 1.f * u, 3.4f * u));
            st.setPosition(body.left + ol + 0.5f * u, y);
            st.setFillColor(stripe);
            t.draw(st);
        }
        sf::RectangleShape sh(sf::Vector2f(w * 0.28f, h - 2.f * ol));                          // shading on the far side
        sh.setPosition(f > 0 ? body.left + w * 0.72f - ol : body.left + ol, body.top + ol);
        sh.setFillColor(C(0, 0, 0, 36));
        t.draw(sh);
        sf::RectangleShape belt(sf::Vector2f(w, 4.2f * u));
        belt.setPosition(body.left, body.top + h - 5.f * u);
        belt.setFillColor(C(74, 48, 34));
        belt.setOutlineThickness(ol * 0.7f);
        belt.setOutlineColor(ink);
        t.draw(belt);
        sf::RectangleShape buckle(sf::Vector2f(6.f * u, 4.6f * u));
        buckle.setOrigin(3.f * u, 0.f);
        buckle.setPosition(c.x, body.top + h - 5.3f * u);
        buckle.setFillColor(C(250, 198, 54));
        buckle.setOutlineThickness(ol * 0.6f);
        buckle.setOutlineColor(ink);
        t.draw(buckle);
    }
    // near arm (in front of the torso)
    if (pose == RobberPose::Cheer) {
        sf::Vector2f el = P(25.f, -48.f), h = P(27.f, -68.f);
        limb(t, nearS, el, 8.4f * u, shirt, ink, ol);
        limb(t, el, h, 8.4f * u, shirt, ink, ol);
        circle(t, h, 6.4f * u, glove, ink, ol * 0.9f);                                        // fist
        ellipse(t, sf::Vector2f(h.x - f * 1.f * u, h.y - 8.f * u), 2.8f * u, 5.2f * u, glove, ink, ol * 0.8f);   // thumb up
    } else if (pose == RobberPose::Busted) {
        float j = -1.5f * u * std::sin(T * 28.f);
        sf::Vector2f h = P(23.f, -77.f + j);
        limb(t, nearS, P(24.f, -58.f), 8.4f * u, shirt, ink, ol);
        limb(t, P(24.f, -58.f), h, 8.4f * u, shirt, ink, ol);
        circle(t, h, 5.8f * u, glove, ink, ol * 0.8f);
        for (int k = 0; k < 3; ++k) circle(t, sf::Vector2f(h.x + (k - 1) * 4.4f * u, h.y - 5.2f * u), 2.3f * u, glove, ink, ol * 0.6f);
    } else {
        float sw = pose == RobberPose::Walk ? -phase * 7.f : 0.f;
        sf::Vector2f h = P(17.f + sw * 0.6f, -29.f - std::fabs(sw) * 0.2f);
        limb(t, nearS, h, 8.4f * u, shirt, ink, ol);
        circle(t, h, 5.4f * u, glove, ink, ol * 0.8f);
    }

    // head
    sf::Vector2f hc = P(0.f, -62.f);
    sf::Color skin = C(246, 208, 170);
    ellipse(t, P(-17.f, -60.f), 4.2f * u, 4.8f * u, skin, ink, ol * 0.9f);                      // ears
    ellipse(t, P(17.f, -60.f), 4.2f * u, 4.8f * u, skin, ink, ol * 0.9f);
    ellipse(t, hc, 18.f * u, 16.5f * u, skin, ink, ol * 1.15f);
    ellipse(t, P(-6.f, -70.f), 5.f * u, 2.4f * u, C(255, 255, 255, 80), sf::Color::Transparent, 0.f, -20.f);   // forehead shine
    ellipse(t, P(-10.5f, -55.5f), 4.2f * u, 2.6f * u, C(255, 140, 130, 100));                      // blush
    ellipse(t, P(10.5f, -55.5f), 4.2f * u, 2.6f * u, C(255, 140, 130, 100));
    // eye mask (a bandit band with two eye holes)
    {
        sf::Vector2f m[10] = {P(-18.5f, -66.f), P(-12.f, -70.5f), P(0.f, -68.5f), P(12.f, -70.5f), P(18.5f, -66.f),
                              P(17.5f, -59.5f), P(8.f, -56.5f), P(0.f, -58.5f), P(-8.f, -56.5f), P(-17.5f, -59.5f)};
        poly(t, m, 10, C(30, 28, 36), ink, ol * 0.7f);
        bool happy = pose == RobberPose::Cheer, wide = pose == RobberPose::Busted;
        float erx = wide ? 5.2f * u : 4.4f * u, ery = wide ? 5.2f * u : happy ? 2.8f * u : 3.7f * u;
        for (int side = -1; side <= 1; side += 2) {
            sf::Vector2f e = P(side * 7.f, -63.5f);
            ellipse(t, e, erx, ery, C(252, 252, 248), ink, ol * 0.5f);
            circle(t, sf::Vector2f(e.x + f * (wide ? 0.f : 1.6f * u), e.y + (happy ? 0.4f * u : 0.f)), (wide ? 1.9f : 2.1f) * u, C(34, 24, 22));
            circle(t, sf::Vector2f(e.x + f * (wide ? -0.6f : 0.9f) * u, e.y - 1.1f * u), 0.8f * u, C(255, 255, 255));
            if (pose == RobberPose::Idle || pose == RobberPose::Walk) {                           // half-lidded, sly look
                sf::Vector2f lid[3] = {sf::Vector2f(e.x - erx, e.y - ery), sf::Vector2f(e.x + erx, e.y - ery),
                                       sf::Vector2f(e.x + f * erx * (side * f > 0 ? 0.6f : -0.2f), e.y - ery * 0.1f)};
                poly(t, lid, 3, C(30, 28, 36));
            }
        }
        if (wide) {                                                                                // raised worried brows
            thickLine(t, P(-11.f, -75.f), P(-4.f, -77.f), 2.2f * u, C(90, 60, 42));
            thickLine(t, P(11.f, -75.f), P(4.f, -77.f), 2.2f * u, C(90, 60, 42));
        }
    }
    ellipse(t, P(1.5f, -57.f), 2.6f * u, 2.2f * u, C(232, 170, 134), ink, ol * 0.5f);              // nose
    // mouth
    sf::Vector2f mc = P(1.f, -50.f);
    if (pose == RobberPose::Cheer) {                                                                // big open grin with teeth and tongue
        ellipse(t, mc, 6.6f * u, 4.6f * u, C(60, 20, 26), ink, ol * 0.8f);
        ellipse(t, sf::Vector2f(mc.x, mc.y - 2.4f * u), 5.2f * u, 1.7f * u, C(252, 252, 248));
        ellipse(t, sf::Vector2f(mc.x, mc.y + 2.2f * u), 3.6f * u, 1.7f * u, C(232, 96, 112));
    } else if (pose == RobberPose::Busted) {                                                        // shocked "O"
        ellipse(t, sf::Vector2f(mc.x, mc.y + 1.f * u), 3.4f * u, 4.6f * u, C(60, 20, 26), ink, ol * 0.8f);
        ellipse(t, sf::Vector2f(mc.x, mc.y + 3.2f * u), 2.2f * u, 1.5f * u, C(232, 96, 112));
    } else {                                                                                        // smirk, one corner higher
        thickLine(t, sf::Vector2f(mc.x - f * 4.6f * u, mc.y + 1.2f * u), sf::Vector2f(mc.x + f * 1.f * u, mc.y + 2.4f * u), 2.1f * u, ink);
        thickLine(t, sf::Vector2f(mc.x + f * 1.f * u, mc.y + 2.4f * u), sf::Vector2f(mc.x + f * 5.4f * u, mc.y - 0.6f * u), 2.1f * u, ink);
    }
    // striped beanie with a rim and a pom-pom
    {
        sf::Vector2f dome[15];
        for (int k = 0; k < 15; ++k) {
            float a = pi() + pi() * k / 14.f;
            dome[k] = sf::Vector2f(hc.x + std::cos(a) * 18.6f * u, hc.y - 6.f * u + std::sin(a) * 14.6f * u);
        }
        poly(t, dome, 15, cap, ink, ol * 1.1f);
        for (int s2 = 1; s2 <= 3; ++s2) {                                                            // lighter stripes fanning from the top
            float a0 = pi() + pi() * (s2 * 3.5f - 0.6f) / 14.f, a1 = pi() + pi() * (s2 * 3.5f + 0.6f) / 14.f;
            sf::Vector2f q[4] = {sf::Vector2f(hc.x + std::cos(a0) * 18.f * u, hc.y - 6.f * u + std::sin(a0) * 14.2f * u),
                                 sf::Vector2f(hc.x + std::cos(a1) * 18.f * u, hc.y - 6.f * u + std::sin(a1) * 14.2f * u),
                                 sf::Vector2f(hc.x + std::cos(a1) * 11.f * u, hc.y - 6.f * u + std::sin(a1) * 7.5f * u),
                                 sf::Vector2f(hc.x + std::cos(a0) * 11.f * u, hc.y - 6.f * u + std::sin(a0) * 7.5f * u)};
            poly(t, q, 4, shade(cap, 0.28f));
        }
        sf::FloatRect rim(hc.x - 19.8f * u, hc.y - 10.f * u, 39.6f * u, 7.6f * u);
        drawRoundRect(t, rim, 3.6f * u, shade(cap, 0.2f), ink, ol);
        circle(t, sf::Vector2f(hc.x + f * 2.f * u, hc.y - 22.5f * u), 5.6f * u, shade(cap, 0.45f), ink, ol);      // pom-pom
        circle(t, sf::Vector2f(hc.x + f * 0.6f * u, hc.y - 24.f * u), 1.6f * u, C(255, 255, 255, 190));
        ellipse(t, P(-17.f, -66.f), 2.8f * u, 4.2f * u, C(118, 78, 48), ink, ol * 0.6f);            // hair tufts under the rim
        ellipse(t, P(17.f, -66.f), 2.8f * u, 4.2f * u, C(118, 78, 48), ink, ol * 0.6f);
    }
    if (pose == RobberPose::Busted) {                                                                // sweat drops flying off the head
        for (int k = 0; k < 3; ++k) {
            float ph = (float)std::fmod(T * 1.4 + k * 0.33, 1.0);
            sf::Vector2f d(hc.x + f * (k == 1 ? 0.f : (k == 0 ? -26.f : 26.f)) * u, hc.y - 14.f * u + ph * 22.f * u);
            sf::Vector2f dr[3] = {sf::Vector2f(d.x, d.y - 5.f * u), sf::Vector2f(d.x - 2.8f * u, d.y + 1.f * u), sf::Vector2f(d.x + 2.8f * u, d.y + 1.f * u)};
            poly(t, dr, 3, C(120, 196, 255, (float)(220 * (1.f - ph))), ink, ol * 0.5f);
            circle(t, sf::Vector2f(d.x, d.y + 1.f * u), 2.8f * u, C(120, 196, 255, (float)(220 * (1.f - ph))));
        }
    }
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
