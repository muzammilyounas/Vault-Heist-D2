#include "Landmarks.h"
#include <cmath>
#include "Theme.h"

namespace {
typedef sf::Vector2f V;
sf::Color ink() { return sf::Color(8, 6, 20); }
sf::Color mixc(sf::Color a, sf::Color b, float k) { return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * k), (sf::Uint8)(a.g + (b.g - a.g) * k), (sf::Uint8)(a.b + (b.b - a.b) * k), (sf::Uint8)(a.a + (b.a - a.a) * k)); }

void rect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color(8, 6, 20), float th = 2.f) {
    sf::RectangleShape r(V(w, h));
    r.setPosition(x, y);
    r.setFillColor(fill);
    r.setOutlineThickness(edge.a ? th : 0.f);
    r.setOutlineColor(edge);
    t.draw(r);
}
// a vertical gradient rectangle
void vgrad(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color top, sf::Color bottom, bool outline = true) {
    sf::VertexArray va(sf::Quads, 4);
    va[0] = sf::Vertex(V(x, y), top); va[1] = sf::Vertex(V(x + w, y), top); va[2] = sf::Vertex(V(x + w, y + h), bottom); va[3] = sf::Vertex(V(x, y + h), bottom);
    t.draw(va);
    if (outline) rect(t, x, y, w, h, sf::Color::Transparent, ink(), 2.f);
}
// a horizontal three-stop gradient: the shading of a round column
void hgrad(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color l, sf::Color m, sf::Color r, bool outline = true) {
    sf::VertexArray va(sf::Quads, 8);
    va[0] = sf::Vertex(V(x, y), l); va[1] = sf::Vertex(V(x + w * 0.42f, y), m); va[2] = sf::Vertex(V(x + w * 0.42f, y + h), m); va[3] = sf::Vertex(V(x, y + h), l);
    va[4] = sf::Vertex(V(x + w * 0.42f, y), m); va[5] = sf::Vertex(V(x + w, y), r); va[6] = sf::Vertex(V(x + w, y + h), r); va[7] = sf::Vertex(V(x + w * 0.42f, y + h), m);
    t.draw(va);
    if (outline) rect(t, x, y, w, h, sf::Color::Transparent, ink(), 2.f);
}
void poly(sf::RenderTarget& t, const V* p, size_t n, sf::Color fill, float edge = 2.f) {
    sf::ConvexShape s(n);
    for (size_t i = 0; i < n; ++i) s.setPoint(i, p[i]);
    s.setFillColor(fill);
    s.setOutlineThickness(edge);
    s.setOutlineColor(ink());
    t.draw(s);
}
void line(sf::RenderTarget& t, V a, V b, float w, sf::Color c) {
    V d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.1f) return;
    sf::RectangleShape r(V(len, w));
    r.setOrigin(0.f, w / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.f / 3.14159265f);
    r.setFillColor(c);
    t.draw(r);
}
void glow(sf::RenderTarget& t, V c, float r, sf::Color col) {
    for (int i = 0; i < 6; ++i) {
        float k = 1.f - (float)i / 6.f;
        sf::CircleShape s(r * k, 28);
        s.setOrigin(r * k, r * k);
        s.setPosition(c);
        s.setFillColor(sf::Color(col.r, col.g, col.b, (sf::Uint8)(col.a * (0.25f + 0.1f * (float)i) / 3.f)));
        t.draw(s);
    }
}
void ellipse(sf::RenderTarget& t, V c, float rx, float ry, sf::Color fill, sf::Color edge = sf::Color(8, 6, 20), float th = 2.f) {
    sf::CircleShape e(1.f, 32);
    e.setOrigin(1.f, 1.f);
    e.setScale(rx, ry);
    e.setPosition(c);
    e.setFillColor(fill);
    e.setOutlineThickness(edge.a ? th / (rx < ry ? rx : ry) : 0.f);
    e.setOutlineColor(edge);
    t.draw(e);
}
// a window: light stone frame, glass (warm light or dark), a cross of mullions, a sill; arch = round top
void window(sf::RenderTarget& t, float x, float y, float w, float h, int seed, bool arch = false) {
    bool lit = hash01(seed) > 0.28f;
    rect(t, x - 3.f, y - 3.f, w + 6.f, h + 6.f, sf::Color(176, 172, 200), ink(), 2.f);
    if (lit) vgrad(t, x, y, w, h, sf::Color(255, 226, 150), sf::Color(238, 168, 88), false); else vgrad(t, x, y, w, h, sf::Color(46, 62, 110), sf::Color(24, 30, 66), false);
    if (arch) { ellipse(t, V(x + w / 2.f, y), w / 2.f + 3.f, w / 2.f + 3.f, sf::Color(176, 172, 200), ink(), 2.f); ellipse(t, V(x + w / 2.f, y), w / 2.f, w / 2.f, lit ? sf::Color(255, 226, 150) : sf::Color(46, 62, 110), sf::Color::Transparent); }
    rect(t, x + w / 2.f - 1.f, y - (arch ? w / 2.f : 0.f), 2.f, h + (arch ? w / 2.f : 0.f), ink(), sf::Color::Transparent);
    rect(t, x, y + h * 0.45f, w, 2.f, ink(), sf::Color::Transparent);
    rect(t, x - 5.f, y + h + 3.f, w + 10.f, 4.f, sf::Color(150, 146, 176), ink(), 1.5f);
}
void brick(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color base, sf::Color joint, int seed) {
    rect(t, x, y, w, h, base, ink(), 2.5f);
    for (float ry = 0.f; ry < h; ry += 8.f) {
        rect(t, x, y + ry, w, 1.f, joint, sf::Color::Transparent);
        float off = (int)(ry / 8.f) % 2 ? 7.f : 0.f;
        for (float rx = off; rx < w; rx += 14.f) {
            rect(t, x + rx, y + ry, 1.f, 8.f, joint, sf::Color::Transparent);
            if (hash01(seed + (int)(rx * 3.f + ry * 7.f)) > 0.82f) rect(t, x + rx + 1.f, y + ry + 1.f, 13.f, 7.f, sf::Color(0, 0, 0, 28), sf::Color::Transparent);       // an odd darker brick
        }
    }
}
}  // namespace

