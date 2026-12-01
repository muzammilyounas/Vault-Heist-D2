#include "Patrol.h"
#include <cmath>
#include "Theme.h"

namespace {

float pi() { return 3.14159265f; }
sf::Color C(int r, int g, int b, int a = 255) { return sf::Color((sf::Uint8)r, (sf::Uint8)g, (sf::Uint8)b, (sf::Uint8)a); }

void ellipse(sf::RenderTarget& t, sf::Vector2f c, float rx, float ry, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f, float rot = 0.f) {
    if (rx <= 0.f || ry <= 0.f) return;
    sf::CircleShape s(1.f, 28);
    s.setOrigin(1.f, 1.f);
    s.setScale(rx, ry);
    s.setRotation(rot);
    s.setPosition(c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th / (rx < ry ? rx : ry) : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}
void circle(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) { ellipse(t, c, r, r, fill, edge, th); }

void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color col) {
    float dx = b.x - a.x, dy = b.y - a.y, len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.01f) return;
    sf::RectangleShape s(sf::Vector2f(len, w));
    s.setOrigin(0.f, w / 2.f);
    s.setPosition(a);
    s.setRotation(std::atan2(dy, dx) * 180.f / pi());
    s.setFillColor(col);
    t.draw(s);
}
void limb(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color col, sf::Color ink, float ol) {
    line(t, a, b, w + 2.f * ol, ink);
    circle(t, a, w / 2.f + ol, ink);
    circle(t, b, w / 2.f + ol, ink);
    line(t, a, b, w, col);
    circle(t, a, w / 2.f, col);
    circle(t, b, w / 2.f, col);
}
void poly(sf::RenderTarget& t, const sf::Vector2f* p, int n, sf::Color fill, sf::Color edge, float th) {
    sf::ConvexShape s((std::size_t)n);
    for (int i = 0; i < n; ++i) s.setPoint((std::size_t)i, p[i]);
    s.setFillColor(fill);
    s.setOutlineThickness(th);
    s.setOutlineColor(edge);
    t.draw(s);
}
void box(sf::RenderTarget& t, sf::Vector2f c, float w, float h, sf::Color fill, sf::Color edge, float th, float rot = 0.f) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setOrigin(w / 2.f, h / 2.f);
    r.setPosition(c);
    r.setRotation(rot);
    r.setFillColor(fill);
    r.setOutlineThickness(th);
    r.setOutlineColor(edge);
    t.draw(r);
}
// a soft cone of light: bright at the apex, fading to nothing at the far end
void cone(sf::RenderTarget& t, sf::Vector2f apex, sf::Vector2f dir, float length, float spread, sf::Color col) {
    sf::Vector2f n(-dir.y, dir.x);
    sf::Vertex v[3] = {sf::Vertex(apex, col), sf::Vertex(apex + dir * length + n * spread, sf::Color(col.r, col.g, col.b, 0)),
                       sf::Vertex(apex + dir * length - n * spread, sf::Color(col.r, col.g, col.b, 0))};
    t.draw(v, 3, sf::Triangles);
}

} // namespace

void Patrol::draw(sf::RenderTarget& t, int kind, sf::Vector2f feet, float scale, double time, int facing) {
    switch (kind) {
        case Guard: guard(t, feet, scale, time, facing); break;
        case Scientist: scientist(t, feet, scale, time, facing); break;
        case Mummy: mummy(t, feet, scale, time, facing); break;
        case Gangster: gangster(t, feet, scale, time, facing); break;
        case Soldier: soldier(t, feet, scale, time, facing); break;
        case Robot: robot(t, feet, scale, time, facing); break;
        default: cop(t, feet, scale, time, facing); break;
    }
}

