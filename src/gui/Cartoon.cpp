#include "Cartoon.h"
#include <cmath>
#include "../core/Algo.h"
#include "../core/List.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

void circle(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color fill, sf::Color edge = sf::Color::Transparent,
            float th = 0.f, std::size_t points = 30) {
    if (r <= 0.f) return;
    sf::CircleShape s(r, points);
    s.setOrigin(r, r);
    s.setPosition(c);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void rect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color::Transparent,
          float th = 0.f) {
    sf::RectangleShape s(sf::Vector2f(w, h));
    s.setPosition(x, y);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void tri(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Color fill) {
    sf::Vertex v[3] = {sf::Vertex(a, fill), sf::Vertex(b, fill), sf::Vertex(c, fill)};
    t.draw(v, 3, sf::Triangles);
}

// adds an axis-aligned rectangle as two triangles to a vertex batch
void quad(List<sf::Vertex>& out, float x, float y, float w, float h, sf::Color c) {
    sf::Vector2f a(x, y), b(x + w, y), d(x, y + h), e(x + w, y + h);
    out.push_back(sf::Vertex(a, c));
    out.push_back(sf::Vertex(b, c));
    out.push_back(sf::Vertex(d, c));
    out.push_back(sf::Vertex(b, c));
    out.push_back(sf::Vertex(e, c));
    out.push_back(sf::Vertex(d, c));
}

// translucent light/vision cone from `o` pointing at `deg` degrees (0 = right, 90 = down)
void cone(sf::RenderTarget& t, sf::Vector2f o, float deg, float spreadDeg, float len, sf::Color c) {
    const float k = 3.14159265f / 180.f;
    float a0 = (deg - spreadDeg) * k, a1 = (deg + spreadDeg) * k;
    sf::Vertex v[3] = {sf::Vertex(o, c),
                       sf::Vertex(sf::Vector2f(o.x + len * std::cos(a0), o.y + len * std::sin(a0)), withAlpha(c, 0.f)),
                       sf::Vertex(sf::Vector2f(o.x + len * std::cos(a1), o.y + len * std::sin(a1)), withAlpha(c, 0.f))};
    t.draw(v, 3, sf::Triangles);
}

// Wall-mounted security camera that swings back and forth, throwing a red vision cone.
void securityCamera(sf::RenderTarget& t, sf::Vector2f p, float baseDeg, float swingDeg, double time, float phase,
                    float scale, sf::Color coneColor = sf::Color(255, 70, 70, 70)) {
    float ang = baseDeg + swingDeg * (float)std::sin(time * 0.9 + phase);
    cone(t, p, ang, 11.f, 150.f * scale, coneColor);
    sf::Color ink = Theme::Ink();
    rect(t, p.x - 3.f * scale, p.y - 14.f * scale, 6.f * scale, 12.f * scale, sf::Color(70, 74, 110), ink, 1.5f);   // arm
    sf::RectangleShape body(sf::Vector2f(18.f * scale, 10.f * scale));
    body.setOrigin(3.f * scale, 5.f * scale);
    body.setPosition(p);
    body.setRotation(ang);
    body.setFillColor(sf::Color(190, 196, 224));
    body.setOutlineThickness(2.f);
    body.setOutlineColor(ink);
    t.draw(body);
    float rad = ang * 3.14159265f / 180.f;
    bool led = std::sin(time * 4.0 + phase) > 0.0;
    circle(t, sf::Vector2f(p.x + 15.f * scale * std::cos(rad), p.y + 15.f * scale * std::sin(rad)), 3.2f * scale,
           led ? sf::Color(255, 60, 60) : sf::Color(120, 30, 30), ink, 1.5f, 10);
}

// A small night-watch guard strolling along the street with a flashlight (decorative silhouette).
void patrolGuard(sf::RenderTarget& t, float x, float groundY, float scale, double time, int facing) {
    sf::Color ink = Theme::Ink();
    float f = facing < 0 ? -1.f : 1.f;
    float step = (float)std::sin(time * 7.0);
    float bob = 1.5f * scale * std::fabs(step);
    // flashlight beam first (behind the body)
    cone(t, sf::Vector2f(x + f * 14.f * scale, groundY - 24.f * scale - bob), f > 0 ? 8.f : 172.f, 13.f, 130.f * scale,
         sf::Color(255, 240, 160, 70));
    sf::CircleShape sh(13.f * scale, 20);
    sh.setOrigin(13.f * scale, 13.f * scale);
    sh.setScale(1.f, 0.22f);
    sh.setPosition(x, groundY);
    sh.setFillColor(sf::Color(0, 0, 0, 80));
    t.draw(sh);
    rect(t, x - 6.f * scale + step * 3.f * scale, groundY - 14.f * scale, 5.f * scale, 14.f * scale, sf::Color(24, 30, 70), ink, 1.5f);
    rect(t, x + 1.f * scale - step * 3.f * scale, groundY - 14.f * scale, 5.f * scale, 14.f * scale, sf::Color(24, 30, 70), ink, 1.5f);
    drawRoundRect(t, sf::FloatRect(x - 8.f * scale, groundY - 34.f * scale - bob, 16.f * scale, 22.f * scale), 4.f * scale,
                  sf::Color(48, 70, 150), ink, 2.f);
    rect(t, x - 8.f * scale, groundY - 24.f * scale - bob, 16.f * scale, 3.f * scale, sf::Color(255, 200, 61));          // belt
    circle(t, sf::Vector2f(x, groundY - 41.f * scale - bob), 7.f * scale, sf::Color(242, 201, 160), ink, 2.f, 18);
    drawRoundRect(t, sf::FloatRect(x - 8.f * scale, groundY - 50.f * scale - bob, 16.f * scale, 7.f * scale), 2.f,
                  sf::Color(40, 60, 140), ink, 1.5f);
    circle(t, sf::Vector2f(x + f * 14.f * scale, groundY - 24.f * scale - bob), 2.6f * scale, sf::Color(255, 244, 180), ink, 1.f, 10);
}

} // namespace