// ================================================================== 1. the national bank ==================================================================
static void bank(sf::RenderTarget& t, const Fonts& f, float cx, float gy) {
    const sf::Color stone(168, 166, 196), stoneL(214, 212, 236), stoneD(112, 110, 144);
    // the side wings with arched windows, behind the temple
    for (int s = -1; s <= 1; s += 2) {
        float x = cx + (s < 0 ? -190.f : 108.f);
        vgrad(t, x, gy - 150.f, 82.f, 150.f, stoneL, stone);
        rect(t, x - 4.f, gy - 156.f, 90.f, 8.f, stoneD, ink(), 2.f);
        for (int r = 0; r < 2; ++r) for (int c = 0; c < 2; ++c) window(t, x + 10.f + (float)c * 36.f, gy - 128.f + (float)r * 58.f, 24.f, 38.f, (int)x + r * 7 + c * 3, true);
    }
    // steps and podium
    for (int i = 0; i < 4; ++i) rect(t, cx - 150.f - (float)i * 8.f, gy - 14.f + (float)i * 3.f - 3.f * (float)(3 - i), 300.f + 16.f * (float)i, 8.f + 2.f * (float)i, mixc(stoneL, stoneD, (float)i * 0.22f), ink(), 2.f);
    rect(t, cx - 144.f, gy - 38.f, 288.f, 24.f, stoneD, ink(), 2.5f);
    // the door's warm light spilling onto the steps
    sf::VertexArray spill(sf::Triangles, 3);
    spill[0] = sf::Vertex(V(cx - 22.f, gy - 70.f), sf::Color(255, 214, 120, 120)); spill[1] = sf::Vertex(V(cx + 22.f, gy - 70.f), sf::Color(255, 214, 120, 120)); spill[2] = sf::Vertex(V(cx, gy + 18.f), sf::Color(255, 214, 120, 0));
    // columns (six) with shaded shafts, bases and capitals
    for (int i = 0; i < 6; ++i) {
        float x = cx - 132.f + (float)i * 50.f;
        hgrad(t, x - 14.f, gy - 190.f, 28.f, 152.f, stoneD, stoneL, stoneD);
        for (int k = 1; k < 4; ++k) rect(t, x - 14.f + (float)k * 7.f, gy - 186.f, 1.f, 144.f, sf::Color(0, 0, 0, 40), sf::Color::Transparent);          // the fluting
        rect(t, x - 18.f, gy - 44.f, 36.f, 8.f, stone, ink(), 2.f);                                                                                      // base
        rect(t, x - 20.f, gy - 200.f, 40.f, 12.f, stoneL, ink(), 2.f);                                                                                   // capital
        rect(t, x - 16.f, gy - 190.f, 32.f, 6.f, stone, ink(), 1.5f);
    }
    // the dark doorway between the middle columns with a bronze door and a lantern each side
    rect(t, cx - 36.f, gy - 150.f, 72.f, 112.f, sf::Color(30, 24, 40), ink(), 3.f);
    vgrad(t, cx - 28.f, gy - 138.f, 56.f, 100.f, sf::Color(150, 110, 60), sf::Color(92, 60, 36));
    rect(t, cx - 1.f, gy - 138.f, 2.f, 100.f, ink(), sf::Color::Transparent);
    ellipse(t, V(cx - 12.f, gy - 86.f), 4.f, 4.f, sf::Color(255, 214, 90), ink(), 1.5f);
    ellipse(t, V(cx + 12.f, gy - 86.f), 4.f, 4.f, sf::Color(255, 214, 90), ink(), 1.5f);
    for (int s = -1; s <= 1; s += 2) { glow(t, V(cx + (float)s * 56.f, gy - 118.f), 26.f, sf::Color(255, 214, 120, 150)); ellipse(t, V(cx + (float)s * 56.f, gy - 118.f), 5.f, 7.f, sf::Color(255, 238, 170), ink(), 1.5f); }
    // entablature: architrave, frieze with the name, cornice with dentils
    rect(t, cx - 160.f, gy - 226.f, 320.f, 26.f, stone, ink(), 2.5f);
    drawText(t, f.victory(), "NATIONAL VAULT BANK", cx, gy - 222.f, 15, sf::Color(250, 224, 140), true);
    rect(t, cx - 168.f, gy - 240.f, 336.f, 14.f, stoneL, ink(), 2.5f);
    for (int i = 0; i < 28; ++i) rect(t, cx - 164.f + (float)i * 12.f, gy - 226.f - 6.f, 5.f, 6.f, stoneD, sf::Color::Transparent);                     // dentils
    // the pediment with a round relief (a vault wheel)
    V ped[3] = {V(cx - 168.f, gy - 240.f), V(cx + 168.f, gy - 240.f), V(cx, gy - 306.f)};
    poly(t, ped, 3, stone, 3.f);
    V ped2[3] = {V(cx - 150.f, gy - 244.f), V(cx + 150.f, gy - 244.f), V(cx, gy - 296.f)};
    poly(t, ped2, 3, mixc(stone, stoneD, 0.45f), 1.5f);
    ellipse(t, V(cx, gy - 266.f), 22.f, 22.f, stoneL, ink(), 2.5f);
    ellipse(t, V(cx, gy - 266.f), 14.f, 14.f, stoneD, ink(), 2.f);
    for (int i = 0; i < 4; ++i) line(t, V(cx, gy - 266.f), V(cx + 14.f * std::cos((float)i * 0.785f), gy - 266.f + 14.f * std::sin((float)i * 0.785f)), 2.f, ink());
    ellipse(t, V(cx, gy - 266.f), 4.f, 4.f, sf::Color(250, 214, 90), ink(), 1.5f);
    rect(t, cx - 6.f, gy - 316.f, 12.f, 10.f, stoneL, ink(), 2.f);                                                                                       // the acroterion on top
}