// ---- policeman with a torch ---------------------------------------------------------------------------------------------------
void Patrol::cop(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing) {
    const sf::Color ink = Theme::Ink();
    const float u = scale, f = facing < 0 ? -1.f : 1.f, ol = 2.2f * u, T = (float)time;
    auto P = [&](float dx, float dy) { return sf::Vector2f(feet.x + f * dx * u, feet.y + dy * u); };
    float step = std::sin(T * 5.f), bob = 1.4f * u * std::fabs(std::sin(T * 5.f));
    ellipse(t, feet, 22.f * u, 5.f * u, C(0, 0, 0, 80));
    sf::Color uniform = C(50, 78, 158), dark = C(34, 52, 116), skin = C(244, 200, 160);
    // torch beam first (behind the body), pointing ahead and slightly down; it sweeps a little
    sf::Vector2f hand = P(26.f, -36.f - 0.f);
    float sweep = 0.12f * std::sin(T * 1.3f);
    sf::Vector2f dir(f * std::cos(0.18f + sweep), std::sin(0.18f + sweep));
    cone(t, hand, dir, 150.f * u, 34.f * u, C(255, 238, 150, 150));
    for (int s = -1; s <= 1; s += 2) {                                       // legs
        float sw = step * s;
        limb(t, P(s * 6.f, -24.f - bob / u), P(s * 6.f + 7.f * sw, -7.f), 9.f * u, dark, ink, ol);
        ellipse(t, P(s * 6.f + 7.f * sw + 3.f, -3.f), 8.f * u, 4.2f * u, C(30, 28, 34), ink, ol);
    }
    limb(t, P(-12.f, -44.f - bob / u), P(-16.f - 5.f * step, -28.f), 8.f * u, uniform, ink, ol);   // back arm swings
    sf::Vector2f body = P(0.f, -40.f - bob / u);
    sf::FloatRect b(body.x - 15.f * u, body.y - 17.f * u, 30.f * u, 32.f * u);
    sf::RectangleShape torso(sf::Vector2f(b.width, b.height));
    torso.setPosition(b.left, b.top);
    torso.setFillColor(uniform); torso.setOutlineThickness(ol); torso.setOutlineColor(ink);
    t.draw(torso);
    box(t, sf::Vector2f(body.x, body.y + 8.f * u), 30.f * u, 4.f * u, C(30, 26, 32), ink, ol * 0.6f);          // belt
    for (int k = 0; k < 2; ++k) circle(t, sf::Vector2f(body.x, body.y - 6.f * u + 7.f * u * (float)k), 1.8f * u, C(250, 198, 54), ink, ol * 0.4f);
    limb(t, P(10.f, -46.f - bob / u), hand, 8.f * u, uniform, ink, ol);                                          // front arm with the torch
    circle(t, hand, 4.4f * u, skin, ink, ol * 0.8f);
    box(t, hand + sf::Vector2f(f * 4.f * u, 0.f), 11.f * u, 6.f * u, C(70, 70, 78), ink, ol * 0.7f);
    box(t, hand + sf::Vector2f(f * 10.f * u, 0.f), 5.f * u, 8.f * u, C(255, 242, 170), ink, ol * 0.6f);
    // head: big round head, blue cap with a gold star
    sf::Vector2f h = P(1.f, -64.f - bob / u);
    circle(t, h, 15.f * u, skin, ink, ol);
    ellipse(t, sf::Vector2f(h.x + f * 15.f * u, h.y + 3.f * u), 3.f * u, 2.6f * u, C(236, 168, 140), ink, ol * 0.6f);       // nose
    circle(t, sf::Vector2f(h.x + f * 6.f * u, h.y - 1.f * u), 2.2f * u, ink);                                         // eye
    line(t, sf::Vector2f(h.x + f * 2.f * u, h.y - 6.f * u), sf::Vector2f(h.x + f * 10.f * u, h.y - 4.f * u), 2.2f * u, ink);   // brow
    line(t, sf::Vector2f(h.x + f * 4.f * u, h.y + 9.f * u), sf::Vector2f(h.x + f * 11.f * u, h.y + 8.f * u), 1.8f * u, ink);   // mouth
    sf::Vector2f cap[4] = {sf::Vector2f(h.x - 16.f * u, h.y - 4.f * u), sf::Vector2f(h.x - 12.f * u, h.y - 22.f * u),
                           sf::Vector2f(h.x + 12.f * u, h.y - 22.f * u), sf::Vector2f(h.x + 16.f * u, h.y - 4.f * u)};
    poly(t, cap, 4, dark, ink, ol);
    box(t, sf::Vector2f(h.x + f * 12.f * u, h.y - 5.f * u), 20.f * u, 4.f * u, C(24, 24, 30), ink, ol * 0.6f);         // peak
    circle(t, sf::Vector2f(h.x, h.y - 13.f * u), 3.6f * u, C(250, 198, 54), ink, ol * 0.6f);                          // badge
}