float drawInkText(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
                  sf::Color fill, float outline, bool centered) {
    sf::Text txt(utf8(s), f, size);
    txt.setFillColor(fill);
    sf::Color ink = Theme::Ink();
    ink.a = fill.a;
    txt.setOutlineColor(ink);
    txt.setOutlineThickness(outline);
    sf::FloatRect b = txt.getLocalBounds();
    if (centered) txt.setOrigin(b.left + b.width / 2.f, 0.f);
    txt.setPosition(x, y);
    t.draw(txt);
    return b.width;
}

void Cartoon::spiky(sf::RenderTarget& t, sf::Vector2f c, float outer, float inner, int points, sf::Color fill,
                    float rotation) {
    if (points < 3 || outer <= 0.f) return;
    float step = 360.f / points;
    for (int k = 0; k < points; ++k) {             // one kite per spike (the shape is not convex)
        float base = (rotation - 90.f + k * step) * 3.14159265f / 180.f;
        float half = step / 2.f * 3.14159265f / 180.f;
        sf::ConvexShape kite(4);
        kite.setPoint(0, c);
        kite.setPoint(1, sf::Vector2f(c.x + inner * std::cos(base - half), c.y + inner * std::sin(base - half)));
        kite.setPoint(2, sf::Vector2f(c.x + outer * std::cos(base), c.y + outer * std::sin(base)));
        kite.setPoint(3, sf::Vector2f(c.x + inner * std::cos(base + half), c.y + inner * std::sin(base + half)));
        kite.setFillColor(fill);
        t.draw(kite);
    }
}

