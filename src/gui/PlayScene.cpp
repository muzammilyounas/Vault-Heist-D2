#include "PlayScene.h"
#include <cmath>
#include "GraphRenderer.h"
#include "Patrol.h"
#include "Theme.h"
#include "ViewClip.h"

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
void vgrad(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color top, sf::Color bottom) {
    sf::VertexArray va(sf::Quads, 4);
    va[0] = sf::Vertex(V(x, y), top); va[1] = sf::Vertex(V(x + w, y), top); va[2] = sf::Vertex(V(x + w, y + h), bottom); va[3] = sf::Vertex(V(x, y + h), bottom);
    t.draw(va);
}
void ell(sf::RenderTarget& t, V c, float rx, float ry, sf::Color fill, sf::Color edge = sf::Color(0, 0, 0, 0), float th = 2.f) {
    sf::CircleShape e(1.f, 32);
    e.setOrigin(1.f, 1.f);
    e.setScale(rx, ry);
    e.setPosition(c);
    e.setFillColor(fill);
    e.setOutlineThickness(edge.a ? th / (rx < ry ? rx : ry) : 0.f);
    e.setOutlineColor(edge);
    t.draw(e);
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
    for (int i = 0; i < 5; ++i) {
        float k = 1.f - (float)i / 5.f;
        ell(t, c, r * k, r * k, sf::Color(col.r, col.g, col.b, (sf::Uint8)(col.a * (0.3f + 0.15f * (float)i) / 3.f)));
    }
}
// the light comes from the upper left: every prop throws a soft shadow to the lower right
void shadow(sf::RenderTarget& t, V foot, float w, float h) { ell(t, V(foot.x + w * 0.25f, foot.y + 3.f), w * 0.7f, h * 0.35f, sf::Color(0, 0, 0, 70)); }