// ================================================================== 2. the police station ==================================================================
static void police(sf::RenderTarget& t, const Fonts& f, float cx, float gy) {
    const sf::Color brickC(142, 84, 90), brickJ(100, 56, 66), trim(206, 204, 226);
    brick(t, cx - 150.f, gy - 190.f, 300.f, 190.f, brickC, brickJ, 11);
    // roof line, cornice and rooftop gear
    rect(t, cx - 158.f, gy - 204.f, 316.f, 16.f, trim, ink(), 2.5f);
    for (int i = 0; i < 20; ++i) rect(t, cx - 154.f + (float)i * 16.f, gy - 190.f, 8.f, 6.f, sf::Color(120, 118, 150), sf::Color::Transparent);
    line(t, V(cx - 120.f, gy - 204.f), V(cx - 120.f, gy - 262.f), 3.f, sf::Color(130, 130, 160));
    line(t, V(cx - 132.f, gy - 244.f), V(cx - 108.f, gy - 244.f), 2.f, sf::Color(130, 130, 160));
    line(t, V(cx - 128.f, gy - 226.f), V(cx - 112.f, gy - 226.f), 2.f, sf::Color(130, 130, 160));
    rect(t, cx + 96.f, gy - 232.f, 34.f, 28.f, sf::Color(96, 98, 128), ink(), 2.f);                                                                     // an air-conditioning block
    // windows with bars, two rows, a gap in the middle for the entrance
    for (int r = 0; r < 2; ++r) for (int c = 0; c < 6; ++c) {
        if (c == 2 || c == 3) { if (r == 1) continue; }
        float x = cx - 134.f + (float)c * 46.f, y = gy - 176.f + (float)r * 66.f;
        window(t, x, y, 26.f, 38.f, 40 + r * 9 + c);
        for (int b = 0; b < 4; ++b) rect(t, x + 3.f + (float)b * 6.f, y, 1.5f, 38.f, sf::Color(20, 18, 40), sf::Color::Transparent);                    // the bars
    }
    // the entrance: a concrete canopy on two posts, glass doors, a blue lamp each side, the sign band
    rect(t, cx - 52.f, gy - 114.f, 104.f, 12.f, sf::Color(188, 186, 214), ink(), 2.5f);
    for (int s = -1; s <= 1; s += 2) rect(t, cx + (float)s * 46.f - 4.f, gy - 102.f, 8.f, 102.f, sf::Color(170, 168, 198), ink(), 2.f);
    vgrad(t, cx - 40.f, gy - 100.f, 80.f, 100.f, sf::Color(255, 232, 170), sf::Color(238, 180, 100));
    rect(t, cx - 1.f, gy - 100.f, 2.f, 100.f, ink(), sf::Color::Transparent);
    for (int s = -1; s <= 1; s += 2) { glow(t, V(cx + (float)s * 66.f, gy - 84.f), 30.f, sf::Color(80, 150, 255, 190)); ellipse(t, V(cx + (float)s * 66.f, gy - 84.f), 9.f, 9.f, sf::Color(120, 190, 255), ink(), 2.f); }
    rect(t, cx - 70.f, gy - 140.f, 140.f, 22.f, sf::Color(34, 62, 150), sf::Color(240, 240, 250), 2.5f);
    drawText(t, f.victory(), "POLICE", cx, gy - 140.f, 19, sf::Color(250, 250, 255), true);
    // the siren bar on the roof (red and blue, with glow) and a flag
    rect(t, cx - 24.f, gy - 220.f, 48.f, 14.f, sf::Color(40, 44, 80), ink(), 2.f);
    glow(t, V(cx - 12.f, gy - 214.f), 40.f, sf::Color(255, 70, 70, 200)); glow(t, V(cx + 12.f, gy - 214.f), 40.f, sf::Color(70, 140, 255, 200));
    rect(t, cx - 22.f, gy - 224.f, 20.f, 10.f, sf::Color(240, 60, 60), ink(), 1.5f); rect(t, cx + 2.f, gy - 224.f, 20.f, 10.f, sf::Color(70, 130, 255), ink(), 1.5f);
    line(t, V(cx + 130.f, gy - 204.f), V(cx + 130.f, gy - 270.f), 3.f, sf::Color(190, 190, 210));
    rect(t, cx + 132.f, gy - 268.f, 34.f, 22.f, sf::Color(40, 70, 170), ink(), 1.5f);
    // two police cars parked in front, side view
    for (int k = 0; k < 2; ++k) {
        float x = cx - 190.f + (float)k * 320.f, y = gy + 2.f;
        rect(t, x, y - 26.f, 92.f, 22.f, sf::Color(238, 240, 250), ink(), 2.5f);
        rect(t, x, y - 16.f, 92.f, 7.f, sf::Color(40, 70, 170), sf::Color::Transparent);
        V cab[4] = {V(x + 18.f, y - 26.f), V(x + 30.f, y - 44.f), V(x + 66.f, y - 44.f), V(x + 78.f, y - 26.f)};
        poly(t, cab, 4, sf::Color(196, 208, 236), 2.f);
        rect(t, x + 40.f, y - 52.f, 12.f, 6.f, sf::Color(240, 60, 60), ink(), 1.5f); rect(t, x + 52.f, y - 52.f, 12.f, 6.f, sf::Color(80, 140, 255), ink(), 1.5f);
        for (int w = 0; w < 2; ++w) { ellipse(t, V(x + 20.f + (float)w * 52.f, y - 2.f), 11.f, 11.f, sf::Color(26, 24, 40), ink(), 2.f); ellipse(t, V(x + 20.f + (float)w * 52.f, y - 2.f), 4.f, 4.f, sf::Color(170, 176, 196), sf::Color::Transparent); }
        glow(t, V(x + 52.f, y - 50.f), 26.f, (k == 0) ? sf::Color(255, 70, 70, 170) : sf::Color(70, 140, 255, 170));
    }
}