void Cartoon::nightScene(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f size, double time, bool bank) {
    float w = size.x, h = size.y;
    // sky bands (flat, cartoon style)
    rect(t, 0, 0, w, h * 0.42f, Theme::SkyTop());
    rect(t, 0, h * 0.42f, w, h * 0.16f, sf::Color(30, 31, 72));
    // stars
    for (int i = 0; i < 70; ++i) {
        float x = hash01(i) * w, y = hash01(i + 500) * h * 0.55f;
        float tw = 0.35f + 0.65f * (0.5f + 0.5f * (float)std::sin(time * (1.2 + hash01(i + 900) * 2.0) + i * 1.7));
        if (i % 9 == 0) spiky(t, sf::Vector2f(x, y), 5.f, 1.4f, 4, withAlpha(Theme::Moon(), tw), (float)(time * 20.0));
        else circle(t, sf::Vector2f(x, y), i % 3 == 0 ? 1.6f : 1.0f, withAlpha(sf::Color(255, 250, 220), tw), sf::Color::Transparent, 0, 8);
    }
    // crescent moon with a soft halo
    sf::Vector2f m(w - 110.f, 78.f);
    circle(t, m, 58.f, withAlpha(Theme::Moon(), 0.06f));
    circle(t, m, 46.f, withAlpha(Theme::Moon(), 0.06f));
    circle(t, m, 34.f, Theme::Moon(), Theme::Ink(), 3.f, 48);
    circle(t, sf::Vector2f(m.x + 15.f, m.y - 9.f), 30.f, Theme::SkyTop(), sf::Color::Transparent, 0, 48);
    // searchlights sweeping the sky
    for (int k = 0; k < 2; ++k) {
        sf::Vector2f base(w * (k == 0 ? 0.22f : 0.78f), h);
        float ang = (-90.f + 28.f * (float)std::sin(time * 0.45 + k * 2.3)) * 3.14159265f / 180.f;
        float spread = 4.5f * 3.14159265f / 180.f, len = h * 1.25f;
        tri(t, base, sf::Vector2f(base.x + len * std::cos(ang - spread), base.y + len * std::sin(ang - spread)),
            sf::Vector2f(base.x + len * std::cos(ang + spread), base.y + len * std::sin(ang + spread)),
            withAlpha(Theme::Moon(), 0.07f));
    }
    // drifting night clouds lit from above by the moon
    for (int k = 0; k < 4; ++k) {
        float span = w + 320.f;
        float cx = (float)std::fmod(time * (6.0 + k * 2.5) + k * span / 4.0, (double)span) - 160.f;
        float cy = h * (0.10f + 0.09f * k) + 14.f * std::sin((float)time * 0.2f + k);
        for (int b = 0; b < 4; ++b) {
            sf::CircleShape puff(26.f + 10.f * hash01(k * 7 + b), 20);
            puff.setOrigin(puff.getRadius(), puff.getRadius());
            puff.setScale(1.5f, 0.55f);
            puff.setPosition(cx + b * 34.f, cy + (b % 2 ? 6.f : -4.f));
            puff.setFillColor(sf::Color(70, 74, 140, 46));
            t.draw(puff);
        }
    }
    // far skyline (parallax): paler silhouettes that drift slowly behind the main buildings.
    // Buildings are indexed by fixed 150 px cells so nothing pops when the scroll wraps.
    {
        float scroll = (float)(time * 4.0);
        int first = (int)std::floor(scroll / 150.f);
        for (int c = first; c * 150.f - scroll < w + 150.f; ++c) {
            float bw = 70.f + 60.f * hash01(c * 5 + 3), bh = 110.f + 150.f * hash01(c * 5 + 4);
            float bx = c * 150.f - scroll;
            rect(t, bx, h - bh - 20.f, bw, bh + 24.f, sf::Color(36, 38, 88));
            if (hash01(c * 5 + 6) > 0.5f) rect(t, bx + bw * 0.45f, h - bh - 46.f, 3.f, 26.f, sf::Color(36, 38, 88));   // far antenna
        }
    }
    // skyline: buildings with lit windows (deterministic per position, a few flicker)
    List<sf::Vertex> windows;
    float bankW = 230.f, bankX = w * 0.5f - bankW / 2.f;
    float x = -10.f;
    int i = 0;
    while (x < w) {
        float bw = 46.f + 58.f * hash01(i * 3 + 11);
        float bh = 70.f + 150.f * hash01(i * 3 + 12);
        if (bank && x + bw > bankX - 6.f && x < bankX + bankW + 6.f) { x = bankX + bankW + 6.f; ++i; continue; }
        float top = h - bh;
        rect(t, x, top, bw, bh + 4.f, sf::Color(26, 27, 62), Theme::Ink(), 3.f);
        float prop = hash01(i + 77);
        if (prop > 0.82f) {                                   // radio mast with a blinking red light
            rect(t, x + bw * 0.5f - 1.5f, top - 30.f, 3.f, 30.f, Theme::Ink());
            if (std::sin(time * 3.0 + i) > 0.0) circle(t, sf::Vector2f(x + bw * 0.5f, top - 31.f), 3.f, sf::Color(255, 70, 70), Theme::Ink(), 1.f, 10);
        } else if (prop > 0.6f) {                             // chimney
            rect(t, x + bw * 0.6f, top - 14.f, 8.f, 14.f, sf::Color(26, 27, 62), Theme::Ink(), 2.f);
        } else if (prop > 0.42f) {                            // rooftop water tank on legs
            rect(t, x + bw * 0.3f, top - 8.f, 3.f, 8.f, Theme::Ink());
            rect(t, x + bw * 0.3f + 14.f, top - 8.f, 3.f, 8.f, Theme::Ink());
            rect(t, x + bw * 0.3f - 2.f, top - 24.f, 22.f, 16.f, sf::Color(70, 60, 80), Theme::Ink(), 2.f);
            rect(t, x + bw * 0.3f - 4.f, top - 27.f, 26.f, 4.f, sf::Color(96, 82, 100), Theme::Ink(), 2.f);
        }
        for (float wy = top + 10.f; wy < h - 14.f; wy += 18.f)
            for (float wx = x + 8.f; wx < x + bw - 12.f; wx += 14.f) {
                int key = (int)(wx * 7.f + wy * 13.f);
                float on = hash01(key);
                bool flick = on > 0.93f && std::sin(time * 0.7 + key) > 0.6;
                if (on > 0.62f && !flick) quad(windows, wx, wy, 6.f, 8.f, sf::Color(255, 226, 120, 220));
                else quad(windows, wx, wy, 6.f, 8.f, sf::Color(18, 19, 46));
            }
        x += bw + 4.f;
        ++i;
    }
    if (bank) {
        // the bank: steps, columns, pediment and sign
        float bTop = h - 150.f;
        rect(t, bankX, bTop, bankW, 154.f, sf::Color(70, 76, 146), Theme::Ink(), 3.f);
        sf::ConvexShape roof(3);
        roof.setPoint(0, sf::Vector2f(bankX - 14.f, bTop));
        roof.setPoint(1, sf::Vector2f(bankX + bankW + 14.f, bTop));
        roof.setPoint(2, sf::Vector2f(bankX + bankW / 2.f, bTop - 46.f));
        roof.setFillColor(sf::Color(86, 92, 170));
        roof.setOutlineThickness(3.f);
        roof.setOutlineColor(Theme::Ink());
        t.draw(roof);
        rect(t, bankX - 8.f, bTop, bankW + 16.f, 16.f, sf::Color(86, 92, 170), Theme::Ink(), 3.f);
        drawInkText(t, font, "BANK", bankX + bankW / 2.f, bTop - 1.f, 13, Theme::Gold(), 2.f, true);
        for (int c = 0; c < 5; ++c)
            rect(t, bankX + 16.f + c * (bankW - 44.f) / 4.f, bTop + 24.f, 12.f, 110.f, sf::Color(196, 200, 230), Theme::Ink(), 2.5f);
        circle(t, sf::Vector2f(bankX + bankW / 2.f, bTop - 22.f), 9.f, Theme::Gold(), Theme::Ink(), 2.5f);
        rect(t, bankX - 16.f, h - 14.f, bankW + 32.f, 14.f, sf::Color(96, 102, 180), Theme::Ink(), 3.f);
    }
    if (!windows.empty()) t.draw(windows.data(), windows.size(), sf::Triangles);
    if (bank) {
        // laser tripwires across the bank front (pulsing), a scanner sweep, and two security cameras
        float bTop = h - 150.f;
        float lx0 = bankX + 22.f, lx1 = bankX + bankW - 22.f;
        for (int k = 0; k < 4; ++k) {
            float ly = bTop + 40.f + k * 24.f;
            float pulse = 0.45f + 0.35f * (float)std::sin(time * 3.0 + k * 1.3);
            rect(t, lx0, ly - 3.f, lx1 - lx0, 6.f, sf::Color(255, 60, 60, (sf::Uint8)(40 * pulse)));
            rect(t, lx0, ly - 0.75f, lx1 - lx0, 1.5f, sf::Color(255, 120, 120, (sf::Uint8)(255 * pulse)));
        }
        float sweepY = bTop + 28.f + 100.f * (0.5f + 0.5f * (float)std::sin(time * 1.1));
        rect(t, lx0, sweepY - 1.f, lx1 - lx0, 2.f, sf::Color(255, 255, 255, 150));
        securityCamera(t, sf::Vector2f(bankX - 16.f, bTop - 4.f), 150.f, 22.f, time, 0.f, 1.f);
        securityCamera(t, sf::Vector2f(bankX + bankW + 16.f, bTop - 4.f), 30.f, 22.f, time, 2.1f, 1.f);
        // a guard on the night shift, pacing the pavement
        float cyc = (float)std::sin(time * 0.22);
        float gx = w * 0.5f + cyc * w * 0.34f;
        int gface = std::cos(time * 0.22) >= 0.0 ? 1 : -1;
        patrolGuard(t, gx, h - 8.f, 0.85f, time, gface);
    }
    // street
    rect(t, 0, h - 6.f, w, 6.f, sf::Color(17, 18, 44));
}