// ---- heavy bald security guard (dark uniform, white vest, grumpy) ---------------------------------------------------------------
void Patrol::guard(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing) {
    const sf::Color ink = Theme::Ink();
    const float u = scale, f = facing < 0 ? -1.f : 1.f, ol = 2.4f * u, T = (float)time;
    auto P = [&](float dx, float dy) { return sf::Vector2f(feet.x + f * dx * u, feet.y + dy * u); };
    sf::Color suit = C(66, 70, 82), suitDark = C(44, 48, 58), skin = C(222, 176, 138), vest = C(236, 236, 232);
    float step = std::sin(T * 3.4f), bob = 1.6f * u * std::fabs(std::sin(T * 3.4f));
    ellipse(t, feet, 30.f * u, 6.f * u, C(0, 0, 0, 80));
    for (int s = -1; s <= 1; s += 2) {
        float sw = step * s;
        limb(t, P(s * 9.f, -24.f - bob / u), P(s * 9.f + 6.f * sw, -7.f), 13.f * u, suitDark, ink, ol);
        ellipse(t, P(s * 9.f + 6.f * sw + 3.f, -3.f), 10.f * u, 5.f * u, C(30, 28, 34), ink, ol);
    }
    sf::Vector2f body = P(0.f, -40.f - bob / u);
    ellipse(t, body, 27.f * u, 22.f * u, suit, ink, ol);                                                              // broad body with a belly
    ellipse(t, sf::Vector2f(body.x + f * 2.f * u, body.y + 3.f * u), 14.f * u, 17.f * u, vest);                      // white undershirt
    for (int k = 0; k < 3; ++k) circle(t, sf::Vector2f(body.x + f * 2.f * u, body.y - 8.f * u + 8.f * u * (float)k), 1.6f * u, suitDark);
    box(t, sf::Vector2f(body.x, body.y + 15.f * u), 40.f * u, 5.f * u, C(30, 26, 30), ink, ol * 0.6f);
    limb(t, P(-24.f, -46.f - bob / u), P(-28.f - 5.f * step, -26.f), 11.f * u, suit, ink, ol);                      // swinging fists
    circle(t, P(-28.f - 5.f * step, -23.f), 6.f * u, skin, ink, ol * 0.8f);
    limb(t, P(24.f, -46.f - bob / u), P(27.f + 5.f * step, -26.f), 11.f * u, suit, ink, ol);
    circle(t, P(27.f + 5.f * step, -23.f), 6.f * u, skin, ink, ol * 0.8f);
    sf::Vector2f h = P(0.f, -68.f - bob / u);
    circle(t, sf::Vector2f(h.x - 15.f * u, h.y + 2.f * u), 5.f * u, skin, ink, ol * 0.8f);                           // ears
    circle(t, sf::Vector2f(h.x + 15.f * u, h.y + 2.f * u), 5.f * u, skin, ink, ol * 0.8f);
    circle(t, h, 17.f * u, skin, ink, ol);                                                                            // bald round head
    ellipse(t, sf::Vector2f(h.x - 5.f * u, h.y - 10.f * u), 6.f * u, 3.f * u, C(255, 240, 220, 140));               // shine on the head
    circle(t, sf::Vector2f(h.x + f * 6.f * u, h.y), 2.4f * u, ink);
    circle(t, sf::Vector2f(h.x - f * 3.f * u, h.y), 2.4f * u, ink);
    line(t, sf::Vector2f(h.x + f * 2.f * u, h.y - 6.f * u), sf::Vector2f(h.x + f * 10.f * u, h.y - 3.f * u), 3.f * u, ink);   // thick grumpy brows
    line(t, sf::Vector2f(h.x - f * 7.f * u, h.y - 3.f * u), sf::Vector2f(h.x - f * 0.f * u, h.y - 6.f * u), 3.f * u, ink);
    ellipse(t, sf::Vector2f(h.x + f * 12.f * u, h.y + 4.f * u), 4.f * u, 3.4f * u, C(214, 150, 120), ink, ol * 0.6f);   // big nose
    line(t, sf::Vector2f(h.x - f * 2.f * u, h.y + 11.f * u), sf::Vector2f(h.x + f * 9.f * u, h.y + 10.f * u), 2.2f * u, ink);
}