// ================================================================== 3. bridge and tunnel ==================================================================
static void tunnel(sf::RenderTarget& t, const Fonts& f, float cx, float gy) {
    (void)f;
    // the hillside the tunnel is cut into: layered rock with grass on top
    V hill[7] = {V(cx - 170.f, gy), V(cx - 160.f, gy - 80.f), V(cx - 100.f, gy - 150.f), V(cx, gy - 176.f), V(cx + 100.f, gy - 150.f), V(cx + 160.f, gy - 80.f), V(cx + 170.f, gy)};
    poly(t, hill, 7, sf::Color(66, 70, 100), 3.f);
    for (int i = 0; i < 34; ++i) {                                                                                                                      // rock strata and boulders
        float x = cx - 150.f + hash01(i * 3 + 5) * 300.f, y = gy - 150.f + hash01(i * 7 + 2) * 140.f;
        if (std::fabs(x - cx) < 70.f && y > gy - 110.f) continue;
        ellipse(t, V(x, y), 10.f + 16.f * hash01(i), 5.f + 7.f * hash01(i + 40), sf::Color(80 + (int)(30 * hash01(i)), 84 + (int)(26 * hash01(i)), 116), sf::Color(30, 30, 56), 1.5f);
    }
    for (int i = 0; i < 20; ++i) rect(t, cx - 110.f + hash01(i + 90) * 220.f, gy - 172.f + hash01(i + 70) * 20.f, 14.f, 6.f, sf::Color(60, 120, 90), sf::Color::Transparent);          // tufts of grass
    // the portal: brick voussoirs round a black arch with a light far inside
    float pr = 64.f;
    ellipse(t, V(cx, gy - 76.f), pr + 16.f, pr + 16.f, sf::Color(130, 128, 160), ink(), 3.f);
    for (int i = 0; i < 18; ++i) {
        float a = 3.14159265f + (float)i / 17.f * 3.14159265f;
        line(t, V(cx + std::cos(a) * (pr + 1.f), gy - 76.f + std::sin(a) * (pr + 1.f)), V(cx + std::cos(a) * (pr + 16.f), gy - 76.f + std::sin(a) * (pr + 16.f)), 2.f, ink());
    }
    ellipse(t, V(cx, gy - 76.f), pr, pr, sf::Color(8, 8, 22), ink(), 2.f);
    rect(t, cx - pr, gy - 76.f, pr * 2.f, 76.f, sf::Color(8, 8, 22), sf::Color::Transparent);
    glow(t, V(cx, gy - 66.f), 34.f, sf::Color(255, 214, 120, 200));                                                                                     // the light at the far end
    ellipse(t, V(cx, gy - 66.f), 7.f, 9.f, sf::Color(255, 244, 190), sf::Color::Transparent);
    for (int s = -1; s <= 1; s += 2) { glow(t, V(cx + (float)s * 46.f, gy - 108.f), 20.f, sf::Color(255, 200, 100, 160)); ellipse(t, V(cx + (float)s * 46.f, gy - 108.f), 4.f, 4.f, sf::Color(255, 236, 170), ink(), 1.5f); }
    // retaining walls with a hazard-striped barrier
    rect(t, cx - 150.f, gy - 22.f, 300.f, 22.f, sf::Color(120, 120, 150), ink(), 2.5f);
    for (int i = 0; i < 14; ++i) { V st[4] = {V(cx - 150.f + (float)i * 22.f, gy - 22.f), V(cx - 138.f + (float)i * 22.f, gy - 22.f), V(cx - 146.f + (float)i * 22.f, gy), V(cx - 158.f + (float)i * 22.f, gy)}; if (i > 0 && i < 14) poly(t, st, 4, (i % 2) ? sf::Color(250, 206, 50) : sf::Color(30, 28, 50), 0.f); }
    // the road bridge across the hill with railings and lamp posts
    rect(t, cx - 176.f, gy - 150.f, 352.f, 14.f, sf::Color(150, 148, 178), ink(), 2.5f);
    for (int i = 0; i < 4; ++i) { rect(t, cx - 160.f + (float)i * 100.f, gy - 136.f, 14.f, 36.f, sf::Color(124, 122, 154), ink(), 2.f); }
    for (int i = 0; i < 18; ++i) rect(t, cx - 172.f + (float)i * 20.f, gy - 174.f, 3.f, 24.f, sf::Color(40, 40, 70), sf::Color::Transparent);
    line(t, V(cx - 172.f, gy - 172.f), V(cx + 172.f, gy - 172.f), 3.f, sf::Color(40, 40, 70));
    for (int s = -1; s <= 1; s += 2) { rect(t, cx + (float)s * 120.f - 2.f, gy - 214.f, 4.f, 42.f, sf::Color(40, 40, 70), sf::Color::Transparent); glow(t, V(cx + (float)s * 120.f, gy - 216.f), 30.f, sf::Color(255, 232, 150, 170)); ellipse(t, V(cx + (float)s * 120.f, gy - 216.f), 6.f, 4.f, sf::Color(255, 244, 190), ink(), 1.5f); }
    // the TUNNEL sign
    rect(t, cx - 40.f, gy - 164.f - 4.f, 80.f, 18.f, sf::Color(40, 110, 70), sf::Color(240, 240, 250), 2.f);
    rect(t, cx - 40.f, gy - 164.f - 4.f, 80.f, 18.f, sf::Color::Transparent, sf::Color(240, 240, 250), 2.f);
}