void Cartoon::robber(sf::RenderTarget& t, sf::Vector2f p, float s, double time, bool walking, int facing, int outfit) {
    sf::Color ink = Theme::Ink();
    // outfit colours (picked per call: no static tables, no global state)
    sf::Color shirt(245, 245, 245), stripe = ink, pants(40, 40, 52), capColor(40, 40, 52);
    switch (outfit) {
        case 1: shirt = sf::Color(214, 58, 58); pants = sf::Color(60, 26, 34); capColor = sf::Color(140, 26, 34); break;                  // crimson
        case 2: shirt = sf::Color(126, 78, 200); stripe = sf::Color(255, 200, 61); pants = sf::Color(44, 30, 80); capColor = sf::Color(86, 48, 150); break;   // royal
        case 3: shirt = sf::Color(255, 208, 90); stripe = sf::Color(150, 98, 30); pants = sf::Color(90, 60, 24); capColor = sf::Color(255, 176, 30); break;   // golden
        default: break;
    }
    float th = 2.5f * s;
    float bob = walking ? 2.f * s * (float)std::fabs(std::sin(time * 9.0)) : 0.f;
    float leg = walking ? (float)std::sin(time * 9.0) * 5.f * s : 0.f;
    float f = facing < 0 ? -1.f : 1.f;
    // shadow
    sf::CircleShape sh(16.f * s, 20);
    sh.setOrigin(16.f * s, 16.f * s);
    sh.setScale(1.f, 0.25f);
    sh.setPosition(p.x, p.y);
    sh.setFillColor(sf::Color(0, 0, 0, 90));
    t.draw(sh);
    // legs
    sf::RectangleShape l1(sf::Vector2f(5.f * s, 14.f * s));
    l1.setOrigin(2.5f * s, 0);
    l1.setPosition(p.x - 5.f * s, p.y - 15.f * s - bob);
    l1.setRotation(leg * 2.f);
    l1.setFillColor(pants);
    l1.setOutlineThickness(1.5f * s);
    l1.setOutlineColor(ink);
    t.draw(l1);
    sf::RectangleShape l2 = l1;
    l2.setPosition(p.x + 5.f * s, p.y - 15.f * s - bob);
    l2.setRotation(-leg * 2.f);
    t.draw(l2);
    // loot bag behind the shoulder
    sf::Vector2f bag(p.x - f * 15.f * s, p.y - 34.f * s - bob);
    circle(t, bag, 11.f * s, sf::Color(201, 163, 106), ink, th);
    rect(t, bag.x - 4.f * s, bag.y - 14.f * s, 8.f * s, 5.f * s, sf::Color(170, 130, 80), ink, 1.5f * s);
    // striped shirt
    float bx = p.x - 11.f * s, by = p.y - 42.f * s - bob;
    drawRoundRect(t, sf::FloatRect(bx, by, 22.f * s, 28.f * s), 6.f * s, shirt, ink, th);
    for (int k = 0; k < 3; ++k) rect(t, bx + 1.f * s, by + (6.f + 8.f * k) * s, 20.f * s, 3.5f * s, stripe);
    // head, beanie, eye mask
    sf::Vector2f h(p.x, p.y - 52.f * s - bob);
    circle(t, h, 11.f * s, sf::Color(242, 201, 160), ink, th);
    sf::ConvexShape cap(4);
    cap.setPoint(0, sf::Vector2f(h.x - 11.5f * s, h.y - 2.f * s));
    cap.setPoint(1, sf::Vector2f(h.x - 8.f * s, h.y - 12.f * s));
    cap.setPoint(2, sf::Vector2f(h.x + 8.f * s, h.y - 12.f * s));
    cap.setPoint(3, sf::Vector2f(h.x + 11.5f * s, h.y - 2.f * s));
    cap.setFillColor(capColor);
    cap.setOutlineThickness(1.5f * s);
    cap.setOutlineColor(ink);
    t.draw(cap);
    rect(t, h.x - 11.f * s, h.y - 3.f * s, 22.f * s, 6.f * s, ink);
    circle(t, sf::Vector2f(h.x + f * 1.f * s - 4.5f * s, h.y), 2.f * s, sf::Color::White, sf::Color::Transparent, 0, 10);
    circle(t, sf::Vector2f(h.x + f * 1.f * s + 4.5f * s, h.y), 2.f * s, sf::Color::White, sf::Color::Transparent, 0, 10);
    // sly grin
    rect(t, h.x - 3.f * s + f * 2.f * s, h.y + 5.f * s, 6.f * s, 1.5f * s, ink);
}

