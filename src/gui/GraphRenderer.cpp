#include "GraphRenderer.h"
#include <cmath>
#include "Theme.h"

namespace {

struct Maths { static constexpr float Pi = 3.14159265f; };      // a named constant instead of a global variable

float scaleOf(sf::FloatRect a) {
    float sx = a.width / 1000.f, sy = a.height / 600.f;
    return sx < sy ? sx : sy;
}

// line of a given thickness as a rotated rectangle
void thickLine(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float th, sf::Color c) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 0.5f) return;
    sf::RectangleShape r(sf::Vector2f(len, th));
    r.setOrigin(0.f, th / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(dy, dx) * 180.f / Maths::Pi);
    r.setFillColor(c);
    t.draw(r);
}

void dashedLine(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float th, sf::Color c) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.f) return;
    float ux = dx / len, uy = dy / len;
    for (float s = 0.f; s < len; s += 16.f) {
        float e = s + 9.f < len ? s + 9.f : len;
        thickLine(t, sf::Vector2f(a.x + ux * s, a.y + uy * s), sf::Vector2f(a.x + ux * e, a.y + uy * e), th, c);
    }
}

void arrowHead(sf::RenderTarget& t, sf::Vector2f tip, sf::Vector2f from, float size, sf::Color fill) {
    float dx = tip.x - from.x, dy = tip.y - from.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.f) return;
    float ux = dx / len, uy = dy / len;
    sf::Vector2f base(tip.x - ux * size, tip.y - uy * size);
    sf::Vector2f l(base.x - uy * size * 0.55f, base.y + ux * size * 0.55f);
    sf::Vector2f r(base.x + uy * size * 0.55f, base.y - ux * size * 0.55f);
    sf::ConvexShape s(3);
    s.setPoint(0, tip);
    s.setPoint(1, l);
    s.setPoint(2, r);
    s.setFillColor(fill);
    s.setOutlineThickness(1.5f);
    s.setOutlineColor(Theme::Ink());
    t.draw(s);
}

// Which of the edges joining the same two vertices is this one (rank) and how many there are.
void siblings(const Graph& g, int e, int& rank, int& count) {
    rank = 0;
    count = 0;
    const Edge& me = g.edge(e);
    for (int i = 0; i < g.edgeCount(); ++i) {
        const Edge& o = g.edge(i);
        bool same = (o.from == me.from && o.to == me.to) || (o.from == me.to && o.to == me.from);
        if (!same) continue;
        if (i < e) ++rank;
        ++count;
    }
}

float distToSegment(sf::Vector2f p, sf::Vector2f a, sf::Vector2f b) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float l2 = dx * dx + dy * dy;
    float u = l2 < 0.0001f ? 0.f : ((p.x - a.x) * dx + (p.y - a.y) * dy) / l2;
    if (u < 0.f) u = 0.f;
    if (u > 1.f) u = 1.f;
    float qx = a.x + u * dx - p.x, qy = a.y + u * dy - p.y;
    return std::sqrt(qx * qx + qy * qy);
}

void chip(sf::RenderTarget& t, const Fonts& f, sf::Vector2f c, const std::string& s, sf::Color fill, sf::Color textColor, unsigned size = 14) {
    float w = textWidth(f.symbols, s, size) + 12.f;
    if (w < 22.f) w = 22.f;
    drawRoundRect(t, sf::FloatRect(c.x - w / 2.f, c.y - 11.f, w, 22.f), 9.f, fill, Theme::Ink(), 2.f);
    drawText(t, f.symbols, s, c.x, c.y - 10.f, size, textColor, true);
}


sf::Color asphalt() { return sf::Color(58, 58, 70); }

void box(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, float edge = 2.5f) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setPosition(x, y);
    r.setFillColor(fill);
    if (edge > 0.f) { r.setOutlineThickness(edge); r.setOutlineColor(Theme::Ink()); }
    t.draw(r);
}