// ---- army soldier with a rifle ------------------------------------------------------------------------------------------------
void Patrol::soldier(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing) {
    const sf::Color ink = Theme::Ink();
    const float u = scale, f = facing < 0 ? -1.f : 1.f, ol = 2.2f * u, T = (float)time;
    auto P = [&](float dx, float dy) { return sf::Vector2f(feet.x + f * dx * u, feet.y + dy * u); };
    sf::Color olive = C(98, 118, 56), oliveDark = C(66, 82, 38), skin = C(238, 192, 150);
    float step = std::sin(T * 4.2f), bob = 1.2f * u * std::fabs(std::sin(T * 4.2f));
    ellipse(t, feet, 22.f * u, 5.f * u, C(0, 0, 0, 80));
    for (int s = -1; s <= 1; s += 2) {
        float sw = step * s;
        limb(t, P(s * 6.f, -24.f - bob / u), P(s * 6.f + 7.f * sw, -7.f), 10.f * u, oliveDark, ink, ol);
        ellipse(t, P(s * 6.f + 7.f * sw + 3.f, -3.f), 9.f * u, 4.6f * u, C(52, 40, 30), ink, ol);               // boots
    }
    sf::Vector2f body = P(0.f, -40.f - bob / u);
    box(t, body, 32.f * u, 32.f * u, olive, ink, ol);
    for (int k = 0; k < 4; ++k) {                                                                                     // camouflage patches
        float px = ((float)((k * 37) % 5) - 2.f) * 6.f, py = ((float)((k * 53) % 5) - 2.f) * 5.f;
        ellipse(t, sf::Vector2f(body.x + px * u, body.y + py * u), 5.f * u, 3.4f * u, oliveDark);
    }
    box(t, sf::Vector2f(body.x, body.y + 11.f * u), 32.f * u, 5.f * u, C(60, 44, 30), ink, ol * 0.6f);
    // rifle held across the body, barrel forward (bobs a little)
    sf::Vector2f g0 = P(-12.f, -34.f - bob / u), g1 = P(30.f, -40.f - bob / u);
    line(t, g0, g1, 6.f * u + 2.f * ol, ink);
    line(t, g0, g1, 6.f * u, C(58, 58, 66));
    box(t, P(-14.f, -32.f - bob / u), 12.f * u, 8.f * u, C(120, 84, 50), ink, ol * 0.6f);                           // stock
    limb(t, P(6.f, -46.f - bob / u), P(16.f, -38.f - bob / u), 8.f * u, olive, ink, ol);
    circle(t, P(17.f, -38.f - bob / u), 4.2f * u, skin, ink, ol * 0.8f);
    sf::Vector2f h = P(1.f, -64.f - bob / u);
    circle(t, h, 14.f * u, skin, ink, ol);
    circle(t, sf::Vector2f(h.x + f * 6.f * u, h.y), 2.2f * u, ink);
    line(t, sf::Vector2f(h.x + f * 1.f * u, h.y - 6.f * u), sf::Vector2f(h.x + f * 10.f * u, h.y - 3.f * u), 2.6f * u, ink);   // fierce brow
    ellipse(t, sf::Vector2f(h.x + f * 14.f * u, h.y + 3.f * u), 3.f * u, 2.6f * u, C(230, 160, 130), ink, ol * 0.6f);
    line(t, sf::Vector2f(h.x + f * 4.f * u, h.y + 8.f * u), sf::Vector2f(h.x + f * 11.f * u, h.y + 8.f * u), 2.f * u, ink);
    sf::Vector2f hel[10];                                                                                             // round helmet
    for (int i = 0; i < 10; ++i) {
        float a = pi() + pi() * (float)i / 9.f;
        hel[i] = sf::Vector2f(h.x + 17.f * u * std::cos(a), h.y - 2.f * u + 15.f * u * std::sin(a));
    }
    poly(t, hel, 10, olive, ink, ol);
    box(t, sf::Vector2f(h.x, h.y - 2.f * u), 38.f * u, 4.f * u, oliveDark, ink, ol * 0.6f);
}