void Cartoon::guard(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f c, float r, float alert, double time) {
    sf::Color ink = Theme::Ink();
    alert = clamp01(alert);
    float shake = alert > 0.85f ? 1.5f * (float)std::sin(time * 40.0) : 0.f;
    c.x += shake;
    circle(t, c, r, sf::Color(242, 201, 160), ink, 2.5f);
    // police cap
    drawRoundRect(t, sf::FloatRect(c.x - r * 1.05f, c.y - r * 1.15f, r * 2.1f, r * 0.75f), 4.f, sf::Color(40, 60, 140), ink, 2.f);
    rect(t, c.x - r * 1.2f, c.y - r * 0.45f, r * 2.4f, r * 0.18f, ink);
    circle(t, sf::Vector2f(c.x, c.y - r * 0.8f), r * 0.18f, Theme::Gold(), ink, 1.5f, 12);
    float ey = c.y + r * 0.05f;
    if (alert < 0.3f) {                                 // asleep
        rect(t, c.x - r * 0.55f, ey, r * 0.35f, 2.f, ink);
        rect(t, c.x + r * 0.2f, ey, r * 0.35f, 2.f, ink);
        float z = (float)std::fmod(time, 2.0) / 2.f;
        drawInkText(t, font, "z", c.x + r * 1.1f + z * 8.f, c.y - r * 0.9f - z * 14.f, 13, withAlpha(Theme::Text(), 1.f - z), 2.f);
        drawInkText(t, font, "Z", c.x + r * 1.5f + z * 10.f, c.y - r * 1.6f - z * 16.f, 16, withAlpha(Theme::Text(), 1.f - z * 0.7f), 2.f);
    } else {                                            // eyes open wider (and redder) as the alarm rises
        float er = r * (0.16f + 0.14f * alert);
        sf::Color white = alert > 0.85f ? sf::Color(255, 210, 210) : sf::Color::White;
        circle(t, sf::Vector2f(c.x - r * 0.38f, ey), er, white, ink, 1.5f, 14);
        circle(t, sf::Vector2f(c.x + r * 0.38f, ey), er, white, ink, 1.5f, 14);
        float look = (float)std::sin(time * 1.3) * er * 0.4f;
        circle(t, sf::Vector2f(c.x - r * 0.38f + look, ey), er * 0.45f, ink, sf::Color::Transparent, 0, 10);
        circle(t, sf::Vector2f(c.x + r * 0.38f + look, ey), er * 0.45f, ink, sf::Color::Transparent, 0, 10);
        if (alert > 0.85f) {                            // angry brows + "!" bubble
            sf::RectangleShape b1(sf::Vector2f(r * 0.5f, 2.5f));
            b1.setOrigin(r * 0.25f, 1.25f);
            b1.setPosition(c.x - r * 0.38f, ey - er - 3.f);
            b1.setRotation(20.f);
            b1.setFillColor(ink);
            t.draw(b1);
            b1.setPosition(c.x + r * 0.38f, ey - er - 3.f);
            b1.setRotation(-20.f);
            t.draw(b1);
            burst(t, font, sf::Vector2f(c.x + r * 1.6f, c.y - r * 1.3f), r * 0.8f, Theme::Red(), "!", 16, (float)(time * 30.0));
        }
    }
    rect(t, c.x - r * 0.25f, c.y + r * 0.5f, r * 0.5f, 2.f, ink);   // mouth
}