void dot(sf::RenderTarget& t, float x, float y, float r, sf::Color fill, float edge = 0.f) {
    sf::CircleShape c(r, 20);
    c.setOrigin(r, r);
    c.setPosition(x, y);
    c.setFillColor(fill);
    if (edge > 0.f) { c.setOutlineThickness(edge); c.setOutlineColor(Theme::Ink()); }
    t.draw(c);
}

void tri(sf::RenderTarget& t, sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, sf::Color fill) {
    sf::ConvexShape s(3);
    s.setPoint(0, p0);
    s.setPoint(1, p1);
    s.setPoint(2, p2);
    s.setFillColor(fill);
    s.setOutlineThickness(2.5f);
    s.setOutlineColor(Theme::Ink());
    t.draw(s);
}

// a line shifted sideways by `off` (used for the double line of frontier / selected roads)
void sideLine(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float off, float th, sf::Color c) {
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.f) return;
    float nx = -dy / len * off, ny = dx / len * off;
    thickLine(t, sf::Vector2f(a.x + nx, a.y + ny), sf::Vector2f(b.x + nx, b.y + ny), th, c);
}

// A road: dark kerb, asphalt, centre line.  Colour AND a second cue per mark:
//   none = yellow dashes, current = pulsing gold halo + solid line, frontier / selected = double line, visited = dashes + footprints,
//   accepted = green glow + solid line, rejected = broken asphalt + red line (roadblock cones are added by the caller).
void road(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, int m, bool hover, double time) {
    sf::Color col = Theme::markColor(m);
    float w = (m == Mark::Accepted || m == Mark::Current) ? 16.f : 13.f;
    float len = std::sqrt((b.x - a.x) * (b.x - a.x) + (b.y - a.y) * (b.y - a.y));
    if (len < 1.f) return;
    if (m == Mark::Current) {
        float pulse = 0.5f + 0.5f * (float)std::sin(time * 5.0);
        thickLine(t, a, b, w + 10.f + 5.f * pulse, withAlpha(col, 0.30f));
    }
    if (m == Mark::Accepted) thickLine(t, a, b, w + 14.f, withAlpha(col, 0.35f));
    if (hover) thickLine(t, a, b, w + 9.f, withAlpha(Theme::Moon(), 0.30f));
    if (m == Mark::Rejected) {
        dashedLine(t, a, b, w + 4.f, Theme::Ink());
        dashedLine(t, a, b, w, asphalt());
        thickLine(t, a, b, 3.f, col);                         // the road is "closed": a thin red line across the gaps
        return;
    }
    thickLine(t, a, b, w + 4.f, Theme::Ink());
    thickLine(t, a, b, w, asphalt());
    if (m == Mark::Frontier || m == Mark::Selected) {
        sideLine(t, a, b, -3.5f, 2.2f, col);
        sideLine(t, a, b, 3.5f, 2.2f, col);
    } else if (m == Mark::Current || m == Mark::Accepted) {
        thickLine(t, a, b, 4.f, col);
    } else if (m == Mark::Visited) {
        dashedLine(t, a, b, 3.f, col);
        float ux = (b.x - a.x) / len, uy = (b.y - a.y) / len;
        int k = 0;
        for (float d = 14.f; d < len - 8.f; d += 24.f, ++k) {                    // footprints, left / right foot alternating
            float side = (k % 2 == 0) ? -3.6f : 3.6f;
            dot(t, a.x + ux * d - uy * side, a.y + uy * d + ux * side, 2.3f, sf::Color(205, 245, 238));
        }
    } else {
        dashedLine(t, a, b, 2.5f, sf::Color(232, 200, 84, 210));
    }
}

void cone(sf::RenderTarget& t, sf::Vector2f p) {
    box(t, p.x - 10.f, p.y - 1.f, 20.f, 4.f, Theme::Ink(), 0.f);
    tri(t, sf::Vector2f(p.x, p.y - 18.f), sf::Vector2f(p.x - 8.f, p.y), sf::Vector2f(p.x + 8.f, p.y), sf::Color(255, 140, 40));
    box(t, p.x - 4.f, p.y - 10.f, 8.f, 3.f, sf::Color(250, 250, 250), 0.f);
}