// ---- scanning patrol robot ----------------------------------------------------------------------------------------------------
void Patrol::robot(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing) {
    const sf::Color ink = Theme::Ink();
    const float u = scale, f = facing < 0 ? -1.f : 1.f, ol = 2.4f * u, T = (float)time;
    auto P = [&](float dx, float dy) { return sf::Vector2f(feet.x + f * dx * u, feet.y + dy * u); };
    sf::Color steel = C(150, 160, 178), steelDark = C(96, 106, 126);
    float shake = 0.8f * u * std::sin(T * 18.f);                                                                      // motor rattle
    ellipse(t, feet, 24.f * u, 5.f * u, C(0, 0, 0, 80));
    // red scanning beam sweeping in front of the head
    float sweep = 0.5f * std::sin(T * 1.6f);
    sf::Vector2f eye = P(6.f, -62.f);
    cone(t, eye, sf::Vector2f(f * std::cos(0.15f + sweep), std::sin(0.15f + sweep)), 130.f * u, 22.f * u, C(255, 60, 50, 120));
    box(t, P(0.f, -12.f + shake / u), 46.f * u, 14.f * u, steelDark, ink, ol);                                       // tread housing
    for (int i = -1; i <= 1; ++i) {
        sf::Vector2f w = P(i * 15.f, -8.f);
        circle(t, w, 7.f * u, C(46, 46, 54), ink, ol);
        for (int k = 0; k < 3; ++k) {
            float a = T * 6.f * f + (float)k * 2.094f;
            line(t, w, sf::Vector2f(w.x + 5.f * u * std::cos(a), w.y + 5.f * u * std::sin(a)), 1.6f * u, C(150, 150, 160));
        }
    }
    box(t, P(0.f, -34.f + shake / u), 36.f * u, 30.f * u, steel, ink, ol);                                           // body
    box(t, P(0.f, -34.f), 22.f * u, 14.f * u, C(40, 52, 70), ink, ol * 0.6f);                                        // chest screen
    for (int k = 0; k < 3; ++k) circle(t, P(-7.f + 7.f * (float)k, -34.f), 2.2f * u, (int)(T * 3.f + k) % 3 == 0 ? C(120, 255, 140) : C(60, 120, 70));
    limb(t, P(-18.f, -40.f), P(-24.f, -26.f + 3.f * std::sin(T * 4.f)), 6.f * u, steelDark, ink, ol);               // arms with claws
    limb(t, P(18.f, -40.f), P(26.f, -28.f - 3.f * std::sin(T * 4.f)), 6.f * u, steelDark, ink, ol);
    box(t, P(0.f, -52.f), 8.f * u, 6.f * u, steelDark, ink, ol * 0.6f);                                              // neck
    sf::Vector2f head = P(0.f, -62.f + shake / u);
    ellipse(t, head, 17.f * u, 13.f * u, steel, ink, ol);                                                            // dome head
    box(t, head, 26.f * u, 11.f * u, C(30, 34, 46), ink, ol * 0.6f);                                                 // visor
    float look = 3.f * std::sin(T * 1.6f) ;
    circle(t, sf::Vector2f(head.x + f * (look + 2.f) * u, head.y), 4.4f * u, (int)(T * 4.f) % 2 == 0 ? C(255, 70, 60) : C(255, 140, 120), ink, ol * 0.4f);  // glowing eye
    line(t, head - sf::Vector2f(0.f, 12.f * u), head - sf::Vector2f(-3.f * u, 24.f * u), 2.f * u, steelDark);       // antenna
    circle(t, head - sf::Vector2f(-3.f * u, 26.f * u), 3.f * u, (int)(T * 2.f) % 2 == 0 ? C(255, 90, 80) : C(110, 40, 40), ink, ol * 0.4f);
}