// ================================================================== 4. the building site ==================================================================
static void site(sf::RenderTarget& t, const Fonts& f, float cx, float gy) {
    (void)f;
    const sf::Color conc(150, 152, 176), concD(104, 106, 134), steel(250, 176, 50);
    // the building skeleton: five floors, columns, a glazed facade on the lower floors
    for (int fl = 0; fl < 5; ++fl) {
        float y = gy - 30.f - (float)fl * 38.f;
        rect(t, cx - 130.f, y - 6.f, 190.f, 8.f, conc, ink(), 2.f);                                                                                     // the floor slab
        if (fl < 3) for (int c = 0; c < 5; ++c) vgrad(t, cx - 124.f + (float)c * 36.f, y - 34.f, 32.f, 28.f, sf::Color(120, 170, 220, 230), sf::Color(60, 100, 160, 230), true);    // glass
    }
    for (int c = 0; c < 6; ++c) { float x = cx - 130.f + (float)c * 36.f; rect(t, x - 3.f, gy - 220.f, 8.f, 220.f, concD, ink(), 2.f); }              // the columns
    for (int c = 0; c < 6; ++c) { float x = cx - 130.f + (float)c * 36.f; for (int k = 0; k < 3; ++k) line(t, V(x, gy - 224.f), V(x - 4.f + 4.f * (float)k, gy - 244.f), 1.5f, sf::Color(170, 120, 80)); }   // rebar sticking out of the top
    // scaffolding on the right side
    for (int fl = 0; fl < 6; ++fl) rect(t, cx + 64.f, gy - 14.f - (float)fl * 34.f, 56.f, 4.f, sf::Color(170, 130, 70), ink(), 1.5f);
    for (int c = 0; c < 3; ++c) rect(t, cx + 64.f + (float)c * 26.f, gy - 214.f, 4.f, 214.f, sf::Color(190, 190, 210), ink(), 1.5f);
    for (int fl = 0; fl < 5; ++fl) { line(t, V(cx + 66.f, gy - 14.f - (float)fl * 34.f), V(cx + 118.f, gy - 48.f - (float)fl * 34.f), 2.f, sf::Color(190, 190, 210)); }
    // lit work lamps
    for (int i = 0; i < 3; ++i) { V lp(cx - 100.f + (float)i * 70.f, gy - 66.f - (float)i * 38.f); glow(t, lp, 30.f, sf::Color(255, 224, 150, 160)); ellipse(t, lp, 5.f, 5.f, sf::Color(255, 244, 190), ink(), 1.5f); }
    // the tower crane: a lattice mast, a jib with a trolley, the counter-jib and weights, a cable and a steel beam
    float mx = cx + 150.f;
    for (int i = 0; i < 12; ++i) {
        float y0 = gy - (float)i * 24.f, y1 = y0 - 24.f;
        line(t, V(mx - 9.f, y0), V(mx - 9.f, y1), 3.f, steel); line(t, V(mx + 9.f, y0), V(mx + 9.f, y1), 3.f, steel);
        line(t, V(mx - 9.f, y0), V(mx + 9.f, y1), 2.f, sf::Color(220, 150, 40)); line(t, V(mx + 9.f, y0), V(mx - 9.f, y1), 2.f, sf::Color(220, 150, 40));
    }
    float top = gy - 288.f;
    rect(t, mx - 14.f, top - 10.f, 28.f, 18.f, sf::Color(230, 150, 40), ink(), 2.f);                                                                       // the cab
    rect(t, mx - 9.f, top - 6.f, 12.f, 9.f, sf::Color(255, 226, 150), ink(), 1.f);
    line(t, V(mx - 128.f, top), V(mx + 60.f, top), 7.f, steel);                                                                                           // the jib (left, over the building) and counter-jib
    for (int i = 0; i < 12; ++i) { float x = mx - 128.f + (float)i * 14.f; line(t, V(x, top + 4.f), V(x + 7.f, top - 8.f), 2.f, sf::Color(220, 150, 40)); line(t, V(x + 7.f, top - 8.f), V(x + 14.f, top + 4.f), 2.f, sf::Color(220, 150, 40)); }
    rect(t, mx + 24.f, top + 4.f, 30.f, 22.f, sf::Color(120, 124, 150), ink(), 2.f);                                                                       // counterweights
    line(t, V(mx, top - 10.f), V(mx - 120.f, top), 1.5f, sf::Color(220, 220, 240));                                                                       // the stay cables
    line(t, V(mx, top - 10.f), V(mx + 54.f, top), 1.5f, sf::Color(220, 220, 240));
    line(t, V(mx - 76.f, top + 3.f), V(mx - 76.f, top + 96.f), 1.5f, sf::Color(240, 240, 250));                                                           // the hook cable and a steel beam on it
    rect(t, mx - 102.f, top + 96.f, 52.f, 8.f, sf::Color(150, 156, 182), ink(), 2.f);
    glow(t, V(mx - 128.f, top - 2.f), 26.f, sf::Color(255, 70, 60, 200)); ellipse(t, V(mx - 128.f, top - 2.f), 4.f, 4.f, sf::Color(255, 110, 100), ink(), 1.f);   // the red warning light
    // the hoarding fence with a hazard sign
    rect(t, cx - 150.f, gy - 22.f, 224.f, 22.f, sf::Color(120, 100, 76), ink(), 2.f);
    for (int i = 0; i < 10; ++i) rect(t, cx - 146.f + (float)i * 22.f, gy - 20.f, 2.f, 18.f, sf::Color(80, 64, 50), sf::Color::Transparent);
    V tri[3] = {V(cx - 40.f, gy - 20.f), V(cx - 20.f, gy - 20.f), V(cx - 30.f, gy - 38.f)};
    poly(t, tri, 3, sf::Color(250, 206, 50), 1.5f);
    // a small excavator
    rect(t, cx - 180.f, gy - 24.f, 40.f, 16.f, sf::Color(250, 176, 50), ink(), 2.f);
    line(t, V(cx - 150.f, gy - 22.f), V(cx - 130.f, gy - 54.f), 5.f, sf::Color(250, 176, 50)); line(t, V(cx - 130.f, gy - 54.f), V(cx - 112.f, gy - 36.f), 4.f, sf::Color(250, 176, 50));
    rect(t, cx - 184.f, gy - 8.f, 46.f, 8.f, sf::Color(40, 40, 60), ink(), 1.5f);
}

