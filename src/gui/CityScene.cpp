#include "CityScene.h"
#include <cmath>
#include "Characters.h"
#include "Theme.h"

namespace {

void rect(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::RectangleShape s(sf::Vector2f(w, h));
    s.setPosition(x, y);
    s.setFillColor(fill);
    if (edge.a) { s.setOutlineThickness(th); s.setOutlineColor(edge); }
    t.draw(s);
}

void circ(sf::RenderTarget& t, float x, float y, float r, sf::Color fill) {
    sf::CircleShape s(r, 28);
    s.setOrigin(r, r);
    s.setPosition(x, y);
    s.setFillColor(fill);
    t.draw(s);
}

void band(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color top, sf::Color bottom) {
    sf::Vertex v[4] = {sf::Vertex(sf::Vector2f(x, y), top), sf::Vertex(sf::Vector2f(x + w, y), top),
                       sf::Vertex(sf::Vector2f(x + w, y + h), bottom), sf::Vertex(sf::Vector2f(x, y + h), bottom)};
    t.draw(v, 4, sf::Quads);
}

// a row of buildings with lit windows; `layer` 0 far, 1 near.  scroll > 0 slides the (repeating) row to the right (chase scene).
void skyline(sf::RenderTarget& t, float w, float baseY, int layer, sf::Color body, sf::Color lit, double time, int seed, float scroll = 0.f) {
    const int N = scroll > 0.f ? 22 : 100000;
    float bws[22];
    float period = 0.f;
    if (scroll > 0.f) {
        for (int i = 0; i < N; ++i) { bws[i] = 60.f + hash01(seed + i * 3) * 70.f; period += bws[i] + 6.f; }
    }
    int copies = scroll > 0.f ? 2 : 1;
    for (int c = 0; c < copies; ++c) {
        float x = scroll > 0.f ? -20.f + (float)std::fmod(scroll, period) - period + c * period : -20.f;
        for (int i = 0; i < N && x < w; ++i) {
            float bw = 60.f + hash01(seed + i * 3) * 70.f;
            float bh = (layer == 0 ? 90.f : 130.f) + hash01(seed + i * 3 + 1) * (layer == 0 ? 140.f : 200.f);
            if (x + bw > 0.f) {
                rect(t, x, baseY - bh, bw, bh, body, Theme::Ink(), 2.f);
                for (float wy = baseY - bh + 14.f; wy < baseY - 18.f; wy += 22.f)
                    for (float wx = x + 10.f; wx < x + bw - 14.f; wx += 18.f) {
                        int k = (int)((wx - x) * 7.f + (wy - baseY + bh) * 3.f) + seed + i * 17;
                        bool on = hash01(k) > 0.45f;
                        if (on && layer == 1 && hash01(k + 1) > 0.97f && std::fmod(time, 2.0) < 1.0) on = false;
                        rect(t, wx, wy, 8.f, 11.f, on ? lit : darken(body, 0.35f));
                    }
            }
            x += bw + 6.f;
        }
    }
}

void lamp(sf::RenderTarget& t, float x, float groundY, double time, int k) {
    rect(t, x - 3.f, groundY - 110.f, 6.f, 110.f, Theme::Ink());
    rect(t, x - 3.f, groundY - 112.f, 34.f, 6.f, Theme::Ink());
    float flick = 0.85f + 0.15f * (float)std::sin(time * 3.0 + k);
    circ(t, x + 28.f, groundY - 100.f, 34.f, withAlpha(Theme::Moon(), 0.12f * flick));
    circ(t, x + 28.f, groundY - 104.f, 8.f, Theme::Moon());
    sf::ConvexShape cone(3);
    cone.setPoint(0, sf::Vector2f(x + 28.f, groundY - 98.f));
    cone.setPoint(1, sf::Vector2f(x - 20.f, groundY));
    cone.setPoint(2, sf::Vector2f(x + 76.f, groundY));
    cone.setFillColor(withAlpha(Theme::Moon(), 0.09f * flick));
    t.draw(cone);
}

void policeCar(sf::RenderTarget& t, float x, float groundY, double time) {
    rect(t, x, groundY - 34.f, 120.f, 26.f, sf::Color(240, 240, 240), Theme::Ink(), 3.f);
    rect(t, x + 28.f, groundY - 56.f, 62.f, 24.f, sf::Color(220, 230, 240), Theme::Ink(), 3.f);
    rect(t, x, groundY - 24.f, 120.f, 8.f, sf::Color(30, 60, 140));
    circ(t, x + 26.f, groundY - 6.f, 11.f, Theme::Ink());
    circ(t, x + 94.f, groundY - 6.f, 11.f, Theme::Ink());
    bool a = std::fmod(time * 4.0, 2.0) < 1.0;
    rect(t, x + 44.f, groundY - 64.f, 14.f, 8.f, a ? sf::Color(255, 60, 60) : sf::Color(90, 20, 20), Theme::Ink(), 2.f);
    rect(t, x + 60.f, groundY - 64.f, 14.f, 8.f, a ? sf::Color(40, 70, 90) : sf::Color(70, 160, 255), Theme::Ink(), 2.f);
    circ(t, x + 58.f, groundY - 60.f, 46.f, withAlpha(a ? sf::Color(255, 60, 60) : sf::Color(70, 160, 255), 0.12f));
}

// The chasing police car (faces LEFT, towards Bob): two cops inside, flashing light bar, head-light beam, red/blue glow.
void chaseCar(sf::RenderTarget& t, float cx, float gy, float s, double time) {
    auto X = [&](float x) { return cx + x * s; };
    auto Y = [&](float y) { return gy + y * s; };
    auto R = [&](float x, float y, float w, float h, sf::Color f, bool edge = true) { rect(t, X(x), Y(y), w * s, h * s, f, edge ? Theme::Ink() : sf::Color::Transparent, 2.5f); };
    auto C = [&](float x, float y, float r, sf::Color f) { circ(t, X(x), Y(y), r * s, f); };
    auto poly = [&](const float* pts, int n, sf::Color f, bool edge) {
        sf::ConvexShape c(n);
        for (int i = 0; i < n; ++i) c.setPoint(i, sf::Vector2f(X(pts[i * 2]), Y(pts[i * 2 + 1])));
        c.setFillColor(f);
        if (edge) { c.setOutlineThickness(2.5f); c.setOutlineColor(Theme::Ink()); }
        t.draw(c);
    };
    bool a = std::fmod(time * 4.0, 2.0) < 1.0;
    sf::Color red(255, 60, 60), blue(70, 160, 255);
    // light cast on the road and nearby buildings (dynamic)
    C(-8.f, -74.f, 150.f, withAlpha(a ? red : blue, 0.10f));
    C(-8.f, -74.f, 90.f, withAlpha(a ? red : blue, 0.12f));
    // head-light beam towards Bob
    {
        sf::Color near = withAlpha(sf::Color(255, 244, 190), 0.28f), far = withAlpha(sf::Color(255, 244, 190), 0.f);
        sf::Vertex beam[3] = {sf::Vertex(sf::Vector2f(X(-92.f), Y(-34.f)), near), sf::Vertex(sf::Vector2f(X(-520.f), Y(-66.f)), far),
                              sf::Vertex(sf::Vector2f(X(-520.f), Y(20.f)), far)};
        t.draw(beam, 3, sf::Triangles);
    }
    // exhaust puffs
    for (int k = 0; k < 3; ++k) {
        float ph = (float)std::fmod(time * 1.6 + k / 3.0, 1.0);
        C(100.f + ph * 70.f, -14.f - ph * 16.f, (5.f + ph * 8.f), withAlpha(sf::Color(190, 190, 200), 0.35f * (1.f - ph)));
    }
    // body
    R(-95.f, -38.f, 190.f, 26.f, sf::Color(245, 245, 248));
    R(-95.f, -28.f, 190.f, 8.f, sf::Color(30, 60, 140), false);
    R(-97.f, -33.f, 7.f, 9.f, sf::Color(255, 240, 160));     // head-light
    R(92.f, -33.f, 5.f, 9.f, sf::Color(230, 40, 40));        // tail-light
    const float cabin[] = {-45.f, -38.f, -25.f, -66.f, 55.f, -66.f, 75.f, -38.f};
    poly(cabin, 4, sf::Color(245, 245, 248), true);
    const float glass[] = {-37.f, -41.f, -22.f, -62.f, 50.f, -62.f, 66.f, -41.f};
    poly(glass, 4, sf::Color(120, 150, 190), false);
    // two cops: driver (front) and partner
    for (int k = 0; k < 2; ++k) {
        float hx = k == 0 ? -4.f : 32.f;
        C(hx, -51.f, 7.f, sf::Color(240, 200, 160));
        R(hx - 9.f, -60.f, 18.f, 6.f, sf::Color(30, 40, 90));            // cap
        R(hx - 3.f, -59.f, 6.f, 3.f, sf::Color(250, 210, 80), false);    // badge
        R(hx - 8.f, -52.f, 16.f, 4.f, sf::Color(20, 20, 30), false);     // shades
        R(hx - 6.f, -44.f, 12.f, 5.f, sf::Color(30, 40, 90), false);     // collar
    }
    const float glare[] = {-20.f, -61.f, -12.f, -61.f, -26.f, -42.f, -33.f, -42.f};
    poly(glare, 4, sf::Color(255, 255, 255, 60), false);
    R(11.f, -66.f, 5.f, 28.f, sf::Color(245, 245, 248), false);         // B pillar (between the cops)
    // light bar
    R(-14.f, -71.f, 44.f, 5.f, sf::Color(40, 40, 50));
    R(-14.f, -79.f, 21.f, 8.f, a ? red : sf::Color(100, 24, 24));
    R(8.f, -79.f, 21.f, 8.f, a ? sf::Color(40, 70, 100) : blue);
    // wheels (a marker on each hub spins)
    for (int k = 0; k < 2; ++k) {
        float wx = k == 0 ? -58.f : 58.f;
        C(wx, -12.f, 14.f, Theme::Ink());
        C(wx, -12.f, 7.f, sf::Color(170, 174, 186));
        C(wx + 4.f * (float)std::cos(time * 16.0), -12.f + 4.f * (float)std::sin(time * 16.0), 1.8f, sf::Color(60, 60, 70));
    }
}

}  // namespace