// ---- mad scientist: wild white hair, green goggles, long white coat --------------------------------------------------------------
void Patrol::scientist(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing) {
    const sf::Color ink = Theme::Ink();
    const float u = scale, f = facing < 0 ? -1.f : 1.f, ol = 2.2f * u, T = (float)time;
    auto P = [&](float dx, float dy) { return sf::Vector2f(feet.x + f * dx * u, feet.y + dy * u); };
    sf::Color coat = C(236, 238, 236), coatDark = C(190, 194, 196), skin = C(236, 214, 196), hair = C(250, 250, 250);
    float step = std::sin(T * 4.f), bob = 1.1f * u * std::fabs(std::sin(T * 4.f));
    ellipse(t, feet, 22.f * u, 5.f * u, C(0, 0, 0, 80));
    for (int s = -1; s <= 1; s += 2) {
        limb(t, P(s * 6.f, -22.f - bob / u), P(s * 6.f + 6.f * step * s, -6.f), 7.f * u, C(70, 74, 90), ink, ol);
        ellipse(t, P(s * 6.f + 6.f * step * s + 3.f, -3.f), 8.f * u, 4.f * u, C(40, 34, 40), ink, ol);
    }
    sf::Vector2f body = P(0.f, -38.f - bob / u);
    sf::Vector2f coatPts[4] = {sf::Vector2f(body.x - 16.f * u, body.y - 18.f * u), sf::Vector2f(body.x + 16.f * u, body.y - 18.f * u),
                               sf::Vector2f(body.x + 21.f * u, body.y + 22.f * u), sf::Vector2f(body.x - 21.f * u, body.y + 22.f * u)};
    poly(t, coatPts, 4, coat, ink, ol);                                                                               // long lab coat
    line(t, sf::Vector2f(body.x, body.y - 16.f * u), sf::Vector2f(body.x, body.y + 22.f * u), 1.8f * u, coatDark);
    for (int k = 0; k < 3; ++k) circle(t, sf::Vector2f(body.x + 4.f * u, body.y - 8.f * u + 9.f * u * (float)k), 1.5f * u, C(70, 70, 76));
    // rubbing hands in front (mad-scientist pose)
    float rub = 2.f * u * std::sin(T * 9.f);
    limb(t, P(-12.f, -46.f - bob / u), P(10.f, -36.f), 7.f * u, coat, ink, ol);
    limb(t, P(10.f, -46.f - bob / u), P(12.f, -36.f), 7.f * u, coat, ink, ol);
    circle(t, sf::Vector2f(P(11.f, -35.f).x + rub, P(11.f, -35.f).y), 4.4f * u, skin, ink, ol * 0.8f);
    sf::Vector2f h = P(0.f, -62.f - bob / u);
    for (int side = -1; side <= 1; side += 2) {                                                                       // wild hair tufts
        ellipse(t, sf::Vector2f(h.x + side * 14.f * u, h.y - 4.f * u), 11.f * u, 13.f * u, hair, ink, ol);
        ellipse(t, sf::Vector2f(h.x + side * 10.f * u, h.y - 17.f * u), 7.f * u, 9.f * u, hair, ink, ol, side * 25.f);
    }
    circle(t, h, 13.f * u, skin, ink, ol);
    ellipse(t, sf::Vector2f(h.x + f * 13.f * u, h.y + 4.f * u), 3.f * u, 2.6f * u, C(226, 176, 156), ink, ol * 0.6f);
    for (int e = 0; e < 2; ++e) {                                                                                     // glowing green goggles
        sf::Vector2f g(h.x + f * (e == 0 ? 7.f : -2.f) * u, h.y - 2.f * u);
        circle(t, g, 5.4f * u, C(120, 255, 130), ink, ol * 0.9f);
        circle(t, g, 1.8f * u, ink);
    }
    line(t, sf::Vector2f(h.x + f * 4.f * u, h.y + 9.f * u), sf::Vector2f(h.x + f * 10.f * u, h.y + 9.f * u), 1.8f * u, ink);
}