float distSeg(V p, V a, V b) {
    float dx = b.x - a.x, dy = b.y - a.y, l2 = dx * dx + dy * dy;
    float u = l2 < 0.0001f ? 0.f : ((p.x - a.x) * dx + (p.y - a.y) * dy) / l2;
    u = u < 0.f ? 0.f : u > 1.f ? 1.f : u;
    float qx = a.x + u * dx - p.x, qy = a.y + u * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

// ---- props: all drawn standing on `f` (their foot), s = scale -------------------------------------------------------------------------------------
void tree(sf::RenderTarget& t, V f, float s) {
    shadow(t, f, 26.f * s, 14.f * s);
    rect(t, f.x - 3.f * s, f.y - 20.f * s, 6.f * s, 20.f * s, sf::Color(70, 52, 52), ink(), 1.5f);
    ell(t, V(f.x, f.y - 34.f * s), 18.f * s, 17.f * s, sf::Color(40, 96, 84), ink(), 2.f);
    ell(t, V(f.x - 6.f * s, f.y - 40.f * s), 10.f * s, 9.f * s, sf::Color(70, 140, 110));
    ell(t, V(f.x + 8.f * s, f.y - 28.f * s), 9.f * s, 8.f * s, sf::Color(30, 74, 70));
}
void block(sf::RenderTarget& t, V f, float w, float h, int seed, sf::Color wall, bool lit = true) {
    shadow(t, V(f.x + w * 0.3f, f.y), w, 18.f);
    vgrad(t, f.x - w / 2.f, f.y - h, w, h, mixc(wall, sf::Color(255, 255, 255), 0.12f), mixc(wall, sf::Color(0, 0, 0), 0.25f));
    rect(t, f.x - w / 2.f, f.y - h, w, h, sf::Color(0, 0, 0, 0), ink(), 2.f);
    V roof[4] = {V(f.x - w / 2.f, f.y - h), V(f.x + w / 2.f, f.y - h), V(f.x + w / 2.f + 7.f, f.y - h - 7.f), V(f.x - w / 2.f + 7.f, f.y - h - 7.f)};      // the roof seen from above
    poly(t, roof, 4, mixc(wall, sf::Color(255, 255, 255), 0.3f), 1.5f);
    for (float wy = f.y - h + 8.f; wy < f.y - 14.f; wy += 13.f)
        for (float wx = f.x - w / 2.f + 6.f; wx < f.x + w / 2.f - 8.f; wx += 12.f) {
            bool on = lit && hash01(seed + (int)(wx * 5.f + wy * 3.f)) > 0.4f;
            rect(t, wx, wy, 6.f, 7.f, on ? sf::Color(255, 222, 140) : sf::Color(30, 36, 70), sf::Color(0, 0, 0, 0));
        }
}
void lamp(sf::RenderTarget& t, V f, float s) {
    shadow(t, f, 8.f * s, 6.f * s);
    rect(t, f.x - 1.5f * s, f.y - 44.f * s, 3.f * s, 44.f * s, sf::Color(40, 40, 66), ink(), 1.f);
    glow(t, V(f.x, f.y - 46.f * s), 26.f * s, sf::Color(255, 226, 150, 150));
    ell(t, V(f.x, f.y - 46.f * s), 5.f * s, 4.f * s, sf::Color(255, 244, 190), ink(), 1.f);
}
void car(sf::RenderTarget& t, V f, float s, sf::Color col, bool police, double time) {
    shadow(t, f, 34.f * s, 16.f * s);
    rect(t, f.x - 20.f * s, f.y - 13.f * s, 40.f * s, 11.f * s, col, ink(), 2.f);
    V cab[4] = {V(f.x - 10.f * s, f.y - 13.f * s), V(f.x - 5.f * s, f.y - 22.f * s), V(f.x + 9.f * s, f.y - 22.f * s), V(f.x + 14.f * s, f.y - 13.f * s)};
    poly(t, cab, 4, mixc(col, sf::Color(200, 220, 255), 0.5f), 1.5f);
    for (int w = 0; w < 2; ++w) ell(t, V(f.x - 11.f * s + (float)w * 24.f * s, f.y - 1.f), 5.f * s, 5.f * s, sf::Color(24, 22, 38), ink(), 1.5f);
    if (police) {
        bool red = std::fmod(time, 0.6) < 0.3;
        rect(t, f.x - 6.f * s, f.y - 27.f * s, 6.f * s, 4.f * s, sf::Color(240, 60, 60), ink(), 1.f);
        rect(t, f.x, f.y - 27.f * s, 6.f * s, 4.f * s, sf::Color(80, 140, 255), ink(), 1.f);
        glow(t, V(f.x, f.y - 25.f * s), 26.f * s, red ? sf::Color(255, 70, 70, 120) : sf::Color(70, 140, 255, 120));
    }
}
void container(sf::RenderTarget& t, V f, float s, sf::Color col) {
    shadow(t, V(f.x + 8.f * s, f.y), 44.f * s, 16.f * s);
    rect(t, f.x - 24.f * s, f.y - 24.f * s, 48.f * s, 24.f * s, col, ink(), 2.f);
    for (int i = 1; i < 6; ++i) rect(t, f.x - 24.f * s + (float)i * 8.f * s, f.y - 22.f * s, 1.5f, 20.f * s, mixc(col, sf::Color(0, 0, 0), 0.35f), sf::Color(0, 0, 0, 0));
    V top[4] = {V(f.x - 24.f * s, f.y - 24.f * s), V(f.x + 24.f * s, f.y - 24.f * s), V(f.x + 30.f * s, f.y - 30.f * s), V(f.x - 18.f * s, f.y - 30.f * s)};
    poly(t, top, 4, mixc(col, sf::Color(255, 255, 255), 0.28f), 1.5f);
}
void crate(sf::RenderTarget& t, V f, float s) {
    shadow(t, f, 22.f * s, 10.f * s);
    rect(t, f.x - 10.f * s, f.y - 18.f * s, 20.f * s, 18.f * s, sf::Color(150, 108, 66), ink(), 2.f);
    line(t, V(f.x - 10.f * s, f.y - 18.f * s), V(f.x + 10.f * s, f.y), 1.5f, sf::Color(100, 70, 44));
    line(t, V(f.x + 10.f * s, f.y - 18.f * s), V(f.x - 10.f * s, f.y), 1.5f, sf::Color(100, 70, 44));
}
void cone(sf::RenderTarget& t, V f, float s) {
    V c[3] = {V(f.x, f.y - 16.f * s), V(f.x - 6.f * s, f.y), V(f.x + 6.f * s, f.y)};
    poly(t, c, 3, sf::Color(255, 140, 40), 1.5f);
    rect(t, f.x - 3.5f * s, f.y - 9.f * s, 7.f * s, 2.5f * s, sf::Color(250, 250, 250), sf::Color(0, 0, 0, 0));
}
void crane(sf::RenderTarget& t, V f, float s) {
    shadow(t, f, 20.f * s, 10.f * s);
    const sf::Color y(250, 176, 50);
    for (int i = 0; i < 9; ++i) { float y0 = f.y - (float)i * 14.f * s, y1 = y0 - 14.f * s; line(t, V(f.x - 5.f * s, y0), V(f.x - 5.f * s, y1), 2.f, y); line(t, V(f.x + 5.f * s, y0), V(f.x + 5.f * s, y1), 2.f, y); line(t, V(f.x - 5.f * s, y0), V(f.x + 5.f * s, y1), 1.5f, y); }
    float top = f.y - 126.f * s;
    line(t, V(f.x - 70.f * s, top), V(f.x + 28.f * s, top), 4.f * s, y);
    rect(t, f.x + 12.f * s, top + 2.f, 16.f * s, 12.f * s, sf::Color(120, 124, 150), ink(), 1.5f);
    line(t, V(f.x - 40.f * s, top), V(f.x - 40.f * s, top + 46.f * s), 1.2f, sf::Color(230, 230, 245));
    rect(t, f.x - 52.f * s, top + 46.f * s, 24.f * s, 5.f * s, sf::Color(150, 156, 182), ink(), 1.5f);
    glow(t, V(f.x - 70.f * s, top - 2.f), 14.f * s, sf::Color(255, 70, 60, 180));
}
void hangar(sf::RenderTarget& t, V f, float s) {
    shadow(t, V(f.x + 14.f * s, f.y), 70.f * s, 20.f * s);
    ell(t, V(f.x, f.y - 6.f * s), 40.f * s, 34.f * s, sf::Color(120, 124, 156), ink(), 2.5f);
    rect(t, f.x - 40.f * s, f.y - 6.f * s, 80.f * s, 8.f * s, sf::Color(96, 100, 132), ink(), 2.f);
    rect(t, f.x - 14.f * s, f.y - 22.f * s, 28.f * s, 24.f * s, sf::Color(255, 226, 150), ink(), 2.f);
    for (int i = 1; i < 4; ++i) rect(t, f.x - 14.f * s + (float)i * 7.f * s, f.y - 22.f * s, 1.5f, 24.f * s, ink(), sf::Color(0, 0, 0, 0));
}
void plane(sf::RenderTarget& t, V f, float s) {
    shadow(t, V(f.x + 10.f * s, f.y), 64.f * s, 16.f * s);
    rect(t, f.x - 34.f * s, f.y - 16.f * s, 68.f * s, 12.f * s, sf::Color(244, 244, 252), ink(), 2.f);
    V nose[3] = {V(f.x + 34.f * s, f.y - 16.f * s), V(f.x + 34.f * s, f.y - 4.f * s), V(f.x + 46.f * s, f.y - 9.f * s)};
    poly(t, nose, 3, sf::Color(244, 244, 252), 2.f);
    V fin[4] = {V(f.x - 34.f * s, f.y - 16.f * s), V(f.x - 42.f * s, f.y - 34.f * s), V(f.x - 28.f * s, f.y - 34.f * s), V(f.x - 20.f * s, f.y - 16.f * s)};
    poly(t, fin, 4, sf::Color(226, 60, 60), 2.f);
    V wing[4] = {V(f.x - 6.f * s, f.y - 4.f * s), V(f.x + 12.f * s, f.y - 4.f * s), V(f.x + 2.f * s, f.y + 8.f * s), V(f.x - 16.f * s, f.y + 8.f * s)};
    poly(t, wing, 4, sf::Color(206, 210, 232), 2.f);
    for (int i = 0; i < 7; ++i) rect(t, f.x - 26.f * s + (float)i * 8.f * s, f.y - 14.f * s, 3.f * s, 3.f * s, sf::Color(90, 130, 200), sf::Color(0, 0, 0, 0));
}
void rock(sf::RenderTarget& t, V f, float s, int seed) {
    shadow(t, f, 26.f * s, 12.f * s);
    ell(t, V(f.x, f.y - 8.f * s), (12.f + 6.f * hash01(seed)) * s, (8.f + 4.f * hash01(seed + 1)) * s, sf::Color(96, 92, 122), ink(), 2.f);
    ell(t, V(f.x - 3.f * s, f.y - 11.f * s), 6.f * s, 3.f * s, sf::Color(130, 126, 158));
}
void lantern(sf::RenderTarget& t, V f, float s) {
    shadow(t, f, 6.f * s, 4.f * s);
    rect(t, f.x - 1.5f, f.y - 30.f * s, 3.f, 30.f * s, sf::Color(80, 60, 50), ink(), 1.f);
    glow(t, V(f.x, f.y - 32.f * s), 30.f * s, sf::Color(255, 190, 90, 150));
    rect(t, f.x - 4.f * s, f.y - 38.f * s, 8.f * s, 10.f * s, sf::Color(255, 214, 120), ink(), 1.5f);
}
void barrel(sf::RenderTarget& t, V f, float s) {
    shadow(t, f, 14.f * s, 8.f * s);
    rect(t, f.x - 6.f * s, f.y - 14.f * s, 12.f * s, 14.f * s, sf::Color(170, 70, 60), ink(), 1.5f);
    rect(t, f.x - 6.f * s, f.y - 9.f * s, 12.f * s, 2.f, sf::Color(240, 220, 200), sf::Color(0, 0, 0, 0));
}

struct Sky { sf::Color top, bottom, sil; };
Sky skyOfAct(int act) {
    switch (act) {
        case 2: return {sf::Color(34, 16, 40), sf::Color(150, 56, 72), sf::Color(48, 24, 52)};
        case 3: return {sf::Color(12, 22, 44), sf::Color(44, 84, 120), sf::Color(22, 36, 64)};
        case 4: return {sf::Color(34, 22, 44), sf::Color(176, 104, 74), sf::Color(54, 36, 56)};
        case 5: return {sf::Color(70, 64, 130), sf::Color(255, 176, 112), sf::Color(70, 52, 90)};
        default: return {sf::Color(14, 14, 44), sf::Color(56, 46, 104), sf::Color(26, 24, 58)};
    }
}
sf::Color groundOf(int act) {
    switch (act) {
        case 2: return sf::Color(58, 58, 82);
        case 3: return sf::Color(70, 56, 70);
        case 4: return sf::Color(98, 80, 78);
        case 5: return sf::Color(86, 88, 112);
        default: return sf::Color(52, 54, 80);
    }
}
}  // namespace