struct SignStyle { static constexpr int Speed = 0, Toll = 1, Refund = 2, Plain = 3; };

int signStyle(const std::string& levelType, const std::string& badge) {
    if (badge.find('/') != std::string::npos) return SignStyle::Plain;          // flow / capacity
    if (levelType == "bellmanford") return (!badge.empty() && badge[0] == '-') ? SignStyle::Refund : SignStyle::Toll;
    return SignStyle::Speed;                                                     // time / cost
}

// Edge weight on a small road sign: speed-limit circle (time / cost), toll booth ($ + barrier), refund (green + coin), plain panel.
void weightSign(sf::RenderTarget& t, const Fonts& f, sf::Vector2f c, const std::string& badge, int style) {
    float tw = textWidth(f.symbols, badge, 14);
    if (style == SignStyle::Speed) {
        float r = tw / 2.f + 8.f;
        if (r < 16.f) r = 16.f;
        dot(t, c.x, c.y, r + 2.f, Theme::Ink());
        dot(t, c.x, c.y, r, sf::Color(226, 52, 48));
        dot(t, c.x, c.y, r - 3.5f, sf::Color(250, 248, 240));
        drawText(t, f.symbols, badge, c.x, c.y - 10.f, 14, Theme::Ink(), true);
    } else if (style == SignStyle::Toll) {
        std::string s = "$" + badge;
        float w = textWidth(f.symbols, s, 14) + 16.f;
        if (w < 38.f) w = 38.f;
        for (int k = 0; k < 4; ++k)            // red / white striped barrier arm above the sign
            box(t, c.x - w / 2.f + k * (w / 4.f), c.y - 21.f, w / 4.f, 6.f, (k % 2 == 0) ? sf::Color(226, 52, 48) : sf::Color(250, 250, 250), 1.5f);
        drawRoundRect(t, sf::FloatRect(c.x - w / 2.f, c.y - 13.f, w, 25.f), 5.f, sf::Color(40, 92, 176), Theme::Ink(), 2.f);
        drawText(t, f.symbols, s, c.x, c.y - 10.f, 14, sf::Color(250, 250, 250), true);
    } else if (style == SignStyle::Refund) {
        float w = tw + 16.f + 20.f;
        drawRoundRect(t, sf::FloatRect(c.x - w / 2.f, c.y - 13.f, w, 25.f), 8.f, sf::Color(48, 156, 84), Theme::Ink(), 2.f);
        dot(t, c.x - w / 2.f + 14.f, c.y, 7.f, Theme::Gold(), 2.f);                     // coin = money back
        dot(t, c.x - w / 2.f + 14.f, c.y, 2.5f, sf::Color(214, 150, 20));
        drawText(t, f.symbols, badge, c.x + 10.f, c.y - 10.f, 14, sf::Color(250, 250, 250), true);
    } else {
        float w = tw + 14.f;
        if (w < 30.f) w = 30.f;
        drawRoundRect(t, sf::FloatRect(c.x - w / 2.f, c.y - 12.f, w, 24.f), 5.f, sf::Color(34, 110, 80), Theme::Ink(), 2.f);
        drawRoundRect(t, sf::FloatRect(c.x - w / 2.f + 3.f, c.y - 9.f, w - 6.f, 18.f), 3.f, sf::Color::Transparent, sf::Color(250, 250, 250), 1.5f);
        drawText(t, f.symbols, badge, c.x, c.y - 10.f, 14, sf::Color(250, 250, 250), true);
    }
}

