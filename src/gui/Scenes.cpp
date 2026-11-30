#include "Scenes.h"
#include <cmath>
#include "../core/Algo.h"
#include "Dungeon.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

sf::Color C(float r, float g, float b, float a = 255.f) {
    auto cl = [](float v) { return (sf::Uint8)(v < 0.f ? 0.f : v > 255.f ? 255.f : v); };
    return sf::Color(cl(r), cl(g), cl(b), cl(a));
}

void rectFill(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    if (w <= 0.f || h <= 0.f) return;
    sf::RectangleShape s(sf::Vector2f(w, h));
    s.setPosition(x, y);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void disc(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::CircleShape s(r, 40);
    s.setOrigin(r, r);
    s.setPosition(c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

// light cone with a bright apex fading to nothing
void cone(sf::RenderTarget& t, sf::Vector2f o, float deg, float spreadDeg, float len, sf::Color c) {
    const float k = 3.14159265f / 180.f;
    float a0 = (deg - spreadDeg) * k, a1 = (deg + spreadDeg) * k;
    sf::Vertex v[3] = {sf::Vertex(o, c),
                       sf::Vertex(sf::Vector2f(o.x + len * std::cos(a0), o.y + len * std::sin(a0)), sf::Color(c.r, c.g, c.b, 0)),
                       sf::Vertex(sf::Vector2f(o.x + len * std::cos(a1), o.y + len * std::sin(a1)), sf::Color(c.r, c.g, c.b, 0))};
    t.draw(v, 3, sf::Triangles);
}

} // namespace

void Scenes::doorway(sf::RenderTarget& t, float cx, float topY, float floorY, double time) {
    sf::Color ink = Theme::Ink();
    const float half = 200.f, jamb = 52.f, lintelH = 54.f;
    float innerTop = topY + lintelH;
    // dark interior with a warm light that breathes
    rectFill(t, cx - half + jamb, innerTop, 2.f * (half - jamb), floorY - innerTop, C(40, 22, 20));
    float pulse = 0.85f + 0.15f * (float)std::sin(time * 2.2);
    for (int k = 4; k >= 1; --k) {
        float r = 150.f * k / 4.f * pulse;
        sf::CircleShape g(r, 48);
        g.setOrigin(r, r);
        g.setScale(0.9f, 1.35f);
        g.setPosition(cx, floorY - 150.f);
        g.setFillColor(C(255, 176, 80, 18 + (4 - k) * 9));
        t.draw(g);
    }
    // light spilling on the floor
    for (int k = 0; k < 3; ++k) {
        sf::CircleShape f(150.f - k * 32.f, 40);
        f.setOrigin(150.f - k * 32.f, 150.f - k * 32.f);
        f.setScale(1.f, 0.16f);
        f.setPosition(cx, floorY - 2.f);
        f.setFillColor(C(255, 190, 100, 34));
        t.draw(f);
    }
    // stone frame: two jambs and a lintel, cut from the same wall texture
    Dungeon::stoneWall(t, sf::FloatRect(cx - half, innerTop, jamb, floorY - innerTop), 5151u, DungeonStyle::Vault);
    Dungeon::stoneWall(t, sf::FloatRect(cx + half - jamb, innerTop, jamb, floorY - innerTop), 5152u, DungeonStyle::Vault);
    Dungeon::stoneWall(t, sf::FloatRect(cx - half - 16.f, topY, 2.f * half + 32.f, lintelH), 5153u, DungeonStyle::Vault);
    rectFill(t, cx - half, innerTop, jamb, floorY - innerTop, sf::Color::Transparent, ink, 3.f);
    rectFill(t, cx + half - jamb, innerTop, jamb, floorY - innerTop, sf::Color::Transparent, ink, 3.f);
    rectFill(t, cx - half - 16.f, topY, 2.f * half + 32.f, lintelH, sf::Color::Transparent, ink, 4.f);
    rectFill(t, cx - half + jamb - 2.f, innerTop, 4.f, floorY - innerTop, C(0, 0, 0, 70));          // inner shadow lines
    rectFill(t, cx + half - jamb - 2.f, innerTop, 4.f, floorY - innerTop, C(0, 0, 0, 70));
}

void Scenes::siren(sf::RenderTarget& t, sf::Vector2f c, float s, double time) {
    sf::Color ink = Theme::Ink();
    float ang = (float)(time * 140.0);
    for (int k = 0; k < 2; ++k) {                                                 // two beams sweeping round like a real light bar
        cone(t, c, ang + k * 180.f, 15.f, 900.f, C(255, 60, 50, 70));
    }
    for (int k = 4; k >= 1; --k) disc(t, c, 46.f * s * k / 4.f, C(255, 70, 60, 20 + (4 - k) * 12));
    rectFill(t, c.x - 24.f * s, c.y + 8.f * s, 48.f * s, 12.f * s, C(70, 72, 92), ink, 3.f);
    sf::ConvexShape dome(16);
    for (int k = 0; k < 16; ++k) {
        float a = 3.14159265f * k / 15.f;
        dome.setPoint((std::size_t)k, sf::Vector2f(c.x - 21.f * s * std::cos(a), c.y + 8.f * s - 26.f * s * std::sin(a)));
    }
    dome.setFillColor(C(238, 46, 40));
    dome.setOutlineThickness(3.5f);
    dome.setOutlineColor(ink);
    t.draw(dome);
    float g = 0.5f + 0.5f * (float)std::sin(time * 9.0);
    disc(t, sf::Vector2f(c.x - 7.f * s, c.y - 8.f * s), (4.f + 2.f * g) * s, C(255, 226, 226, 230));
}

void Scenes::spotlight(sf::RenderTarget& t, float cx, float floorY, double time) {
    float sway = 8.f * (float)std::sin(time * 1.3);
    sf::Vertex v[3] = {sf::Vertex(sf::Vector2f(cx - 40.f + sway, 0.f), C(255, 244, 190, 70)),
                       sf::Vertex(sf::Vector2f(cx + 40.f + sway, 0.f), C(255, 244, 190, 70)),
                       sf::Vertex(sf::Vector2f(cx + sway * 0.4f, floorY), C(255, 244, 190, 0))};
    sf::Vertex q[6] = {sf::Vertex(sf::Vector2f(cx - 40.f + sway, 0.f), C(255, 244, 190, 62)), sf::Vertex(sf::Vector2f(cx + 40.f + sway, 0.f), C(255, 244, 190, 62)),
                       sf::Vertex(sf::Vector2f(cx - 190.f, floorY), C(255, 244, 190, 22)),
                       sf::Vertex(sf::Vector2f(cx + 40.f + sway, 0.f), C(255, 244, 190, 62)), sf::Vertex(sf::Vector2f(cx + 190.f, floorY), C(255, 244, 190, 22)),
                       sf::Vertex(sf::Vector2f(cx - 190.f, floorY), C(255, 244, 190, 22))};
    (void)v;
    t.draw(q, 6, sf::Triangles);
    sf::CircleShape pool(190.f, 48);
    pool.setOrigin(190.f, 190.f);
    pool.setScale(1.f, 0.14f);
    pool.setPosition(cx, floorY - 2.f);
    pool.setFillColor(C(255, 244, 190, 52));
    t.draw(pool);
}

void Scenes::cellBack(sf::RenderTarget& t, float cx, float topY, float floorY) {
    sf::Color ink = Theme::Ink();
    const float half = 150.f;
    rectFill(t, cx - half, topY, 2.f * half, floorY - topY, C(34, 20, 22), ink, 4.f);                   // dark interior
    for (int k = 0; k < 3; ++k) rectFill(t, cx - half + 8.f, topY + 8.f + k * 70.f, 2.f * half - 16.f, 2.f, C(255, 255, 255, 12));
    Dungeon::stoneWall(t, sf::FloatRect(cx - half - 26.f, topY - 30.f, 2.f * half + 52.f, 30.f), 6161u, DungeonStyle::Vault);   // lintel
    Dungeon::stoneWall(t, sf::FloatRect(cx - half - 26.f, topY, 26.f, floorY - topY), 6162u, DungeonStyle::Vault);              // jambs
    Dungeon::stoneWall(t, sf::FloatRect(cx + half, topY, 26.f, floorY - topY), 6163u, DungeonStyle::Vault);
    rectFill(t, cx - half - 26.f, topY - 30.f, 2.f * half + 52.f, 30.f, sf::Color::Transparent, ink, 4.f);
    rectFill(t, cx - half - 26.f, topY, 26.f, floorY - topY, sf::Color::Transparent, ink, 3.f);
    rectFill(t, cx + half, topY, 26.f, floorY - topY, sf::Color::Transparent, ink, 3.f);
}

void Scenes::cellBars(sf::RenderTarget& t, float cx, float topY, float floorY) {
    sf::Color ink = Theme::Ink();
    const float half = 150.f;
    for (float x = cx - half + 24.f; x < cx + half - 10.f; x += 48.f) {                                   // vertical iron bars (wide gaps: the thief stays visible)
        rectFill(t, x - 4.f, topY, 8.f, floorY - topY, C(92, 94, 118), ink, 2.5f);
        rectFill(t, x - 2.5f, topY + 2.f, 2.5f, floorY - topY - 4.f, C(170, 174, 204, 160));
    }
    for (int k = 0; k < 2; ++k) {                                                                         // two cross bands
        float y = k == 0 ? topY + 14.f : floorY - 40.f;
        rectFill(t, cx - half, y, 2.f * half, 12.f, C(76, 78, 100), ink, 3.f);
        for (int r = 0; r < 6; ++r) disc(t, sf::Vector2f(cx - half + 20.f + r * 52.f, y + 6.f), 2.6f, C(40, 40, 52));
    }
}