static void dioramaBackdrop(sf::RenderTarget& t, const Fonts& fonts, const Level& level, sf::FloatRect a, double time) {
    const Graph& g = level.graph();
    const int act = level.def.act;
    const Sky sky = skyOfAct(act);
    const sf::FloatRect ga(a.left, a.top, a.width, a.height - 34.f);                // the rectangle the graph is laid out in (the canvas minus the legend row)
    const float hy = a.top + (act == 3 ? 56.f : 92.f);
    ViewClip clip(t, a);
    vgrad(t, a.left, a.top, a.width, hy - a.top, sky.top, sky.bottom);                                          // sky
    if (act == 5) glow(t, V(a.left + a.width * 0.82f, hy), 150.f, sf::Color(255, 190, 110, 160));
    for (float x = a.left - 10.f; x < a.left + a.width; ) {                                                   // the far skyline: the world goes on behind the map
        float bw = 22.f + 36.f * hash01((int)x + act), bh = 14.f + 50.f * hash01((int)x * 3 + act);
        rect(t, x, hy - bh, bw, bh + 2.f, mixc(sky.sil, sky.bottom, 0.25f), ink(), 1.5f);
        for (int w = 0; w < 4; ++w) if (hash01((int)x + w * 17) > 0.45f) rect(t, x + 4.f + (float)(w % 2) * 9.f, hy - bh + 6.f + (float)(w / 2) * 12.f, 4.f, 5.f, sf::Color(255, 222, 140), sf::Color(0, 0, 0, 0));
        x += bw + 4.f;
    }
    (void)fonts; (void)time;
    if (act != 3) {
        // the ground plane: the same surface carries the roads, the pads of the vertices and every prop
        sf::Color gc = groundOf(act);
        vgrad(t, a.left, hy, a.width, a.top + a.height - hy, mixc(gc, sky.bottom, 0.22f), mixc(gc, sf::Color(0, 0, 0), 0.3f));
        for (int i = 0; i < 9; ++i) {                                                                           // paving lines getting further apart towards the viewer
            float k = (float)(i + 1) / 9.f, y = hy + (a.top + a.height - hy) * k * k;
            rect(t, a.left, y, a.width, 1.5f, sf::Color(0, 0, 0, 40), sf::Color(0, 0, 0, 0));
        }
        if (act == 5) {                                                                                         // a runway band with painted marks
            rect(t, a.left, a.top + a.height - 64.f, a.width, 44.f, sf::Color(52, 54, 76), sf::Color(0, 0, 0, 0));
            for (float x = a.left + 10.f; x < a.left + a.width; x += 60.f) rect(t, x, a.top + a.height - 44.f, 32.f, 4.f, sf::Color(240, 240, 250), sf::Color(0, 0, 0, 0));
        }
    } else {
        // underground: a street surface on top, then earth in layers, with the roots of the city above
        rect(t, a.left, hy - 6.f, a.width, 8.f, sf::Color(96, 98, 128), ink(), 2.f);
        const sf::Color layers[4] = {sf::Color(84, 64, 78), sf::Color(72, 56, 72), sf::Color(62, 50, 68), sf::Color(48, 40, 58)};
        for (int i = 0; i < 4; ++i) {
            float y0 = hy + 2.f + (a.top + a.height - hy) * (float)i / 4.f;
            vgrad(t, a.left, y0, a.width, (a.top + a.height - hy) / 4.f + 2.f, layers[i], mixc(layers[i], sf::Color(0, 0, 0), 0.2f));
            for (int k = 0; k < 18; ++k) ell(t, V(a.left + hash01(i * 40 + k) * a.width, y0 + 8.f + hash01(i * 40 + k + 9) * 80.f), 6.f + 12.f * hash01(k), 3.f + 5.f * hash01(k + 3), sf::Color(0, 0, 0, 34));
        }
        for (int e = 0; e < g.edgeCount(); ++e) {                                                                // the dug tunnels under the roads, with timber supports
            V p, q;
            GraphRenderer::edgeEnds(g, e, ga, p, q);
            line(t, p, q, 46.f, sf::Color(10, 8, 22));
            line(t, p, q, 38.f, sf::Color(26, 22, 44));
            V d = q - p; float len = std::sqrt(d.x * d.x + d.y * d.y);
            if (len > 1.f) for (float u = 16.f; u < len - 10.f; u += 44.f) { V c = p + d / len * u, n(-d.y / len, d.x / len); line(t, c - n * 23.f, c + n * 23.f, 5.f, sf::Color(120, 86, 56)); }
        }
    }
    // pads and shadows under the vertex buildings: the graph stands on this ground
    for (int v = 0; v < g.vertexCount(); ++v) {
        V c = GraphRenderer::vertexPos(g, v, ga);
        if (act == 3) { ell(t, V(c.x, c.y + 8.f), 54.f, 36.f, sf::Color(10, 8, 22), sf::Color(120, 86, 56), 3.f); ell(t, V(c.x, c.y + 8.f), 46.f, 29.f, sf::Color(30, 26, 52)); }
        else { ell(t, V(c.x + 8.f, c.y + 22.f), 46.f, 17.f, sf::Color(0, 0, 0, 80)); ell(t, V(c.x, c.y + 18.f), 42.f, 16.f, mixc(groundOf(act), sf::Color(255, 255, 255), 0.18f), ink(), 2.f); }
    }
    // props placed on free ground, row by row from far to near so nearer ones overlap further ones
    int placed = 0;                                                                                              // few props, so the picture stays calm and the graph stays easy to read
    for (float py = hy + 34.f; py < a.top + a.height - 12.f; py += 54.f) {
        for (float px = a.left + 28.f; px < a.left + a.width - 20.f; px += 72.f) {
            int seed = (int)(px * 7.f + py * 13.f) + act * 101;
            V f(px + (hash01(seed) - 0.5f) * 30.f, py + (hash01(seed + 5) - 0.5f) * 18.f);
            bool free = true;
            for (int v = 0; v < g.vertexCount() && free; ++v) { V c = GraphRenderer::vertexPos(g, v, ga); if (std::fabs(f.x - c.x) < 70.f && f.y > c.y - 70.f && f.y < c.y + 56.f) free = false; }
            for (int e = 0; e < g.edgeCount() && free; ++e) { V p, q; GraphRenderer::edgeEnds(g, e, ga, p, q); V mid((f.x), (f.y - 14.f)); if (distSeg(f, p, q) < 36.f || distSeg(mid, p, q) < 36.f) free = false; }
            if (f.y > a.top + a.height - 44.f) free = false;                                                       // keep the legend row clear
            if (!free || hash01(seed + 9) < 0.55f || placed >= 12) continue;
            ++placed;
            float pick = hash01(seed + 3);
            float sc = 0.8f + 0.4f * hash01(seed + 7);
            if (act == 1) { if (pick < 0.3f) tree(t, f, sc); else if (pick < 0.6f) block(t, f, 34.f + 18.f * hash01(seed), 40.f + 36.f * hash01(seed + 1), seed, sf::Color(88, 92, 140)); else if (pick < 0.8f) lamp(t, f, sc); else car(t, f, sc, sf::Color(90 + (int)(100 * hash01(seed)), 90, 160), false, time); }
            else if (act == 2) { if (pick < 0.25f) block(t, f, 36.f + 16.f * hash01(seed), 40.f + 30.f * hash01(seed + 1), seed, sf::Color(120, 76, 92)); else if (pick < 0.45f) car(t, f, sc * 0.9f, sf::Color(236, 238, 250), true, time + hash01(seed) * 3.0); else if (pick < 0.75f) lamp(t, f, sc); else if (pick < 0.9f) cone(t, f, sc); else tree(t, f, sc * 0.9f); }
            else if (act == 3) { if (pick < 0.4f) rock(t, f, sc, seed); else if (pick < 0.65f) lantern(t, f, sc); else if (pick < 0.85f) crate(t, f, sc); else barrel(t, f, sc); }
            else if (act == 4) { if (pick < 0.28f) container(t, f, sc, sf::Color(200 - (int)(80 * hash01(seed)), 90 + (int)(60 * hash01(seed + 2)), 70)); else if (pick < 0.5f) crate(t, f, sc); else if (pick < 0.65f) crane(t, f, sc * 0.8f); else if (pick < 0.85f) cone(t, f, sc); else lamp(t, f, sc); }
            else { if (pick < 0.2f) hangar(t, f, sc * 0.7f); else if (pick < 0.4f) plane(t, f, sc * 0.75f); else if (pick < 0.7f) lamp(t, f, sc); else if (pick < 0.85f) cone(t, f, sc); else car(t, f, sc, sf::Color(240, 170, 40), false, time); }
        }
    }
}