// ---- mummy: bandage wraps, glowing eyes, arms stretched out ----------------------------------------------------------------------
void Patrol::mummy(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing) {
    const sf::Color ink = Theme::Ink();
    const float u = scale, f = facing < 0 ? -1.f : 1.f, ol = 2.2f * u, T = (float)time;
    auto P = [&](float dx, float dy) { return sf::Vector2f(feet.x + f * dx * u, feet.y + dy * u); };
    sf::Color wrap = C(226, 214, 176), wrapDark = C(170, 156, 118);
    float step = std::sin(T * 3.f), bob = 1.2f * u * std::fabs(std::sin(T * 3.f));
    ellipse(t, feet, 22.f * u, 5.f * u, C(0, 0, 0, 80));
    for (int s = -1; s <= 1; s += 2) {
        limb(t, P(s * 6.f, -22.f - bob / u), P(s * 6.f + 5.f * step * s, -6.f), 9.f * u, wrap, ink, ol);
        ellipse(t, P(s * 6.f + 5.f * step * s + 3.f, -3.f), 8.f * u, 4.f * u, wrapDark, ink, ol);
    }
    sf::Vector2f body = P(0.f, -38.f - bob / u);
    ellipse(t, body, 17.f * u, 21.f * u, wrap, ink, ol);
    for (int k = -3; k <= 3; ++k) line(t, sf::Vector2f(body.x - 15.f * u, body.y + 6.f * u * (float)k), sf::Vector2f(body.x + 15.f * u, body.y + 6.f * u * (float)k - 3.f * u), 1.6f * u, wrapDark);
    limb(t, P(6.f, -46.f - bob / u), P(30.f, -44.f + 3.f * step), 8.f * u, wrap, ink, ol);                           // arms reach out (zombie walk)
    limb(t, P(-2.f, -48.f - bob / u), P(24.f, -50.f - 3.f * step), 8.f * u, wrap, ink, ol);
    sf::Vector2f h = P(1.f, -62.f - bob / u);
    ellipse(t, h, 14.f * u, 15.f * u, wrap, ink, ol);
    for (int k = -2; k <= 2; ++k) line(t, sf::Vector2f(h.x - 13.f * u, h.y + 5.f * u * (float)k), sf::Vector2f(h.x + 13.f * u, h.y + 5.f * u * (float)k + 2.f * u), 1.8f * u, wrapDark);
    box(t, sf::Vector2f(h.x + f * 3.f * u, h.y - 1.f * u), 20.f * u, 7.f * u, C(30, 24, 22), ink, ol * 0.5f);         // gap between the wraps
    circle(t, sf::Vector2f(h.x + f * 8.f * u, h.y - 1.f * u), 2.4f * u, C(255, 230, 80));
    circle(t, sf::Vector2f(h.x - f * 1.f * u, h.y - 1.f * u), 2.4f * u, C(255, 230, 80));
    sf::Vector2f tail[3] = {P(-14.f, -66.f - bob / u), P(-26.f, -60.f - bob / u + 4.f * step), P(-12.f, -58.f - bob / u)};   // loose bandage flapping
    poly(t, tail, 3, wrap, ink, ol * 0.7f);
}