// A landmark building on the vertex.  The body takes the mark colour (cue 1); glyph chip, inner outline for frontier / selected and
// the window lights are the extra cues.  kind: 0 bank (the VAULT), 1 hotel, 2 warehouse, 3 office tower, 4 shop, 5 control tower (AIRFIELD).
void building(sf::RenderTarget& t, sf::Vector2f c, int kind, int m, double time) {
    sf::Color col = Theme::markColor(m);
    sf::Color dark = darken(col, 0.35f);
    sf::Color win = (m == Mark::Visited || m == Mark::Accepted || m == Mark::Current) ? sf::Color(255, 232, 140) : darken(col, 0.5f);
    float x = c.x, y = c.y;
    if (kind == 0) {            // bank: pediment, coin, steps
        box(t, x - 22.f, y + 20.f, 44.f, 5.f, dark);
        box(t, x - 19.f, y - 16.f, 38.f, 36.f, col);
        tri(t, sf::Vector2f(x - 23.f, y - 16.f), sf::Vector2f(x, y - 33.f), sf::Vector2f(x + 23.f, y - 16.f), dark);
        dot(t, x, y - 22.f, 4.f, Theme::Gold(), 1.5f);
    } else if (kind == 1) {     // hotel: tall, rooftop sign, window row
        box(t, x - 17.f, y - 20.f, 34.f, 40.f, col);
        box(t, x - 10.f, y - 29.f, 20.f, 9.f, Theme::Gold(), 2.f);
        for (int k = 0; k < 3; ++k) box(t, x - 12.f + k * 9.f, y - 15.f, 6.f, 5.f, win, 0.f);
    } else if (kind == 2) {     // warehouse: wide, saw-tooth roof
        box(t, x - 22.f, y - 10.f, 44.f, 30.f, col);
        tri(t, sf::Vector2f(x - 22.f, y - 10.f), sf::Vector2f(x - 22.f, y - 23.f), sf::Vector2f(x, y - 10.f), dark);
        tri(t, sf::Vector2f(x, y - 10.f), sf::Vector2f(x, y - 23.f), sf::Vector2f(x + 22.f, y - 10.f), dark);
        box(t, x - 21.f, y + 16.f, 6.f, 4.f, dark, 0.f);
    } else if (kind == 3) {     // office tower: antenna with a blinking light
        box(t, x - 14.f, y - 24.f, 28.f, 44.f, col);
        thickLine(t, sf::Vector2f(x, y - 24.f), sf::Vector2f(x, y - 38.f), 2.5f, Theme::Ink());
        dot(t, x, y - 39.f, 3.5f, std::fmod(time, 1.2) < 0.6 ? sf::Color(255, 70, 60) : sf::Color(120, 30, 30), 1.5f);
        for (int k = 0; k < 2; ++k) box(t, x - 8.f + k * 10.f, y - 19.f, 6.f, 5.f, win, 0.f);
    } else if (kind == 4) {     // shop: striped awning
        box(t, x - 18.f, y - 12.f, 36.f, 32.f, col);
        for (int k = 0; k < 4; ++k) box(t, x - 18.f + k * 9.f, y - 19.f, 9.f, 8.f, (k % 2 == 0) ? sf::Color(250, 250, 250) : sf::Color(226, 70, 60), 1.5f);
    } else {                    // control tower: glass cab on a shaft, rotating beacon
        box(t, x - 19.f, y + 2.f, 38.f, 18.f, col);
        box(t, x - 5.f, y - 12.f, 10.f, 15.f, sf::Color(196, 200, 212));
        box(t, x - 17.f, y - 27.f, 34.f, 15.f, sf::Color(130, 200, 236));
        box(t, x - 19.f, y - 29.f, 38.f, 4.f, dark);
        float bx = x + 8.f * (float)std::sin(time * 4.0);
        dot(t, bx, y - 34.f, 3.f, Theme::Gold(), 1.5f);
    }
    if (m == Mark::Frontier || m == Mark::Selected) {          // second cue: inner outline on the body
        sf::RectangleShape in(sf::Vector2f(28.f, 22.f));
        in.setPosition(x - 14.f, y - 2.f);
        in.setFillColor(sf::Color::Transparent);
        in.setOutlineThickness(2.f);
        in.setOutlineColor(Theme::Ink());
        t.draw(in);
    }
}

}  // namespace

sf::Vector2f GraphRenderer::vertexPos(const Graph& g, int v, sf::FloatRect area) {
    float s = scaleOf(area);
    float ox = area.left + (area.width - 1000.f * s) / 2.f;
    float oy = area.top + (area.height - 600.f * s) / 2.f;
    return sf::Vector2f(ox + g.vertex(v).x * s, oy + g.vertex(v).y * s);
}