std::string CityScene::storyLine(int act) {
    switch (act) {
        case 1: return "Act 1 - The vault is behind Bob. He slips out of the Vault District and needs a map of the streets.";
        case 2: return "Act 2 - Sirens! A police car is on his tail. Bob must pick the fastest, cheapest way across town.";
        case 3: return "Act 3 - Under the bridge there is an old tunnel. Bob digs a network of passages and powers the hideout.";
        case 4: return "Act 4 - The building site is a maze of jobs and crews. Bob plans who does what, and in which order.";
        case 5: return "Act 5 - The airfield at dawn. One weak point can sink the escape, and the plane can only carry so much loot.";
        default: return "Bob got away with the loot. Now he has to cross the city to the airfield.";
    }
}

void CityScene::draw(sf::RenderTarget& t, sf::Vector2f size, int act, double time, int pose, float bobX, bool showBob) {
    float w = size.x, h = size.y;
    float groundY = h * 0.80f;
    // sky colours per act: night, night with alarm glow, deep dusk, night with site lights, dawn
    sf::Color top, bottom, body1, body2, lit;
    switch (act) {
        case 2: top = sf::Color(30, 16, 34); bottom = sf::Color(96, 40, 54); body1 = sf::Color(54, 34, 52); body2 = sf::Color(44, 26, 44); lit = sf::Color(255, 214, 120); break;
        case 3: top = sf::Color(14, 22, 40); bottom = sf::Color(40, 54, 84); body1 = sf::Color(34, 44, 66); body2 = sf::Color(26, 34, 54); lit = sf::Color(150, 220, 255); break;
        case 4: top = sf::Color(26, 20, 40); bottom = sf::Color(80, 56, 70); body1 = sf::Color(60, 46, 56); body2 = sf::Color(46, 36, 46); lit = sf::Color(255, 200, 90); break;
        case 5: top = sf::Color(60, 56, 110); bottom = sf::Color(255, 170, 110); body1 = sf::Color(84, 70, 100); body2 = sf::Color(64, 54, 84); lit = sf::Color(255, 230, 150); break;
        default: top = sf::Color(14, 14, 40); bottom = sf::Color(48, 40, 84); body1 = sf::Color(40, 38, 70); body2 = sf::Color(30, 28, 56); lit = sf::Color(255, 224, 140); break;
    }
    band(t, 0.f, 0.f, w, groundY, top, bottom);
    // stars (fade out at dawn)
    if (act != 5)
        for (int i = 0; i < 50; ++i) {
            float tw = 0.4f + 0.6f * (0.5f + 0.5f * (float)std::sin(time * (1.0 + hash01(i + 300)) + i));
            circ(t, hash01(i) * w, hash01(i + 100) * groundY * 0.5f, 1.4f, withAlpha(sf::Color(255, 250, 220), tw));
        }
    // moon (sun at dawn)
    if (act == 5) { circ(t, w * 0.78f, groundY - 30.f, 60.f, sf::Color(255, 214, 130)); circ(t, w * 0.78f, groundY - 30.f, 90.f, withAlpha(sf::Color(255, 214, 130), 0.15f)); }
    else { circ(t, w - 120.f, 80.f, 34.f, Theme::Moon()); circ(t, w - 105.f, 70.f, 30.f, top); }
    const bool chase = act == 0 && showBob;       // title screen: Bob runs left, the police car chases from the right
    skyline(t, w, groundY - 20.f, 0, body2, lit, time, 11 + act, chase ? (float)(time * 22.0) + 1.f : 0.f);
    skyline(t, w, groundY, 1, body1, lit, time, 41 + act * 5, chase ? (float)(time * 55.0) + 1.f : 0.f);

    // per-act set pieces behind the road
    if (act == 3) {      // bridge deck with pillars
        rect(t, 0.f, groundY - 150.f, w, 22.f, sf::Color(80, 84, 96), Theme::Ink(), 3.f);
        for (float x = 80.f; x < w; x += 260.f) rect(t, x, groundY - 128.f, 36.f, 130.f, sf::Color(96, 100, 112), Theme::Ink(), 3.f);
    } else if (act == 4) {   // crane
        rect(t, w * 0.62f, groundY - 330.f, 10.f, 330.f, sf::Color(240, 170, 40), Theme::Ink(), 2.f);
        rect(t, w * 0.62f - 150.f, groundY - 330.f, 330.f, 10.f, sf::Color(240, 170, 40), Theme::Ink(), 2.f);
        float sw = 18.f * (float)std::sin(time * 1.2);
        rect(t, w * 0.62f - 120.f + sw, groundY - 320.f, 2.f, 90.f, Theme::Ink());
        rect(t, w * 0.62f - 140.f + sw, groundY - 232.f, 42.f, 26.f, sf::Color(170, 110, 60), Theme::Ink(), 2.f);
    } else if (act == 5) {   // plane waiting at the end of the runway
        rect(t, w * 0.70f, groundY - 62.f, 190.f, 34.f, sf::Color(235, 235, 240), Theme::Ink(), 3.f);
        sf::ConvexShape tail(3);
        tail.setPoint(0, sf::Vector2f(w * 0.70f + 20.f, groundY - 62.f));
        tail.setPoint(1, sf::Vector2f(w * 0.70f - 6.f, groundY - 100.f));
        tail.setPoint(2, sf::Vector2f(w * 0.70f + 54.f, groundY - 62.f));
        tail.setFillColor(sf::Color(220, 60, 60));
        tail.setOutlineThickness(3.f);
        tail.setOutlineColor(Theme::Ink());
        t.draw(tail);
        rect(t, w * 0.70f + 70.f, groundY - 36.f, 70.f, 8.f, sf::Color(180, 184, 196), Theme::Ink(), 2.f);
    }

    // road
    rect(t, 0.f, groundY, w, h - groundY, sf::Color(48, 48, 58));
    rect(t, 0.f, groundY, w, 6.f, sf::Color(120, 120, 134), Theme::Ink(), 2.f);          // kerb
    float laneY = groundY + (h - groundY) * 0.5f;
    float scroll = (float)std::fmod(time * (chase ? 170.0 : 40.0), 80.0);
    for (float x = -80.f + scroll; x < w; x += 80.f) rect(t, x, laneY - 3.f, 44.f, 6.f, sf::Color(240, 210, 90));
    if (act == 5) for (float x = -80.f + scroll; x < w; x += 80.f) circ(t, x + 20.f, groundY + 16.f, 4.f, sf::Color(255, 240, 150));
    if (act != 5 && act != 3)
        for (int k = 0; k < 4; ++k) {
            float lx = w * (0.12f + 0.26f * k);
            if (chase) lx = (float)std::fmod(lx + time * 110.0, (double)(w * 1.04f)) - 90.f;
            lamp(t, lx, groundY, time, k);
        }
    if (act == 2) policeCar(t, (float)std::fmod(time * 70.0, (double)(w + 300.f)) - 200.f, groundY + 52.f, time);

    if (chase) chaseCar(t, w * 0.82f + 12.f * (float)std::sin(time * 1.3), groundY + 84.f, 1.9f, time);
    if (showBob) {
        float x = bobX * w;
        if (chase) x += 5.f * (float)std::sin(time * 1.1);
        else if (pose == RobberPose::Walk) x += 30.f * (float)std::sin(time * 0.8);
        Characters::robber(t, sf::Vector2f(x, groundY + 36.f), 1.5f, time, pose, chase ? -1 : 1);
    }
}