// ---- gangster boss: fedora, cigar, pinstripe suit ---------------------------------------------------------------------------------
void Patrol::gangster(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing) {
    const sf::Color ink = Theme::Ink();
    const float u = scale, f = facing < 0 ? -1.f : 1.f, ol = 2.2f * u, T = (float)time;
    auto P = [&](float dx, float dy) { return sf::Vector2f(feet.x + f * dx * u, feet.y + dy * u); };
    sf::Color suit = C(56, 54, 66), suitDark = C(38, 36, 46), skin = C(238, 196, 160), hat = C(120, 84, 60);
    float step = std::sin(T * 4.4f), bob = 1.2f * u * std::fabs(std::sin(T * 4.4f));
    ellipse(t, feet, 22.f * u, 5.f * u, C(0, 0, 0, 80));
    for (int s = -1; s <= 1; s += 2) {
        limb(t, P(s * 6.f, -24.f - bob / u), P(s * 6.f + 7.f * step * s, -7.f), 9.f * u, suitDark, ink, ol);
        ellipse(t, P(s * 6.f + 7.f * step * s + 3.f, -3.f), 9.f * u, 4.4f * u, C(24, 22, 26), ink, ol);
    }
    sf::Vector2f body = P(0.f, -40.f - bob / u);
    box(t, body, 32.f * u, 32.f * u, suit, ink, ol);
    for (int k = -2; k <= 2; ++k) line(t, sf::Vector2f(body.x + 6.f * u * (float)k, body.y - 15.f * u), sf::Vector2f(body.x + 6.f * u * (float)k, body.y + 15.f * u), 1.2f * u, C(120, 120, 136, 120));
    sf::Vector2f lap[3] = {P(-3.f, -54.f - bob / u), P(5.f, -54.f - bob / u), P(1.f, -38.f - bob / u)};
    poly(t, lap, 3, C(240, 240, 240), ink, ol * 0.6f);
    box(t, P(1.f, -45.f - bob / u), 4.f * u, 12.f * u, C(180, 40, 40), ink, ol * 0.5f);                              // red tie
    limb(t, P(-14.f, -50.f - bob / u), P(-18.f - 5.f * step, -30.f), 8.f * u, suit, ink, ol);
    limb(t, P(14.f, -50.f - bob / u), P(18.f + 5.f * step, -30.f), 8.f * u, suit, ink, ol);
    sf::Vector2f h = P(1.f, -64.f - bob / u);
    circle(t, h, 14.f * u, skin, ink, ol);
    ellipse(t, sf::Vector2f(h.x + f * 15.f * u, h.y + 3.f * u), 6.f * u, 3.4f * u, C(230, 168, 138), ink, ol * 0.7f);     // long nose
    circle(t, sf::Vector2f(h.x + f * 6.f * u, h.y - 1.f * u), 2.f * u, ink);
    line(t, sf::Vector2f(h.x + f * 1.f * u, h.y - 6.f * u), sf::Vector2f(h.x + f * 10.f * u, h.y - 4.f * u), 2.4f * u, ink);
    line(t, sf::Vector2f(h.x + f * 4.f * u, h.y + 8.f * u), sf::Vector2f(h.x + f * 13.f * u, h.y + 6.f * u), 4.f * u, C(150, 100, 60));    // cigar
    circle(t, sf::Vector2f(h.x + f * 14.f * u, h.y + 6.f * u), 2.f * u, C(255, 120, 40));
    float sm = std::fmod(T * 0.7f, 1.f);                                                                              // drifting smoke
    circle(t, sf::Vector2f(h.x + f * (16.f + 8.f * sm) * u, h.y - (2.f + 20.f * sm) * u), (3.f + 4.f * sm) * u, C(220, 220, 220, (int)(140 * (1.f - sm))));
    ellipse(t, sf::Vector2f(h.x, h.y - 10.f * u), 21.f * u, 4.f * u, hat, ink, ol);                                  // fedora brim and crown
    box(t, sf::Vector2f(h.x, h.y - 17.f * u), 24.f * u, 14.f * u, hat, ink, ol);
    box(t, sf::Vector2f(h.x, h.y - 12.f * u), 24.f * u, 4.f * u, C(40, 30, 28), ink, ol * 0.4f);
}