void GraphRenderer::edgeEnds(const Graph& g, int e, sf::FloatRect area, sf::Vector2f& a, sf::Vector2f& b) {
    const Edge& ed = g.edge(e);
    a = vertexPos(g, ed.from, area);
    b = vertexPos(g, ed.to, area);
    int rank, count;
    siblings(g, e, rank, count);
    float dx = b.x - a.x, dy = b.y - a.y;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 1.f) return;
    float ux = dx / len, uy = dy / len;
    // normal measured from the lower-id vertex so that antiparallel edges separate instead of overlapping
    float nx = -uy, ny = ux;
    if (ed.from > ed.to) { nx = -nx; ny = -ny; }
    float off = (count > 1) ? ((float)rank - (float)(count - 1) / 2.f) * 30.f : 0.f;
    a.x += nx * off; a.y += ny * off;
    b.x += nx * off; b.y += ny * off;
    // stop at the rim of the vertex discs so arrowheads stay visible
    a.x += ux * kRadius; a.y += uy * kRadius;
    b.x -= ux * kRadius; b.y -= uy * kRadius;
}

int GraphRenderer::hitVertex(const Graph& g, sf::FloatRect area, sf::Vector2f p) {
    int best = -1;
    float bestD = kRadius + 6.f;
    for (int v = 0; v < g.vertexCount(); ++v) {
        sf::Vector2f c = vertexPos(g, v, area);
        float d = std::sqrt((c.x - p.x) * (c.x - p.x) + (c.y - p.y) * (c.y - p.y));
        if (d <= bestD) { bestD = d; best = v; }
    }
    return best;
}

int GraphRenderer::hitEdge(const Graph& g, sf::FloatRect area, sf::Vector2f p) {
    int best = -1;
    float bestD = 11.f;
    for (int e = 0; e < g.edgeCount(); ++e) {
        sf::Vector2f a, b;
        edgeEnds(g, e, area, a, b);
        float d = distToSegment(p, a, b);
        if (d < bestD) { bestD = d; best = e; }
    }
    return best;
}