void Cartoon::burst(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f c, float r, sf::Color fill,
                    const std::string& text, unsigned size, float rotation, float alpha) {
    spiky(t, sf::Vector2f(c.x + 4.f, c.y + 5.f), r * 1.08f, r * 0.72f, 12, withAlpha(sf::Color(0, 0, 0), 0.4f * alpha), rotation);
    spiky(t, c, r * 1.1f, r * 0.75f, 12, withAlpha(Theme::Ink(), alpha), rotation);
    spiky(t, c, r, r * 0.68f, 12, withAlpha(fill, alpha), rotation);
    if (!text.empty())
        drawInkText(t, font, text, c.x, c.y - size * 0.68f, size, withAlpha(Theme::Text(), alpha), 3.f, true);
}

void Cartoon::coin(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f c, float r, float spin, float alpha) {
    float sx = std::fabs(std::cos(spin));
    if (sx < 0.08f) sx = 0.08f;
    sf::CircleShape s(r, 24);
    s.setOrigin(r, r);
    s.setScale(sx, 1.f);
    s.setPosition(c);
    s.setFillColor(withAlpha(Theme::Gold(), alpha));
    s.setOutlineThickness(2.f);
    s.setOutlineColor(withAlpha(Theme::Ink(), alpha));
    t.draw(s);
    if (sx > 0.45f) {
        sf::Text d(utf8("$"), font, (unsigned)(r * 1.3f));
        d.setFillColor(withAlpha(sf::Color(150, 100, 10), alpha));
        sf::FloatRect b = d.getLocalBounds();
        d.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        d.setScale(sx, 1.f);
        d.setPosition(c);
        t.draw(d);
    }
}

void Cartoon::securityCamera(sf::RenderTarget& t, sf::Vector2f p, float baseDeg, float swingDeg, double time, float phase,
                             float scale, sf::Color coneColor) {
    ::securityCamera(t, p, baseDeg, swingDeg, time, phase, scale, coneColor);
}

void Cartoon::patrolGuard(sf::RenderTarget& t, float x, float groundY, float scale, double time, int facing) {
    ::patrolGuard(t, x, groundY, scale, time, facing);
}
