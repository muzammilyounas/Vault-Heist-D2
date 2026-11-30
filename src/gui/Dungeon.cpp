#include "Dungeon.h"
#include "Cartoon.h"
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

// tiny deterministic generator (no <random>): same seed -> same dungeon
struct Prng {
    unsigned s;
    explicit Prng(unsigned v) : s(v * 2654435761u + 12345u) {}
    float next() {
        s = s * 1664525u + 1013904223u;
        return (float)((s >> 8) & 0xFFFFFF) / 16777216.f;
    }
    float range(float a, float b) { return a + (b - a) * next(); }
};

void rect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color::Transparent,
          float th = 0.f) {
    if (w <= 0.f || h <= 0.f) return;
    sf::RectangleShape s(sf::Vector2f(w, h));
    s.setPosition(x, y);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void circle(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color fill, sf::Color edge = sf::Color::Transparent,
            float th = 0.f, std::size_t pts = 24) {
    if (r <= 0.f) return;
    sf::CircleShape s(r, pts);
    s.setOrigin(r, r);
    s.setPosition(c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void ellipse(sf::RenderTarget& t, sf::Vector2f c, float rx, float ry, float rotDeg, sf::Color fill,
             sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::CircleShape s(1.f, 20);
    s.setOrigin(1.f, 1.f);
    s.setScale(rx, ry);
    s.setRotation(rotDeg);
    s.setPosition(c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th / (rx < ry ? rx : ry) : 0.f);   // outline scales with the shape
    s.setOutlineColor(edge);
    t.draw(s);
}

void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, sf::Color c) {
    sf::Vertex v[2] = {sf::Vertex(a, c), sf::Vertex(b, c)};
    t.draw(v, 2, sf::Lines);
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

void tri(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Color fill,
         sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::ConvexShape s(3);
    s.setPoint(0, a);
    s.setPoint(1, b);
    s.setPoint(2, c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

// five stone colours per style: ordinary, treasure, trap, portal, vault
sf::Color stoneColor(int style, int k) {
    const float pal[5][5][3] = {
        {{122, 64, 48}, {104, 56, 42}, {138, 78, 52}, {90, 50, 40}, {116, 70, 50}},
        {{142, 86, 50}, {126, 76, 46}, {154, 102, 56}, {110, 68, 44}, {136, 90, 52}},
        {{78, 44, 42}, {66, 38, 38}, {88, 50, 46}, {58, 34, 36}, {72, 44, 46}},
        {{88, 52, 64}, {74, 46, 58}, {100, 58, 68}, {64, 42, 54}, {82, 54, 68}},
        {{116, 96, 88}, {100, 82, 76}, {130, 108, 96}, {88, 72, 68}, {106, 88, 80}}};
    int s = style < 0 ? 0 : style > 4 ? 4 : style;
    return C(pal[s][k % 5][0], pal[s][k % 5][1], pal[s][k % 5][2]);
}

} // namespace

// ---------------------------------------------------------------------------------------------
int Dungeon::styleForLevel(int act, const std::string& id) {
    if (id == "4.5") return DungeonStyle::Vault;
    if (act == 2) return DungeonStyle::Treasure;
    if (act == 3) return DungeonStyle::Trap;
    if (act == 4) return DungeonStyle::Portal;
    return DungeonStyle::Ordinary;
}

unsigned Dungeon::seedFromId(const std::string& id) {
    unsigned h = 2166136261u;
    for (char ch : id) h = (h ^ (unsigned char)ch) * 16777619u;
    return h;
}

// Irregular stone bricks: jittered outlines, cracks, chips and moss, in staggered rows of mixed size.
void Dungeon::stoneWall(sf::RenderTarget& t, sf::FloatRect r, unsigned seed, int style) {
    Prng rnd(seed);
    sf::Color ink = Theme::Ink();
    rect(t, r.left, r.top, r.width, r.height, C(28, 16, 16));           // dark mortar behind everything
    float y = r.top;
    while (y < r.top + r.height) {
        float h = rnd.range(24.f, 40.f);
        float x = r.left - rnd.range(0.f, 36.f);
        while (x < r.left + r.width) {
            float w = rnd.range(38.f, 88.f);
            float x0 = maxOf(x, r.left), x1 = minOf(x + w, r.left + r.width);
            float y0 = y, y1 = minOf(y + h, r.top + r.height);
            if (x1 - x0 > 8.f && y1 - y0 > 8.f) {
                float j = rnd.range(1.5f, 3.5f);
                sf::Color base = stoneColor(style, (int)(rnd.next() * 5.f));
                float shade = rnd.range(-10.f, 10.f);
                base = C(base.r + shade, base.g + shade * 0.7f, base.b + shade * 0.7f);
                sf::ConvexShape st(8);
                st.setPoint(0, sf::Vector2f(x0 + j, y0 + j + rnd.range(0.f, 2.f)));
                st.setPoint(1, sf::Vector2f((x0 + x1) / 2.f, y0 + rnd.range(0.5f, 3.f)));
                st.setPoint(2, sf::Vector2f(x1 - j, y0 + j + rnd.range(0.f, 2.f)));
                st.setPoint(3, sf::Vector2f(x1 - rnd.range(0.5f, 2.5f), (y0 + y1) / 2.f));
                st.setPoint(4, sf::Vector2f(x1 - j, y1 - j - rnd.range(0.f, 2.f)));
                st.setPoint(5, sf::Vector2f((x0 + x1) / 2.f, y1 - rnd.range(0.5f, 3.f)));
                st.setPoint(6, sf::Vector2f(x0 + j, y1 - j - rnd.range(0.f, 2.f)));
                st.setPoint(7, sf::Vector2f(x0 + rnd.range(0.5f, 2.5f), (y0 + y1) / 2.f));
                st.setFillColor(base);
                st.setOutlineThickness(2.2f);
                st.setOutlineColor(C(22, 12, 12));
                t.draw(st);
                rect(t, x0 + 5.f, y0 + 4.f, (x1 - x0) * 0.55f, 2.2f, C(base.r + 34, base.g + 28, base.b + 24, 150));   // lit top edge
                rect(t, x0 + 5.f, y1 - 6.f, (x1 - x0) - 10.f, 2.5f, C(0, 0, 0, 50));                                 // shaded bottom
                float roll = rnd.next();
                if (roll < 0.20f) {                                                       // crack
                    sf::Vector2f p(x0 + rnd.range(6.f, x1 - x0 - 6.f), y0 + 3.f);
                    for (int k = 0; k < 4; ++k) {
                        sf::Vector2f q(p.x + rnd.range(-8.f, 8.f), p.y + (y1 - y0) / 4.f);
                        thickLine(t, p, q, 1.8f, ink);
                        p = q;
                    }
                } else if (roll < 0.28f) {                                                // broken corner
                    tri(t, sf::Vector2f(x1 - 2.f, y0 + 2.f), sf::Vector2f(x1 - 12.f, y0 + 2.f), sf::Vector2f(x1 - 2.f, y0 + 12.f), C(30, 18, 18));
                } else if (roll < 0.36f) {                                                // moss
                    ellipse(t, sf::Vector2f(x0 + (x1 - x0) * rnd.range(0.2f, 0.8f), y1 - 4.f), rnd.range(8.f, 16.f), rnd.range(3.f, 6.f), 0.f,
                            C(70, 140, 60, 190));
                }
            }
            x += w;
        }
        y += h;
    }
}

void Dungeon::woodenBeam(sf::RenderTarget& t, sf::FloatRect r, bool vertical, unsigned seed) {
    Prng rnd(seed);
    sf::Color ink = Theme::Ink();
    rect(t, r.left, r.top, r.width, r.height, C(124, 80, 44), ink, 3.f);
    // wood grain
    if (vertical) {
        for (float gx = r.left + 4.f; gx < r.left + r.width - 3.f; gx += rnd.range(4.f, 7.f))
            rect(t, gx, r.top + 2.f, 1.5f, r.height - 4.f, C(86, 52, 28, 160));
        rect(t, r.left + 3.f, r.top + 2.f, 3.f, r.height - 4.f, C(176, 124, 72, 140));
        for (float ny = r.top + 30.f; ny < r.top + r.height; ny += rnd.range(90.f, 150.f)) {          // nails + a plank joint
            rect(t, r.left + 2.f, ny, r.width - 4.f, 2.5f, C(40, 24, 16));
            circle(t, sf::Vector2f(r.left + r.width / 2.f, ny + 12.f), 2.2f, C(60, 60, 72), ink, 1.f, 8);
        }
    } else {
        for (float gy = r.top + 4.f; gy < r.top + r.height - 3.f; gy += rnd.range(4.f, 7.f))
            rect(t, r.left + 2.f, gy, r.width - 4.f, 1.5f, C(86, 52, 28, 160));
        rect(t, r.left + 2.f, r.top + 3.f, r.width - 4.f, 3.f, C(176, 124, 72, 140));
        for (float nx = r.left + 40.f; nx < r.left + r.width; nx += rnd.range(110.f, 190.f)) {
            rect(t, nx, r.top + 2.f, 2.5f, r.height - 4.f, C(40, 24, 16));
            circle(t, sf::Vector2f(nx + 14.f, r.top + r.height / 2.f), 2.2f, C(60, 60, 72), ink, 1.f, 8);
        }
    }
}

void Dungeon::torch(sf::RenderTarget& t, sf::Vector2f p, float s, double time, float phase, int tint) {
    sf::Color ink = Theme::Ink();
    // flame colours per shop style: outer flame, bright core, and the light glow (r, g, b)
    sf::Color outer(255, 112, 28), core(255, 216, 84), glow(255, 140, 40);
    switch (tint) {
        case 1: outer = sf::Color(40, 140, 255); core = sf::Color(176, 228, 255); glow = sf::Color(60, 150, 255); break;
        case 2: outer = sf::Color(36, 200, 98); core = sf::Color(196, 255, 208); glow = sf::Color(60, 220, 120); break;
        case 3: outer = sf::Color(168, 78, 255); core = sf::Color(232, 196, 255); glow = sf::Color(176, 100, 255); break;
        case 4: outer = sf::Color(255, 60, 140); core = sf::Color(255, 206, 226); glow = sf::Color(255, 80, 160); break;
        default: break;
    }
    float fl = 0.86f + 0.14f * (float)std::sin(time * 9.0 + phase) + 0.07f * (float)std::sin(time * 23.0 + phase * 2.f);
    circle(t, sf::Vector2f(p.x, p.y - 14.f * s), 96.f * s * fl, C(glow.r, glow.g, glow.b, 9), sf::Color::Transparent, 0, 32);
    circle(t, sf::Vector2f(p.x, p.y - 14.f * s), 62.f * s * fl, C(glow.r, glow.g, glow.b, 14), sf::Color::Transparent, 0, 32);
    circle(t, sf::Vector2f(p.x, p.y - 14.f * s), 34.f * s * fl, C(glow.r, glow.g, glow.b, 20), sf::Color::Transparent, 0, 24);
    rect(t, p.x - 3.f * s, p.y - 4.f * s, 6.f * s, 24.f * s, C(112, 74, 44), ink, 2.f);                  // wooden handle
    rect(t, p.x - 9.f * s, p.y - 9.f * s, 18.f * s, 7.f * s, C(74, 74, 92), ink, 2.f);                    // iron cup
    rect(t, p.x - 6.f * s, p.y + 14.f * s, 12.f * s, 4.f * s, C(74, 74, 92), ink, 2.f);                   // wall bracket
    sf::ConvexShape flame(5);
    flame.setPoint(0, sf::Vector2f(p.x - 8.f * s, p.y - 9.f * s));
    flame.setPoint(1, sf::Vector2f(p.x - 6.f * s, p.y - 21.f * s * fl));
    flame.setPoint(2, sf::Vector2f(p.x + 1.f * s, p.y - 35.f * s * fl));
    flame.setPoint(3, sf::Vector2f(p.x + 7.f * s, p.y - 19.f * s * fl));
    flame.setPoint(4, sf::Vector2f(p.x + 8.f * s, p.y - 9.f * s));
    flame.setFillColor(outer);
    flame.setOutlineThickness(2.f);
    flame.setOutlineColor(ink);
    t.draw(flame);
    tri(t, sf::Vector2f(p.x - 4.f * s, p.y - 10.f * s), sf::Vector2f(p.x + 1.f * s, p.y - 26.f * s * fl), sf::Vector2f(p.x + 5.f * s, p.y - 10.f * s),
        core);
}

void Dungeon::vines(sf::RenderTarget& t, sf::Vector2f top, float length, unsigned seed) {
    Prng rnd(seed);
    sf::Color ink = Theme::Ink();
    sf::Vector2f p = top;
    int segs = (int)(length / 12.f);
    for (int k = 0; k < segs; ++k) {
        sf::Vector2f q(top.x + std::sin(k * 0.55f + rnd.range(0.f, 1.f)) * 7.f, top.y + (k + 1) * 12.f);
        thickLine(t, p, q, 4.5f, ink);
        thickLine(t, p, q, 2.5f, C(70, 150, 70));
        if (k % 2 == 0) {                                                  // leaves
            float side = (k % 4 == 0) ? 1.f : -1.f;
            ellipse(t, sf::Vector2f(q.x + side * 8.f, q.y), 8.f, 4.2f, side * 25.f, C(96, 180, 80), ink, 1.6f);
        }
        p = q;
    }
}

void Dungeon::cobweb(sf::RenderTarget& t, sf::Vector2f corner, float dx, float dy) {
    sf::Color c(238, 230, 220, 90);
    for (int k = 0; k < 5; ++k) {
        float a = k / 4.f;
        line(t, corner, sf::Vector2f(corner.x + dx * (1.f - a), corner.y + dy * a), c);
    }
    for (int r = 1; r <= 4; ++r) {
        sf::Vertex v[5];
        for (int k = 0; k < 5; ++k) {
            float a = k / 4.f, rr = r / 4.f;
            float sag = std::sin(a * pi()) * 4.f * rr;
            v[k] = sf::Vertex(sf::Vector2f(corner.x + dx * rr * (1.f - a) - (dx > 0 ? -sag : sag) * 0.3f, corner.y + dy * rr * a + sag), c);
        }
        t.draw(v, 5, sf::LineStrip);
    }
}

void Dungeon::treasureChest(sf::RenderTarget& t, sf::Vector2f b, float s) {
    sf::Color ink = Theme::Ink();
    float w = 74.f * s, h = 40.f * s;
    rect(t, b.x - w / 2.f, b.y - h, w, h, C(150, 92, 44), ink, 3.f);                                      // body
    for (float k = 0.2f; k < 1.f; k += 0.3f) rect(t, b.x - w / 2.f + k * w, b.y - h + 2.f, 2.f, h - 4.f, C(100, 58, 28));
    sf::ConvexShape lid(12);                                                                              // rounded lid
    for (int k = 0; k < 12; ++k) {
        float a = pi() * (k / 11.f);
        lid.setPoint(k, sf::Vector2f(b.x - (w / 2.f) * std::cos(a), b.y - h - 22.f * s * std::sin(a)));
    }
    lid.setFillColor(C(172, 108, 52));
    lid.setOutlineThickness(3.f);
    lid.setOutlineColor(ink);
    t.draw(lid);
    rect(t, b.x - w / 2.f - 1.f, b.y - h - 2.f, w + 2.f, 7.f * s, C(250, 196, 50), ink, 2.f);            // gold band
    rect(t, b.x - w / 2.f + 6.f * s, b.y - h - 22.f * s, 7.f * s, 22.f * s, C(250, 196, 50), ink, 2.f);
    rect(t, b.x + w / 2.f - 13.f * s, b.y - h - 22.f * s, 7.f * s, 22.f * s, C(250, 196, 50), ink, 2.f);
    rect(t, b.x - 6.f * s, b.y - h - 6.f * s, 12.f * s, 14.f * s, C(255, 224, 110), ink, 2.f);            // lock plate
    circle(t, sf::Vector2f(b.x, b.y - h + 1.f * s), 2.2f * s, ink, sf::Color::Transparent, 0, 8);
}

void Dungeon::goldPile(sf::RenderTarget& t, sf::Vector2f b, float s, unsigned seed) {
    Prng rnd(seed);
    sf::Color ink = Theme::Ink();
    for (int k = 0; k < 14; ++k) {
        float row = (float)(k / 5);
        sf::Vector2f c(b.x + (k % 5 - 2) * 9.f * s + rnd.range(-3.f, 3.f) + row * 4.f, b.y - 5.f * s - row * 8.f * s);
        ellipse(t, c, 8.f * s, 5.f * s, 0.f, C(250, 198, 54), ink, 1.6f);
        ellipse(t, sf::Vector2f(c.x - 1.f * s, c.y - 1.f * s), 3.f * s, 1.6f * s, 0.f, C(255, 240, 160));
    }
}

void Dungeon::statue(sf::RenderTarget& t, sf::Vector2f b, float s) {
    sf::Color ink = Theme::Ink();
    sf::Color gold = C(238, 184, 52), hi = C(255, 232, 130);
    rect(t, b.x - 15.f * s, b.y - 14.f * s, 30.f * s, 14.f * s, C(120, 96, 80), ink, 2.5f);               // plinth
    ellipse(t, sf::Vector2f(b.x, b.y - 36.f * s), 11.f * s, 20.f * s, 0.f, gold, ink, 2.5f);               // body
    circle(t, sf::Vector2f(b.x, b.y - 62.f * s), 9.f * s, gold, ink, 2.5f, 20);                           // head
    rect(t, b.x - 13.f * s, b.y - 74.f * s, 26.f * s, 7.f * s, hi, ink, 2.f);                              // crown band
    rect(t, b.x - 3.f * s, b.y - 56.f * s, 2.5f * s, 3.f * s, ink);
    rect(t, b.x + 2.f * s, b.y - 56.f * s, 2.5f * s, 3.f * s, ink);
    ellipse(t, sf::Vector2f(b.x - 3.f * s, b.y - 44.f * s), 2.5f * s, 9.f * s, 0.f, hi);
}

void Dungeon::prop(sf::RenderTarget& t, sf::Vector2f b, float s, int kind, unsigned seed) {
    Prng rnd(seed);
    sf::Color ink = Theme::Ink();
    if (kind == 0) {                                                                    // wooden crate (a plank broken off)
        rect(t, b.x - 22.f * s, b.y - 40.f * s, 44.f * s, 40.f * s, C(168, 116, 62), ink, 3.f);
        rect(t, b.x - 22.f * s, b.y - 40.f * s, 44.f * s, 6.f * s, C(196, 144, 82), ink, 2.f);
        thickLine(t, sf::Vector2f(b.x - 20.f * s, b.y - 34.f * s), sf::Vector2f(b.x + 20.f * s, b.y - 2.f), 3.f, ink);
        thickLine(t, sf::Vector2f(b.x + 20.f * s, b.y - 34.f * s), sf::Vector2f(b.x - 20.f * s, b.y - 2.f), 3.f, ink);
        rect(t, b.x + 8.f * s, b.y - 46.f * s, 16.f * s, 5.f * s, C(150, 100, 52), ink, 2.f);   // splintered plank
    } else if (kind == 1) {                                                             // barrel
        ellipse(t, sf::Vector2f(b.x, b.y - 22.f * s), 19.f * s, 24.f * s, 0.f, C(150, 96, 52), ink, 3.f);
        rect(t, b.x - 18.f * s, b.y - 38.f * s, 36.f * s, 4.f * s, C(70, 72, 90), ink, 2.f);
        rect(t, b.x - 18.f * s, b.y - 14.f * s, 36.f * s, 4.f * s, C(70, 72, 90), ink, 2.f);
        ellipse(t, sf::Vector2f(b.x - 6.f * s, b.y - 26.f * s), 4.f * s, 10.f * s, 0.f, C(190, 134, 80, 150));
    } else if (kind == 2) {                                                             // rubble and small rocks
        for (int k = 0; k < 6; ++k) {
            float rr = rnd.range(5.f, 11.f) * s;
            sf::Vector2f c(b.x + rnd.range(-26.f, 26.f) * s, b.y - rr * 0.6f);
            ellipse(t, c, rr, rr * 0.7f, rnd.range(-20.f, 20.f), stoneColor(0, k), ink, 2.f);
        }
    } else if (kind == 3) {                                                             // hanging chain (b = top)
        for (int k = 0; k < 9; ++k)
            ellipse(t, sf::Vector2f(b.x, b.y + k * 9.f * s), 3.6f * s, 5.4f * s, (k % 2) ? 0.f : 90.f, sf::Color::Transparent,
                    C(120, 122, 146), 2.4f);
    } else {                                                                            // rope coil on a hook
        rect(t, b.x - 2.f * s, b.y, 4.f * s, 10.f * s, C(70, 72, 90), ink, 1.6f);
        for (int k = 0; k < 4; ++k)
            ellipse(t, sf::Vector2f(b.x, b.y + 22.f * s), (16.f - k * 3.f) * s, (14.f - k * 2.5f) * s, 0.f, sf::Color::Transparent,
                    C(186, 150, 96), 3.f);
    }
}

void Dungeon::dungeonDoor(sf::RenderTarget& t, sf::Vector2f b, float s, int kind) {
    sf::Color ink = Theme::Ink();
    float w = 52.f * s, h = 88.f * s;
    rect(t, b.x - w / 2.f - 7.f * s, b.y - h - 7.f * s, w + 14.f * s, h + 7.f * s, C(118, 92, 76), ink, 3.f);       // stone frame
    for (int k = 0; k < 5; ++k) rect(t, b.x - w / 2.f - 7.f * s, b.y - h - 7.f * s + k * 19.f * s, w + 14.f * s, 2.f, C(0, 0, 0, 60));
    if (kind == 0) {                                                                    // heavy wooden door with iron bands
        rect(t, b.x - w / 2.f, b.y - h, w, h, C(126, 82, 46), ink, 2.5f);
        for (float k = 1.f; k < 4.f; k += 1.f) rect(t, b.x - w / 2.f + k * w / 4.f, b.y - h + 2.f, 2.f, h - 4.f, C(80, 48, 26));
        rect(t, b.x - w / 2.f, b.y - h + 16.f * s, w, 7.f * s, C(70, 72, 92), ink, 2.f);
        rect(t, b.x - w / 2.f, b.y - 24.f * s, w, 7.f * s, C(70, 72, 92), ink, 2.f);
        circle(t, sf::Vector2f(b.x + w / 2.f - 9.f * s, b.y - h / 2.f), 3.2f * s, C(250, 196, 50), ink, 1.6f, 10);
    } else if (kind == 1) {                                                             // dark doorway with stairs
        rect(t, b.x - w / 2.f, b.y - h, w, h, C(30, 18, 24), ink, 2.5f);
        for (int k = 0; k < 6; ++k)
            rect(t, b.x - w / 2.f + 2.f, b.y - h * 0.5f + k * 8.f * s, w - 4.f - k * 3.f * s, 8.f * s, C(110 + k * 8, 84 + k * 6, 70 + k * 5), ink, 1.6f);
    } else if (kind == 2) {                                                             // locked iron gate
        rect(t, b.x - w / 2.f, b.y - h, w, h, C(28, 16, 22), ink, 2.5f);
        for (float k = 0.f; k <= 5.f; k += 1.f) rect(t, b.x - w / 2.f + 3.f + k * (w - 8.f) / 5.f, b.y - h, 3.f * s, h, C(88, 90, 112), ink, 1.4f);
        rect(t, b.x - w / 2.f, b.y - h * 0.55f, w, 5.f * s, C(88, 90, 112), ink, 1.4f);
        rect(t, b.x - 6.f * s, b.y - h * 0.55f - 3.f * s, 12.f * s, 11.f * s, C(250, 196, 50), ink, 1.8f);   // padlock
    } else {                                                                            // empty stone frame (portal goes inside)
        rect(t, b.x - w / 2.f, b.y - h, w, h, C(26, 14, 34), ink, 2.5f);
    }
}

void Dungeon::portal(sf::RenderTarget& t, sf::Vector2f c, float s, double time) {
    float pulse = 0.8f + 0.2f * (float)std::sin(time * 2.4);
    for (int k = 0; k < 5; ++k) {
        float rr = (38.f - k * 6.f) * s * pulse;
        ellipse(t, c, rr * 0.55f, rr, 0.f, C(150 + k * 16, 60 + k * 14, 230, 70 + k * 28));
    }
    for (int k = 0; k < 7; ++k) {                                                       // swirl arcs / magic sparks
        float a = (float)time * 1.6f + k * 0.9f;
        float rad = (6.f + (float)std::fmod(time * 9.0 + k * 7.0, 28.0)) * s;
        circle(t, sf::Vector2f(c.x + std::cos(a) * rad * 0.55f, c.y + std::sin(a) * rad), 1.8f * s, C(236, 190, 255, 220), sf::Color::Transparent, 0, 8);
    }
}

void Dungeon::trapDecoration(sf::RenderTarget& t, sf::Vector2f b, float s, int kind, unsigned seed) {
    (void)seed;
    sf::Color ink = Theme::Ink();
    if (kind == 0) {                                                                    // floor spikes
        for (int k = 0; k < 6; ++k)
            tri(t, sf::Vector2f(b.x + k * 12.f * s - 3.f, b.y), sf::Vector2f(b.x + k * 12.f * s + 11.f * s, b.y),
                sf::Vector2f(b.x + k * 12.f * s + 4.f * s, b.y - 26.f * s), C(190, 194, 214), ink, 2.f);
    } else if (kind == 1) {                                                             // pressure plate with a red trigger
        rect(t, b.x - 24.f * s, b.y - 7.f * s, 48.f * s, 7.f * s, C(120, 120, 140), ink, 2.2f);
        rect(t, b.x - 10.f * s, b.y - 11.f * s, 20.f * s, 5.f * s, C(220, 60, 52), ink, 2.f);
    } else if (kind == 2) {                                                             // warning sign
        rect(t, b.x - 2.f * s, b.y - 32.f * s, 4.f * s, 32.f * s, C(110, 76, 44), ink, 1.6f);
        tri(t, sf::Vector2f(b.x - 22.f * s, b.y - 30.f * s), sf::Vector2f(b.x + 22.f * s, b.y - 30.f * s),
            sf::Vector2f(b.x, b.y - 68.f * s), C(252, 206, 52), ink, 3.f);
        rect(t, b.x - 2.f * s, b.y - 58.f * s, 4.f * s, 14.f * s, ink);
        circle(t, sf::Vector2f(b.x, b.y - 38.f * s), 2.6f * s, ink, sf::Color::Transparent, 0, 8);
    } else if (kind == 3) {                                                             // wall switch box
        rect(t, b.x - 14.f * s, b.y - 30.f * s, 28.f * s, 30.f * s, C(104, 108, 130), ink, 2.5f);
        circle(t, sf::Vector2f(b.x, b.y - 17.f * s), 6.f * s, C(224, 60, 52), ink, 2.f, 14);
        rect(t, b.x - 10.f * s, b.y - 27.f * s, 20.f * s, 3.f * s, C(252, 206, 52));
    } else {                                                                            // yellow-black hazard stripes
        for (int k = 0; k < 8; ++k)
            rect(t, b.x + k * 12.f * s, b.y - 8.f * s, 12.f * s, 8.f * s, (k % 2) ? C(252, 206, 52) : C(40, 30, 30), ink, 1.2f);
    }
}

// ---------------------------------------------------------------------------------------------
void DungeonBackground::build(int w, int h, int style, unsigned seed) {
    tex_.create((unsigned)w, (unsigned)h);
    tex_.clear(sf::Color::Transparent);
    sf::FloatRect all(0.f, 0.f, (float)w, (float)h);
    float fw = (float)w, fh = (float)h;
    float floorY = fh - 58.f;
    float m = minOf(110.f, fw * 0.12f);                 // side margins that carry the decoration
    Dungeon::stoneWall(tex_, all, seed, style);
    // distant darkness at the edges, painted before structure so beams stay crisp
    // structure: ceiling beam, side pillars, floor slab
    Dungeon::woodenBeam(tex_, sf::FloatRect(0, 0, fw, 20), false, seed + 1);
    Dungeon::woodenBeam(tex_, sf::FloatRect(0, 0, 18, fh), true, seed + 2);
    Dungeon::woodenBeam(tex_, sf::FloatRect(fw - 18, 0, 18, fh), true, seed + 3);
    Dungeon::stoneWall(tex_, sf::FloatRect(0, floorY, fw, 26), seed + 4, style);
    rect(tex_, 0, floorY - 3.f, fw, 4.f, Theme::Ink());
    rect(tex_, 0, floorY + 1.f, fw, 3.f, C(255, 220, 160, 70));
    rect(tex_, 0, floorY + 26.f, fw, fh - floorY - 26.f, C(0, 0, 0, 90));          // darker foundation under the floor slab

    // layer 3: decoration kept to the margins and the floor so the data structure stays readable
    Prng rnd(seed + 9);
    Dungeon::vines(tex_, sf::Vector2f(m * 0.35f + 14.f, 20.f), rnd.range(60.f, 110.f), seed + 10);
    Dungeon::vines(tex_, sf::Vector2f(fw - m * 0.4f - 14.f, 20.f), rnd.range(50.f, 100.f), seed + 11);
    Dungeon::cobweb(tex_, sf::Vector2f(20.f, 20.f), 70.f, 70.f);
    Dungeon::cobweb(tex_, sf::Vector2f(fw - 20.f, 20.f), -70.f, 70.f);
    switch (style) {
        case DungeonStyle::Treasure:
            Dungeon::treasureChest(tex_, sf::Vector2f(fw - m * 0.62f, floorY), 1.05f);
            Dungeon::goldPile(tex_, sf::Vector2f(fw - m * 0.62f - 62.f, floorY), 1.1f, seed + 20);
            Dungeon::goldPile(tex_, sf::Vector2f(m * 0.6f, floorY), 1.2f, seed + 21);
            Dungeon::statue(tex_, sf::Vector2f(m * 0.6f + 54.f, floorY), 1.0f);
            Dungeon::prop(tex_, sf::Vector2f(fw - m * 0.4f, 20.f), 1.f, 3, seed);
            break;
        case DungeonStyle::Trap:
            Dungeon::trapDecoration(tex_, sf::Vector2f(26.f + m * 0.2f, floorY), 1.0f, 0, seed);
            Dungeon::trapDecoration(tex_, sf::Vector2f(fw - m * 0.95f, floorY), 1.0f, 0, seed);
            Dungeon::trapDecoration(tex_, sf::Vector2f(m * 0.75f + 70.f, floorY), 1.0f, 2, seed);
            Dungeon::trapDecoration(tex_, sf::Vector2f(fw - m * 0.5f, floorY - 90.f), 1.0f, 3, seed);
            Dungeon::trapDecoration(tex_, sf::Vector2f(fw * 0.5f - 48.f, floorY), 1.0f, 4, seed);
            Dungeon::trapDecoration(tex_, sf::Vector2f(fw * 0.5f + 40.f, floorY), 1.0f, 1, seed);
            Dungeon::dungeonDoor(tex_, sf::Vector2f(m * 0.55f, floorY), 0.9f, 2);
            break;
        case DungeonStyle::Portal:
            Dungeon::dungeonDoor(tex_, sf::Vector2f(fw - m * 0.6f, floorY), 1.05f, 3);
            Dungeon::dungeonDoor(tex_, sf::Vector2f(m * 0.65f, floorY), 0.95f, 1);
            Dungeon::prop(tex_, sf::Vector2f(m * 0.65f + 68.f, floorY), 1.f, 1, seed);
            Dungeon::prop(tex_, sf::Vector2f(fw - m * 0.6f - 74.f, floorY), 1.f, 2, seed);
            break;
        case DungeonStyle::Vault:
            Dungeon::treasureChest(tex_, sf::Vector2f(fw - m * 0.9f, floorY), 1.6f);
            Dungeon::goldPile(tex_, sf::Vector2f(fw - m * 0.9f - 100.f, floorY), 1.5f, seed + 20);
            Dungeon::goldPile(tex_, sf::Vector2f(m * 0.7f, floorY), 1.3f, seed + 21);
            Dungeon::statue(tex_, sf::Vector2f(m * 0.7f + 56.f, floorY), 1.1f);
            Dungeon::dungeonDoor(tex_, sf::Vector2f(fw * 0.5f - 160.f, floorY), 0.9f, 2);
            Dungeon::prop(tex_, sf::Vector2f(fw - m * 0.4f, 20.f), 1.f, 3, seed);
            break;
        default:   // ordinary rooms: crates, barrels, rope, chain, rubble
            Dungeon::prop(tex_, sf::Vector2f(m * 0.55f, floorY), 1.f, 1, seed);
            Dungeon::prop(tex_, sf::Vector2f(m * 0.55f + 46.f, floorY), 1.f, 0, seed);
            Dungeon::prop(tex_, sf::Vector2f(fw - m * 0.55f, floorY), 1.1f, 0, seed + 1);
            Dungeon::prop(tex_, sf::Vector2f(fw - m * 0.55f - 48.f, floorY), 1.f, 2, seed + 2);
            Dungeon::prop(tex_, sf::Vector2f(fw - m * 0.25f, 20.f), 1.f, 3, seed);
            Dungeon::prop(tex_, sf::Vector2f(m * 0.95f, 20.f), 1.f, 4, seed);
            Dungeon::dungeonDoor(tex_, sf::Vector2f(fw * 0.5f + 150.f, floorY), 0.8f, 0);
            break;
    }
    // shadows: dark corners/edges (baked), and a soft scrim behind the middle so rooms and ducts stay the loudest things
    {
        sf::Color d(8, 3, 4, 175), z(8, 3, 4, 0);
        float e = minOf(150.f, fw * 0.2f), eh = minOf(120.f, fh * 0.3f);
        sf::Vertex v[24];
        int n = 0;
        auto strip = [&](sf::Vector2f a0, sf::Vector2f a1, sf::Vector2f b0, sf::Vector2f b1) {
            v[n++] = sf::Vertex(a0, d); v[n++] = sf::Vertex(a1, d); v[n++] = sf::Vertex(b0, z);
            v[n++] = sf::Vertex(a1, d); v[n++] = sf::Vertex(b1, z); v[n++] = sf::Vertex(b0, z);
        };
        strip(sf::Vector2f(0, 0), sf::Vector2f(0, fh), sf::Vector2f(e, 0), sf::Vector2f(e, fh));
        strip(sf::Vector2f(fw, 0), sf::Vector2f(fw, fh), sf::Vector2f(fw - e, 0), sf::Vector2f(fw - e, fh));
        strip(sf::Vector2f(0, 0), sf::Vector2f(fw, 0), sf::Vector2f(0, eh), sf::Vector2f(fw, eh));
        strip(sf::Vector2f(0, fh), sf::Vector2f(fw, fh), sf::Vector2f(0, fh - eh), sf::Vector2f(fw, fh - eh));
        tex_.draw(v, (std::size_t)n, sf::Triangles);
        ellipse(tex_, sf::Vector2f(fw / 2.f, fh * 0.5f), fw * 0.36f, fh * 0.40f, 0.f, C(10, 4, 6, 92));
        ellipse(tex_, sf::Vector2f(fw / 2.f, fh * 0.5f), fw * 0.28f, fh * 0.31f, 0.f, C(10, 4, 6, 66));
    }
    tex_.display();
}

void DungeonBackground::draw(sf::RenderTarget& t, sf::FloatRect r, int style, unsigned seed, double time, int torchTint) {
    int w = (int)r.width, h = (int)r.height;
    if (w < 40 || h < 40) return;
    if (w != w_ || h != h_ || style != style_ || seed != seed_) {
        build(w, h, style, seed);
        w_ = w; h_ = h; style_ = style; seed_ = seed;
    }
    sf::Sprite sp(tex_.getTexture());
    sp.setPosition(r.left, r.top);
    t.draw(sp);
    // animated layer: torches (two per chamber, more in the vault), portal swirl, trap lasers and warning lamp, sparkles
    float fw = (float)w, fh = (float)h, floorY = fh - 58.f;
    float m = minOf(110.f, fw * 0.12f);
    float ox = r.left, oy = r.top;
    Dungeon::torch(t, sf::Vector2f(ox + 52.f + m * 0.15f, oy + fh * 0.30f), 0.95f, time, 0.f, torchTint);
    Dungeon::torch(t, sf::Vector2f(ox + fw - 52.f - m * 0.15f, oy + fh * 0.30f), 0.95f, time, 2.f, torchTint);
    if (style == DungeonStyle::Vault || style == DungeonStyle::Treasure) {
        Dungeon::torch(t, sf::Vector2f(ox + fw * 0.30f, oy + 58.f), 0.8f, time, 1.1f, torchTint);
        Dungeon::torch(t, sf::Vector2f(ox + fw * 0.70f, oy + 58.f), 0.8f, time, 3.3f, torchTint);
    }
    if (style == DungeonStyle::Portal)
        Dungeon::portal(t, sf::Vector2f(ox + fw - m * 0.6f, oy + floorY - 44.f * 1.05f), 1.05f, time);
    if (style == DungeonStyle::Trap) {
        float pulse = 0.5f + 0.4f * (float)std::sin(time * 3.2);
        for (int k = 0; k < 2; ++k) {                                                    // vertical lasers inside the side margins
            float lx = ox + (k == 0 ? m * 0.55f + 28.f : fw - m * 0.55f - 28.f);
            rect(t, lx - 3.f, oy + 24.f, 6.f, fh - 52.f, C(255, 60, 60, 40 * pulse));
            rect(t, lx - 0.8f, oy + 24.f, 1.6f, fh - 52.f, C(255, 140, 140, 255 * pulse));
        }
        circle(t, sf::Vector2f(ox + fw * 0.5f, oy + 26.f), 40.f, C(255, 40, 40, (float)(14 + 12 * std::sin(time * 5.0))), sf::Color::Transparent, 0, 24);
    }
    if (style == DungeonStyle::Treasure || style == DungeonStyle::Vault) {
        float cx = ox + fw - m * (style == DungeonStyle::Vault ? 0.9f : 0.62f), cy = oy + floorY - 60.f;
        for (int k = 0; k < 3; ++k) {
            float tw = 0.5f + 0.5f * (float)std::sin(time * 3.0 + k * 2.1);
            circle(t, sf::Vector2f(cx + (k - 1) * 22.f, cy + (k % 2) * 14.f), 1.5f + 3.f * tw, C(255, 244, 190, 200 * tw), sf::Color::Transparent, 0, 6);
        }
    }
}

// ---------------------------------------------------------------------------------------------
// DungeonCutaway
// ---------------------------------------------------------------------------------------------
namespace {

float floorOf(const DungeonRoom& r) { return r.y + r.h - 20.f; }
float scaleOf(const DungeonRoom& r) { return minOf(1.f, r.h / 190.f); }

// static decoration of one chamber (baked into the cached texture)
void decorRoom(sf::RenderTarget& t, const DungeonRoom& r, unsigned seed) {
    float fy = floorOf(r), s = scaleOf(r);
    auto at = [&](float f) { return r.x + r.w * f; };
    Dungeon::vines(t, sf::Vector2f(at(0.82f), r.y + 12.f), 36.f + 30.f * hash01((int)seed), seed + 1);
    Dungeon::cobweb(t, sf::Vector2f(r.x + 12.f, r.y + 12.f), 46.f, 46.f);
    switch (r.style) {
        case DungeonStyle::Treasure:
            Dungeon::statue(t, sf::Vector2f(at(0.18f), fy), 0.85f * s);
            Dungeon::goldPile(t, sf::Vector2f(at(0.46f), fy), s, seed + 2);
            Dungeon::treasureChest(t, sf::Vector2f(at(0.74f), fy), 0.95f * s);
            break;
        case DungeonStyle::Trap:
            Dungeon::trapDecoration(t, sf::Vector2f(at(0.14f), fy), s, 0, seed);
            Dungeon::trapDecoration(t, sf::Vector2f(at(0.46f), fy), s, 2, seed);
            Dungeon::trapDecoration(t, sf::Vector2f(at(0.64f), fy), s, 1, seed);
            Dungeon::trapDecoration(t, sf::Vector2f(at(0.84f), fy - 60.f * s), s, 3, seed);
            Dungeon::trapDecoration(t, sf::Vector2f(at(0.60f), fy), s, 4, seed);
            break;
        case DungeonStyle::Portal:
            Dungeon::dungeonDoor(t, sf::Vector2f(at(0.72f), fy), s, 3);
            Dungeon::dungeonDoor(t, sf::Vector2f(at(0.24f), fy), s * 0.95f, 1);
            Dungeon::prop(t, sf::Vector2f(at(0.46f), fy), s, 1, seed);
            break;
        case DungeonStyle::Vault:
            Dungeon::statue(t, sf::Vector2f(at(0.14f), fy), 0.9f * s);
            Dungeon::goldPile(t, sf::Vector2f(at(0.30f), fy), 1.2f * s, seed + 2);
            Dungeon::dungeonDoor(t, sf::Vector2f(at(0.45f), fy), s * 0.95f, 2);
            Dungeon::goldPile(t, sf::Vector2f(at(0.64f), fy), 1.3f * s, seed + 3);
            Dungeon::treasureChest(t, sf::Vector2f(at(0.82f), fy), 1.45f * s);
            break;
        default:
            Dungeon::prop(t, sf::Vector2f(at(0.18f), fy), s, 1, seed);
            Dungeon::prop(t, sf::Vector2f(at(0.18f) + 44.f * s, fy), s, 0, seed);
            Dungeon::prop(t, sf::Vector2f(at(0.66f), fy), s, 2, seed + 1);
            Dungeon::prop(t, sf::Vector2f(at(0.40f), r.y + 12.f), s, 4, seed);
            Dungeon::prop(t, sf::Vector2f(at(0.90f), r.y + 12.f), s, 3, seed);
            break;
    }
}

} // namespace

int DungeonCutaway::layout(float W, float H, DungeonRoom* out) {
    const float x0 = 18.f, y0 = 18.f, x1 = W - 18.f, y1 = H - 18.f;
    const float rh = (y1 - y0) / 4.f;
    // styles per row: brick/portal, treasure/trap/brick, trap/brick/treasure, brick/final vault/portal
    const int styles[4][3] = {{0, 3, -1}, {1, 2, 0}, {2, 0, 1}, {0, 4, 3}};
    int n = 0;
    for (int r = 0; r < 4; ++r) {
        int cnt = styles[r][2] < 0 ? 2 : 3;
        float cut[4] = {0.f, 0.f, 1.f, 1.f};
        if (cnt == 2) cut[1] = 0.38f + 0.22f * hash01(r * 13 + 1);
        else if (r == 3) { cut[1] = 0.24f; cut[2] = 0.78f; }
        else { cut[1] = 0.26f + 0.10f * hash01(r * 13 + 2); cut[2] = 0.60f + 0.10f * hash01(r * 13 + 3); }
        if (cnt == 2) cut[2] = 1.f;
        for (int i = 0; i < cnt; ++i) {
            DungeonRoom room = {x0 + (x1 - x0) * cut[i], y0 + rh * r, (x1 - x0) * (cut[i + 1] - cut[i]), rh, styles[r][i]};
            out[n++] = room;
        }
    }
    return n;
}

void DungeonCutaway::build(int w, int h) {
    tex_.create((unsigned)w, (unsigned)h);
    sf::Color earth = C(30, 16, 14);
    tex_.clear(earth);
    // packed earth around the building: dark stones and roots
    Prng rnd((unsigned)(w * 31 + h));
    for (int k = 0; k < 160; ++k) {
        float x = rnd.range(0.f, (float)w), y = rnd.range(0.f, (float)h);
        if (x > 24.f && x < w - 24.f && y > 24.f && y < h - 24.f) continue;
        ellipse(tex_, sf::Vector2f(x, y), rnd.range(5.f, 14.f), rnd.range(4.f, 9.f), rnd.range(0.f, 180.f), C(48 + rnd.range(0.f, 22.f), 28, 24), Theme::Ink(), 1.6f);
    }
    DungeonRoom rooms[12];
    int n = layout((float)w, (float)h, rooms);
    sf::Color ink = Theme::Ink();
    for (int i = 0; i < n; ++i) {
        const DungeonRoom& r = rooms[i];
        unsigned seed = 1000u + (unsigned)i * 77u;
        Dungeon::stoneWall(tex_, sf::FloatRect(r.x, r.y, r.w, r.h), seed, r.style);
        decorRoom(tex_, r, seed);
        // structure: ceiling beam, floor slab, side pillars
        Dungeon::woodenBeam(tex_, sf::FloatRect(r.x, r.y, r.w, 12.f), false, seed + 1);
        Dungeon::stoneWall(tex_, sf::FloatRect(r.x, floorOf(r), r.w, 20.f), seed + 2, r.style);
        rect(tex_, r.x, floorOf(r) - 2.f, r.w, 4.f, ink);
        rect(tex_, r.x, floorOf(r) + 2.f, r.w, 3.f, C(255, 220, 160, 60));
        Dungeon::woodenBeam(tex_, sf::FloatRect(r.x - 6.f, r.y, 12.f, r.h), true, seed + 3);
        if (i + 1 == n || rooms[i + 1].y != r.y)
            Dungeon::woodenBeam(tex_, sf::FloatRect(r.x + r.w - 6.f, r.y, 12.f, r.h), true, seed + 4);
        // doorway on the wall shared with the next room in the same row (wooden, stairs or gate)
        if (i + 1 < n && rooms[i + 1].y == r.y)
            Dungeon::dungeonDoor(tex_, sf::Vector2f(r.x + r.w, floorOf(r)), 0.82f * scaleOf(r), (i + (int)(hash01(i) * 3.f)) % 3);
    }
    // building outline + corner shadows
    rect(tex_, 14.f, 14.f, (float)w - 28.f, (float)h - 28.f, sf::Color::Transparent, ink, 4.f);
    {
        sf::Color d(8, 3, 4, 150), z(8, 3, 4, 0);
        float e = 140.f;
        sf::Vertex v[24];
        int m = 0;
        float fw = (float)w, fh = (float)h;
        auto strip = [&](sf::Vector2f a0, sf::Vector2f a1, sf::Vector2f b0, sf::Vector2f b1) {
            v[m++] = sf::Vertex(a0, d); v[m++] = sf::Vertex(a1, d); v[m++] = sf::Vertex(b0, z);
            v[m++] = sf::Vertex(a1, d); v[m++] = sf::Vertex(b1, z); v[m++] = sf::Vertex(b0, z);
        };
        strip(sf::Vector2f(0, 0), sf::Vector2f(0, fh), sf::Vector2f(e, 0), sf::Vector2f(e, fh));
        strip(sf::Vector2f(fw, 0), sf::Vector2f(fw, fh), sf::Vector2f(fw - e, 0), sf::Vector2f(fw - e, fh));
        strip(sf::Vector2f(0, 0), sf::Vector2f(fw, 0), sf::Vector2f(0, e), sf::Vector2f(fw, e));
        strip(sf::Vector2f(0, fh), sf::Vector2f(fw, fh), sf::Vector2f(0, fh - e), sf::Vector2f(fw, fh - e));
        tex_.draw(v, (std::size_t)m, sf::Triangles);
    }
    tex_.display();
}

void DungeonCutaway::draw(sf::RenderTarget& t, sf::Vector2f size, double time, int outfit, int torchTint) {
    int w = (int)size.x, h = (int)size.y;
    if (w < 200 || h < 200) return;
    if (w != w_ || h != h_) {
        build(w, h);
        w_ = w; h_ = h;
    }
    sf::Sprite sp(tex_.getTexture());
    t.draw(sp);
    DungeonRoom rooms[12];
    int n = layout((float)w, (float)h, rooms);
    for (int i = 0; i < n; ++i) {
        const DungeonRoom& r = rooms[i];
        float fy = floorOf(r), s = scaleOf(r);
        // one or two torches per chamber, warmer and more of them in the treasure chambers
        Dungeon::torch(t, sf::Vector2f(r.x + r.w * (i % 2 ? 0.10f : 0.90f), r.y + r.h * 0.40f), 0.85f, time, i * 1.7f, torchTint);
        if (r.style == DungeonStyle::Treasure || r.style == DungeonStyle::Vault)
            Dungeon::torch(t, sf::Vector2f(r.x + r.w * (i % 2 ? 0.90f : 0.10f), r.y + r.h * 0.40f), 0.85f, time, i * 1.7f + 1.f, torchTint);
        if (r.style == DungeonStyle::Portal)
            Dungeon::portal(t, sf::Vector2f(r.x + r.w * 0.72f, fy - 44.f * s), s, time);
        if (r.style == DungeonStyle::Trap) {
            float pulse = 0.5f + 0.4f * (float)std::sin(time * 3.0 + i);
            float ly = fy - 40.f * s;
            rect(t, r.x + r.w * 0.08f, ly - 3.f, r.w * 0.84f, 6.f, C(255, 60, 60, 36 * pulse));
            rect(t, r.x + r.w * 0.08f, ly - 0.8f, r.w * 0.84f, 1.6f, C(255, 140, 140, 255 * pulse));
            rect(t, r.x + r.w * 0.08f - 9.f, ly - 9.f, 9.f, 18.f, C(80, 82, 110), Theme::Ink(), 2.f);
            rect(t, r.x + r.w * 0.92f, ly - 9.f, 9.f, 18.f, C(80, 82, 110), Theme::Ink(), 2.f);
            Cartoon::securityCamera(t, sf::Vector2f(r.x + r.w * 0.5f, r.y + 14.f), 90.f, 40.f, time, i * 1.3f, 0.9f, C(255, 70, 70, 70));
        } else if (r.style == DungeonStyle::Ordinary && i % 2 == 0) {
            Cartoon::securityCamera(t, sf::Vector2f(r.x + r.w * 0.5f, r.y + 14.f), 90.f, 36.f, time, i * 0.9f, 0.9f, C(110, 235, 120, 70));
        }
        if (r.style == DungeonStyle::Treasure || r.style == DungeonStyle::Vault) {
            float cx = r.x + r.w * (r.style == DungeonStyle::Vault ? 0.82f : 0.74f), cy = fy - 50.f * s;
            for (int k = 0; k < 3; ++k) {
                float tw = 0.5f + 0.5f * (float)std::sin(time * 3.0 + k * 2.1 + i);
                circle(t, sf::Vector2f(cx + (k - 1) * 22.f, cy + (k % 2) * 12.f), 1.5f + 3.f * tw, C(255, 244, 190, 210 * tw), sf::Color::Transparent, 0, 6);
            }
        }
    }
    // characters: the thief sneaks through the top-left chamber, a guard patrols a middle one
    const DungeonRoom& a = rooms[0];
    float rx = a.x + a.w * (0.5f + 0.34f * (float)std::sin(time * 0.35));
    Cartoon::robber(t, sf::Vector2f(rx, floorOf(a) - 2.f), 0.95f, time, true, std::cos(time * 0.35) >= 0.0 ? 1 : -1, outfit);
    const DungeonRoom& g = rooms[6];
    float gx = g.x + g.w * (0.5f + 0.36f * (float)std::sin(time * 0.3 + 1.0));
    Cartoon::patrolGuard(t, gx, floorOf(g) - 2.f, 1.3f, time, std::cos(time * 0.3 + 1.0) >= 0.0 ? 1 : -1);
}