void GraphRenderer::draw(sf::RenderTarget& t, const Fonts& f, const Level& level, sf::FloatRect area, sf::Vector2f mouse, double time) {
    const Graph& g = level.graph();
    int hoverV = hitVertex(g, area, mouse);
    int hoverE = hoverV < 0 ? hitEdge(g, area, mouse) : -1;

    // ---- roads (all of them first, so a sign is never covered by a later road) -------------------------------------------
    for (int e = 0; e < g.edgeCount(); ++e) {
        int m = level.edgeMark(e);
        sf::Vector2f a, b;
        edgeEnds(g, e, area, a, b);
        road(t, a, b, m, e == hoverE, time);
        if (m == Mark::Rejected) {                                   // roadblock: two cones on the road
            cone(t, sf::Vector2f(a.x + (b.x - a.x) * 0.28f, a.y + (b.y - a.y) * 0.28f + 7.f));
            cone(t, sf::Vector2f(a.x + (b.x - a.x) * 0.72f, a.y + (b.y - a.y) * 0.72f + 7.f));
        }
        if (g.edge(e).directed) arrowHead(t, b, a, 15.f, Theme::markColor(m));
    }

    // ---- road signs (weights) and mark chips ----------------------------------------------------------------------------
    for (int e = 0; e < g.edgeCount(); ++e) {
        int m = level.edgeMark(e);
        sf::Vector2f a, b;
        edgeEnds(g, e, area, a, b);
        sf::Vector2f mid((a.x + b.x) / 2.f, (a.y + b.y) / 2.f);
        std::string badge = level.edgeBadge(e);
        if (!badge.empty()) weightSign(t, f, mid, badge, signStyle(level.def.type, badge));
        std::string glyph = Theme::markGlyph(m);
        if (!glyph.empty() && m != Mark::None)
            chip(t, f, sf::Vector2f(mid.x + (badge.empty() ? 0.f : 30.f), mid.y - (badge.empty() ? 0.f : 16.f)), glyph, Theme::markColor(m), Theme::onMark(m), 13);
    }

    // ---- vertices: landmark buildings -----------------------------------------------------------------------------------
    int start = level.startVertex(), goal = level.goalVertex();
    for (int v = 0; v < g.vertexCount(); ++v) {
        sf::Vector2f c = vertexPos(g, v, area);
        int m = level.vertexMark(v);
        sf::Color col = Theme::markColor(m);
        if (m == Mark::Current) {
            float pulse = 0.5f + 0.5f * (float)std::sin(time * 5.0);
            sf::CircleShape halo(kRadius + 12.f + 4.f * pulse);
            halo.setOrigin(halo.getRadius(), halo.getRadius());
            halo.setPosition(c);
            halo.setFillColor(withAlpha(col, 0.28f));
            t.draw(halo);
        }
        if (v == hoverV) {
            sf::CircleShape h(kRadius + 10.f);
            h.setOrigin(h.getRadius(), h.getRadius());
            h.setPosition(c);
            h.setFillColor(withAlpha(Theme::Moon(), 0.3f));
            t.draw(h);
        }
        int kind = (v == start) ? 0 : (v == goal) ? 5 : 1 + (v % 4);
        building(t, c, kind, m, time);
        float ly = (kind == 5) ? c.y + 3.f : c.y - 7.f;                    // the letter sits on the body (on the plate for the tower)
        drawText(t, f.symbols, g.label(v), c.x, ly, kind == 5 ? 15 : 20, Theme::onMark(m), true);
        std::string glyph = Theme::markGlyph(m);
        if (!glyph.empty()) chip(t, f, sf::Vector2f(c.x + kRadius, c.y - kRadius + 2.f), glyph, col, Theme::onMark(m), 13);
        std::string badge = level.vertexBadge(v);
        if (!badge.empty()) {
            float w = textWidth(f.symbols, badge, 14) + 12.f;
            drawRoundRect(t, sf::FloatRect(c.x - w / 2.f, c.y + kRadius + 6.f, w, 22.f), 9.f, Theme::PanelDeep(), Theme::Gold(), 2.f);
            drawText(t, f.symbols, badge, c.x, c.y + kRadius + 7.f, 14, Theme::Gold(), true);
        }
        if (v == start) {
            drawRoundRect(t, sf::FloatRect(c.x - 34.f, c.y - 58.f, 68.f, 20.f), 8.f, Theme::Red(), Theme::Ink(), 2.f);
            drawText(t, f.symbols, "VAULT", c.x, c.y - 57.f, 13, Theme::Ink(), true);
        }
        if (v == goal) {
            drawRoundRect(t, sf::FloatRect(c.x - 40.f, c.y - 58.f, 80.f, 20.f), 8.f, Theme::Moon(), Theme::Ink(), 2.f);
            drawText(t, f.symbols, "AIRFIELD", c.x, c.y - 57.f, 13, Theme::Ink(), true);
        }
    }
}

void GraphRenderer::drawLegend(sf::RenderTarget& t, const Fonts& f, float x, float y) {
    const int marks[] = {Mark::None, Mark::Current, Mark::Frontier, Mark::Visited, Mark::Accepted, Mark::Rejected};
    float cx = x;
    for (int i = 0; i < 6; ++i) {
        int m = marks[i];
        sf::CircleShape d(7.f);
        d.setOrigin(7.f, 7.f);
        d.setPosition(cx + 7.f, y + 9.f);
        d.setFillColor(Theme::markColor(m));
        d.setOutlineThickness(2.f);
        d.setOutlineColor(Theme::Ink());
        t.draw(d);
        std::string s = std::string(Theme::markWord(m));
        std::string g = Theme::markGlyph(m);
        if (!g.empty()) s += " " + g;
        float w = drawText(t, f.symbols, s, cx + 20.f, y, 13, Theme::Dim());
        cx += 20.f + w + 18.f;
    }
}