static void patrols(sf::RenderTarget& t, const Level& level, sf::FloatRect a, double time) {
    const Graph& g = level.graph();
    if (g.edgeCount() == 0) return;
    const int act = level.def.act;
    const int kind = act == 1 ? Patrol::Guard : act == 2 ? Patrol::Cop : act == 3 ? Patrol::Robot : act == 4 ? Patrol::Soldier : Patrol::Soldier;
    const sf::FloatRect ga(a.left, a.top, a.width, a.height - 34.f);
    const int n = g.edgeCount() < 2 ? g.edgeCount() : 2;
    for (int i = 0; i < n; ++i) {
        int e = (int)(hash01(level.def.order * 11 + act * 7 + i * 31) * (float)g.edgeCount()) % g.edgeCount();
        V p, q;
        GraphRenderer::edgeEnds(g, e, ga, p, q);
        V d = q - p; float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (len < 60.f) continue;
        float ph = hash01(i * 13 + act) * 6.28f, w = (float)std::sin(time * (0.35 + 0.08 * i) + ph);
        float u = 0.5f + 0.2f * w;                                              // stay in the middle of the road, away from the vertex labels
        V n2(-d.y / len, d.x / len);
        V pos = p + d * u + n2 * 20.f;
        float dir = (float)std::cos(time * (0.35 + 0.08 * i) + ph) * (d.x >= 0.f ? 1.f : -1.f);
        Patrol::draw(t, kind, V(pos.x, pos.y + 14.f), 0.55f, time + (double)i, dir >= 0.f ? 1 : -1);
    }
}