// ================================================================== 5. the airfield ==================================================================
static void airfield(sf::RenderTarget& t, const Fonts& f, float cx, float gy) {
    // the rising sun behind everything
    ellipse(t, V(cx + 90.f, gy - 6.f), 90.f, 90.f, sf::Color(255, 222, 150));
    glow(t, V(cx + 90.f, gy - 20.f), 130.f, sf::Color(255, 190, 110, 150));
    // the terminal: a low building with a glazed front and a flat roof
    rect(t, cx - 40.f, gy - 70.f, 200.f, 70.f, sf::Color(150, 152, 180), ink(), 2.5f);
    vgrad(t, cx - 32.f, gy - 58.f, 184.f, 36.f, sf::Color(150, 200, 240, 240), sf::Color(80, 120, 190, 240));
    for (int i = 1; i < 9; ++i) rect(t, cx - 32.f + (float)i * 20.f, gy - 58.f, 1.5f, 36.f, ink(), sf::Color::Transparent);
    rect(t, cx - 46.f, gy - 78.f, 212.f, 10.f, sf::Color(190, 192, 216), ink(), 2.f);
    // the control tower: concrete shaft, a wider glazed cab with amber light, a radar dish and a beacon
    float tx = cx - 100.f;
    hgrad(t, tx - 16.f, gy - 216.f, 32.f, 216.f, sf::Color(112, 114, 144), sf::Color(176, 178, 206), sf::Color(104, 106, 136));
    for (int i = 0; i < 8; ++i) rect(t, tx - 16.f, gy - 190.f + (float)i * 24.f, 32.f, 2.f, sf::Color(0, 0, 0, 50), sf::Color::Transparent);
    V cab[4] = {V(tx - 40.f, gy - 252.f), V(tx + 40.f, gy - 252.f), V(tx + 28.f, gy - 216.f), V(tx - 28.f, gy - 216.f)};
    poly(t, cab, 4, sf::Color(110, 130, 180), 2.5f);
    vgrad(t, tx - 34.f, gy - 248.f, 68.f, 26.f, sf::Color(255, 226, 150), sf::Color(250, 180, 90));
    for (int i = 1; i < 4; ++i) rect(t, tx - 34.f + (float)i * 17.f, gy - 248.f, 2.f, 26.f, ink(), sf::Color::Transparent);
    rect(t, tx - 44.f, gy - 260.f, 88.f, 10.f, sf::Color(190, 192, 216), ink(), 2.f);
    line(t, V(tx, gy - 260.f), V(tx, gy - 290.f), 3.f, sf::Color(190, 190, 210));
    ellipse(t, V(tx + 12.f, gy - 288.f), 16.f, 7.f, sf::Color(214, 216, 236), ink(), 2.f);
    glow(t, V(tx, gy - 294.f), 24.f, sf::Color(255, 70, 60, 200)); ellipse(t, V(tx, gy - 294.f), 4.f, 4.f, sf::Color(255, 110, 100), ink(), 1.f);
    rect(t, tx - 56.f, gy - 232.f, 112.f, 18.f, sf::Color(14, 12, 36, 220), sf::Color(255, 200, 61), 2.f);
    drawText(t, f.victory(), "AIRFIELD", tx, gy - 231.f, 15, sf::Color(255, 244, 200), true);
    // the airliner on the apron: fuselage, nose, windows, tail fin, wing, engine and wheels
    float px = cx + 90.f, py = gy - 44.f;
    sf::RectangleShape body(V(190.f, 34.f));
    body.setOrigin(95.f, 17.f);
    body.setPosition(px, py);
    body.setFillColor(sf::Color(244, 244, 252));
    body.setOutlineThickness(2.5f);
    body.setOutlineColor(ink());
    t.draw(body);
    V nose[3] = {V(px + 95.f, py - 17.f), V(px + 95.f, py + 17.f), V(px + 128.f, py + 6.f)};
    poly(t, nose, 3, sf::Color(244, 244, 252), 2.5f);
    rect(t, px - 95.f, py + 2.f, 190.f, 6.f, sf::Color(40, 70, 170), sf::Color::Transparent);
    V fin[4] = {V(px - 95.f, py - 17.f), V(px - 118.f, py - 76.f), V(px - 82.f, py - 76.f), V(px - 54.f, py - 17.f)};
    poly(t, fin, 4, sf::Color(226, 60, 60), 2.5f);
    for (int i = 0; i < 12; ++i) rect(t, px - 70.f + (float)i * 12.f, py - 10.f, 6.f, 8.f, sf::Color(70, 110, 180), ink(), 1.f);
    rect(t, px + 82.f, py - 12.f, 16.f, 9.f, sf::Color(60, 100, 170), ink(), 1.f);
    V wing[4] = {V(px - 20.f, py + 12.f), V(px + 36.f, py + 12.f), V(px + 8.f, py + 52.f), V(px - 34.f, py + 52.f)};
    poly(t, wing, 4, sf::Color(206, 210, 232), 2.5f);
    ellipse(t, V(px + 2.f, py + 36.f), 14.f, 8.f, sf::Color(170, 174, 200), ink(), 2.f);
    for (int w = 0; w < 2; ++w) { line(t, V(px - 10.f + (float)w * 70.f, py + 16.f), V(px - 10.f + (float)w * 70.f, py + 40.f), 3.f, sf::Color(90, 92, 120)); ellipse(t, V(px - 10.f + (float)w * 70.f, py + 44.f), 7.f, 7.f, sf::Color(26, 24, 40), ink(), 2.f); }
    // runway lights and a windsock
    for (int i = 0; i < 12; ++i) { V l(cx - 160.f + (float)i * 40.f, gy + 6.f); glow(t, l, 12.f, sf::Color(255, 232, 150, 150)); ellipse(t, l, 3.f, 3.f, sf::Color(255, 244, 190), sf::Color::Transparent); }
    line(t, V(cx + 190.f, gy), V(cx + 190.f, gy - 60.f), 3.f, sf::Color(190, 190, 210));
    V sock[4] = {V(cx + 190.f, gy - 60.f), V(cx + 226.f, gy - 54.f), V(cx + 226.f, gy - 44.f), V(cx + 190.f, gy - 46.f)};
    poly(t, sock, 4, sf::Color(240, 120, 50), 1.5f);
}

void Landmarks::draw(sf::RenderTarget& t, const Fonts& fonts, int act, float cx, float gy) {
    if (act == 1) bank(t, fonts, cx, gy);
    else if (act == 2) police(t, fonts, cx, gy);
    else if (act == 3) tunnel(t, fonts, cx, gy);
    else if (act == 4) site(t, fonts, cx, gy);
    else airfield(t, fonts, cx, gy);
}