void PlayScene::backdrop(sf::RenderTarget& t, const Fonts& fonts, const Level& level, sf::FloatRect area, double time) {
    dioramaBackdrop(t, fonts, level, area, time);
}

void PlayScene::front(sf::RenderTarget& t, const Fonts& fonts, const Level& level, sf::FloatRect area, double time) {
    (void)fonts;
    ViewClip clip(t, area);
    patrols(t, level, area, time);
    // soft dark corners: the picture is lit in the middle, where the graph is
    for (int i = 0; i < 4; ++i) {
        float k = 70.f;
        sf::VertexArray va(sf::Quads, 4);
        if (i == 0) { va[0] = sf::Vertex(V(area.left, area.top), sf::Color(0, 0, 10, 110)); va[1] = sf::Vertex(V(area.left + area.width, area.top), sf::Color(0, 0, 10, 110)); va[2] = sf::Vertex(V(area.left + area.width, area.top + k), sf::Color(0, 0, 10, 0)); va[3] = sf::Vertex(V(area.left, area.top + k), sf::Color(0, 0, 10, 0)); }
        else if (i == 1) { va[0] = sf::Vertex(V(area.left, area.top + area.height - k), sf::Color(0, 0, 10, 0)); va[1] = sf::Vertex(V(area.left + area.width, area.top + area.height - k), sf::Color(0, 0, 10, 0)); va[2] = sf::Vertex(V(area.left + area.width, area.top + area.height), sf::Color(0, 0, 10, 130)); va[3] = sf::Vertex(V(area.left, area.top + area.height), sf::Color(0, 0, 10, 130)); }
        else if (i == 2) { va[0] = sf::Vertex(V(area.left, area.top), sf::Color(0, 0, 10, 100)); va[1] = sf::Vertex(V(area.left + k, area.top), sf::Color(0, 0, 10, 0)); va[2] = sf::Vertex(V(area.left + k, area.top + area.height), sf::Color(0, 0, 10, 0)); va[3] = sf::Vertex(V(area.left, area.top + area.height), sf::Color(0, 0, 10, 100)); }
        else { va[0] = sf::Vertex(V(area.left + area.width - k, area.top), sf::Color(0, 0, 10, 0)); va[1] = sf::Vertex(V(area.left + area.width, area.top), sf::Color(0, 0, 10, 100)); va[2] = sf::Vertex(V(area.left + area.width, area.top + area.height), sf::Color(0, 0, 10, 100)); va[3] = sf::Vertex(V(area.left + area.width - k, area.top + area.height), sf::Color(0, 0, 10, 0)); }
        t.draw(va);
    }
}
