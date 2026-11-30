#include "BobArt.h"
#include <cmath>
#include "../core/Algo.h"

typedef sf::Vector2f V;

Pal Pal::Ink() {
    Pal p;
    p.ink = sf::Color(28, 22, 20);
    p.skin = sf::Color(246, 246, 242);
    p.skinShade = sf::Color(206, 206, 202);
    p.beanie = sf::Color(98, 98, 100);
    p.beanieStripe = sf::Color(158, 158, 160);
    p.rim = sf::Color(70, 70, 72);
    p.mask = sf::Color(34, 34, 38);
    p.shirtA = sf::Color(246, 246, 246);
    p.shirtB = sf::Color(54, 54, 58);
    p.chair = sf::Color(118, 118, 120);
    p.chairShade = sf::Color(84, 84, 86);
    p.sack = sf::Color(184, 184, 182);
    p.sackShade = sf::Color(142, 142, 140);
    p.gold = sf::Color(236, 236, 234);
    return p;
}

Pal Pal::Colour() {
    Pal p;
    p.ink = sf::Color(30, 20, 24);
    p.skin = sf::Color(250, 214, 176);
    p.skinShade = sf::Color(226, 178, 140);
    p.beanie = sf::Color(200, 56, 60);
    p.beanieStripe = sf::Color(236, 100, 96);
    p.rim = sf::Color(150, 36, 44);
    p.mask = sf::Color(36, 30, 40);
    p.shirtA = sf::Color(248, 246, 240);
    p.shirtB = sf::Color(40, 36, 48);
    p.chair = sf::Color(104, 76, 138);
    p.chairShade = sf::Color(70, 50, 98);
    p.sack = sf::Color(190, 150, 98);
    p.sackShade = sf::Color(150, 114, 70);
    p.gold = sf::Color(255, 204, 64);
    return p;
}

Pal Pal::Outfit(int style) {
    Pal p = Colour();
    switch (style) {
        case 1: p.beanie = sf::Color(150, 24, 40); p.beanieStripe = sf::Color(214, 64, 76); p.rim = sf::Color(100, 14, 30); p.shirtB = sf::Color(150, 26, 40); break;
        case 2: p.beanie = sf::Color(118, 70, 200); p.beanieStripe = sf::Color(170, 130, 240); p.rim = sf::Color(80, 44, 150); p.shirtB = sf::Color(96, 56, 170); break;
        case 3: p.beanie = sf::Color(226, 176, 40); p.beanieStripe = sf::Color(255, 224, 120); p.rim = sf::Color(170, 120, 20); p.shirtB = sf::Color(196, 142, 30); break;
        default: break;
    }
    return p;
}

namespace {

struct Maths { static constexpr float Pi = 3.14159265f; };

// a closed Catmull-Rom spline through the control points: smooth, hand-drawn looking outlines
List<V> spline(const List<V>& c, int per) {
    List<V> out;
    int n = (int)c.size();
    for (int i = 0; i < n; ++i) {
        const V &p0 = c[(size_t)((i + n - 1) % n)], &p1 = c[(size_t)i], &p2 = c[(size_t)((i + 1) % n)], &p3 = c[(size_t)((i + 2) % n)];
        for (int k = 0; k < per; ++k) {
            float t = (float)k / (float)per, t2 = t * t, t3 = t2 * t;
            V q = 0.5f * ((2.f * p1) + (p2 - p0) * t + (2.f * p0 - 5.f * p1 + 4.f * p2 - p3) * t2 + (3.f * p1 - p0 - 3.f * p2 + p3) * t3);
            out.push_back(q);
        }
    }
    return out;
}

void fan(sf::RenderTarget& t, const List<V>& pts, V centre, sf::Color fill) {
    if (pts.size() < 3) return;
    sf::VertexArray va(sf::TriangleFan);
    va.append(sf::Vertex(centre, fill));
    for (size_t i = 0; i < pts.size(); ++i) va.append(sf::Vertex(pts[i], fill));
    va.append(sf::Vertex(pts[0], fill));
    t.draw(va);
}

V centroid(const List<V>& pts) {
    V s(0.f, 0.f);
    for (size_t i = 0; i < pts.size(); ++i) s += pts[i];
    return s / (float)pts.size();
}

// a filled shape with a pushed-out ink outline of `o` pixels
void blob(sf::RenderTarget& t, const List<V>& ctrl, sf::Color fill, sf::Color ink, float o) {
    List<V> pts = spline(ctrl, 8);
    V c = centroid(pts);
    if (o > 0.f) {
        List<V> big;
        for (size_t i = 0; i < pts.size(); ++i) {
            V d = pts[i] - c;
            float len = std::sqrt(d.x * d.x + d.y * d.y);
            big.push_back(len < 0.01f ? pts[i] : pts[i] + d * (o / len));
        }
        fan(t, big, c, ink);
    }
    fan(t, pts, c, fill);
}

void ell(sf::RenderTarget& t, V c, float rx, float ry, sf::Color fill, sf::Color ink, float o, float rotDeg = 0.f) {
    List<V> pts;
    const int n = 40;
    float cs = std::cos(rotDeg * Maths::Pi / 180.f), sn = std::sin(rotDeg * Maths::Pi / 180.f);
    for (int i = 0; i < n; ++i) {
        float a = 2.f * Maths::Pi * (float)i / (float)n;
        float x = rx * std::cos(a), y = ry * std::sin(a);
        pts.push_back(V(c.x + x * cs - y * sn, c.y + x * sn + y * cs));
    }
    if (o > 0.f) {
        List<V> big;
        for (int i = 0; i < n; ++i) {
            float a = 2.f * Maths::Pi * (float)i / (float)n;
            float x = (rx + o) * std::cos(a), y = (ry + o) * std::sin(a);
            big.push_back(V(c.x + x * cs - y * sn, c.y + x * sn + y * cs));
        }
        fan(t, big, c, ink);
    }
    fan(t, pts, c, fill);
}

void seg(sf::RenderTarget& t, V a, V b, float w, sf::Color col) {
    V d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.01f) return;
    sf::RectangleShape r(V(len, w));
    r.setOrigin(0.f, w / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.f / Maths::Pi);
    r.setFillColor(col);
    t.draw(r);
}

// a stroke through points, round at the joints
void stroke(sf::RenderTarget& t, const List<V>& pts, float w, sf::Color col) {
    for (size_t i = 0; i + 1 < pts.size(); ++i) seg(t, pts[i], pts[i + 1], w, col);
    for (size_t i = 0; i < pts.size(); ++i) {
        sf::CircleShape c(w / 2.f, 12);
        c.setOrigin(w / 2.f, w / 2.f);
        c.setPosition(pts[i]);
        c.setFillColor(col);
        t.draw(c);
    }
}

// a limb: outlined thick stroke with round ends
void limb(sf::RenderTarget& t, V a, V b, float w, sf::Color fill, sf::Color ink, float o) {
    seg(t, a, b, w + 2.f * o, ink);
    ell(t, a, w / 2.f + o, w / 2.f + o, ink, ink, 0.f);
    ell(t, b, w / 2.f + o, w / 2.f + o, ink, ink, 0.f);
    seg(t, a, b, w, fill);
    ell(t, a, w / 2.f, w / 2.f, fill, ink, 0.f);
    ell(t, b, w / 2.f, w / 2.f, fill, ink, 0.f);
}

sf::Color shade(sf::Color c, float k) {                    // k > 0 lighter, k < 0 darker
    auto cl = [](float v) { return (sf::Uint8)(v < 0.f ? 0.f : v > 255.f ? 255.f : v); };
    if (k >= 0.f) return sf::Color(cl(c.r + (255.f - c.r) * k), cl(c.g + (255.f - c.g) * k), cl(c.b + (255.f - c.b) * k), c.a);
    return sf::Color(cl(c.r * (1.f + k)), cl(c.g * (1.f + k)), cl(c.b * (1.f + k)), c.a);
}

}  // namespace

// ------------------------------------------------------------------------------------------------------------------------------------
void BobArt::sweat(sf::RenderTarget& t, const Pal& pal, V c, float s) {
    List<V> d;
    d.push_back(V(c.x, c.y - 30.f * s));
    d.push_back(V(c.x + 14.f * s, c.y + 2.f * s));
    d.push_back(V(c.x + 9.f * s, c.y + 20.f * s));
    d.push_back(V(c.x, c.y + 26.f * s));
    d.push_back(V(c.x - 9.f * s, c.y + 20.f * s));
    d.push_back(V(c.x - 14.f * s, c.y + 2.f * s));
    blob(t, d, sf::Color(250, 250, 252), pal.ink, 3.f * s);
    ell(t, V(c.x - 4.f * s, c.y + 8.f * s), 3.f * s, 6.f * s, sf::Color(255, 255, 255), sf::Color::Transparent, 0.f);
}

void BobArt::head(sf::RenderTarget& t, const Pal& pal, V c, float s, int expr, int facing, float look, double time) {
    const float f = facing < 0 ? -1.f : 1.f;
    auto P = [&](float dx, float dy) { return V(c.x + f * dx * s, c.y + dy * s); };
    const float ol = 5.f * s;
    const float blink = (std::fmod((float)time, 4.2f) > 4.05f) ? 0.15f : 1.f;       // an occasional blink
    // ears
    ell(t, P(-98.f, 16.f), 20.f * s, 27.f * s, pal.skinShade, pal.ink, 4.f * s);
    ell(t, P(98.f, 12.f), 20.f * s, 27.f * s, pal.skinShade, pal.ink, 4.f * s);
    // head: a shaded base and a lighter face on top, so a crescent of shadow stays at the lower right
    ell(t, P(0.f, 8.f), 100.f * s, 94.f * s, pal.skinShade, pal.ink, ol);
    ell(t, P(-6.f, 2.f), 91.f * s, 85.f * s, pal.skin, pal.ink, 0.f);
    // cheeks
    ell(t, P(-58.f, 52.f), 22.f * s, 12.f * s, withAlpha(sf::Color(255, 120, 110), 0.32f), sf::Color::Transparent, 0.f);
    ell(t, P(58.f, 52.f), 22.f * s, 12.f * s, withAlpha(sf::Color(255, 120, 110), 0.32f), sf::Color::Transparent, 0.f);
    // the eye mask: a dark band across the eyes
    {
        List<V> m;
        m.push_back(P(-108.f, -8.f)); m.push_back(P(-98.f, -32.f)); m.push_back(P(-50.f, -40.f)); m.push_back(P(0.f, -32.f));
        m.push_back(P(50.f, -40.f)); m.push_back(P(98.f, -32.f)); m.push_back(P(108.f, -8.f)); m.push_back(P(98.f, 24.f));
        m.push_back(P(50.f, 32.f)); m.push_back(P(0.f, 22.f)); m.push_back(P(-50.f, 32.f)); m.push_back(P(-98.f, 24.f));
        blob(t, m, pal.mask, pal.ink, 3.f * s);
    }
    // eyes
    const bool shocked = expr == BobExpr::Shocked || expr == BobExpr::Worried;
    const float eyeRy = (shocked ? 27.f : 21.f) * s * (expr == BobExpr::Smirk ? 1.f : 1.f) * (shocked ? 1.f : blink);
    for (int side = -1; side <= 1; side += 2) {
        V e = P((float)side * 40.f, -4.f);
        ell(t, e, 27.f * s, eyeRy < 2.f ? 2.f : eyeRy, sf::Color(252, 252, 250), pal.ink, 3.f * s);
        float pr = (shocked ? 6.5f : 10.5f) * s;
        V pc(e.x + f * look * 9.f * s, e.y + (expr == BobExpr::Smirk ? 3.f : 0.f) * s);
        if (eyeRy > 6.f) {
            ell(t, pc, pr, pr * 1.1f, pal.ink, pal.ink, 0.f);
            ell(t, V(pc.x - 2.5f * s, pc.y - 3.5f * s), 2.6f * s, 2.6f * s, sf::Color(255, 255, 255), sf::Color::Transparent, 0.f);
        }
        if (expr == BobExpr::Smirk && blink > 0.5f) {                           // heavy lids: the top of the eye is covered
            List<V> lid;
            lid.push_back(V(e.x - 30.f * s, e.y - 28.f * s)); lid.push_back(V(e.x + 30.f * s, e.y - 28.f * s));
            lid.push_back(V(e.x + 29.f * s, e.y - 4.f * s)); lid.push_back(V(e.x, e.y - 9.f * s)); lid.push_back(V(e.x - 29.f * s, e.y - 4.f * s));
            blob(t, lid, pal.mask, pal.ink, 0.f);
            seg(t, V(e.x - 27.f * s, e.y - 5.f * s), V(e.x + 27.f * s, e.y - 8.f * s), 4.f * s, pal.ink);
        }
    }
    // eyebrows (light marks on the mask)
    {
        sf::Color br = pal.skin;
        float w = 6.5f * s;
        if (expr == BobExpr::Smirk) {
            seg(t, P(-62.f, -30.f), P(-20.f, -28.f), w, br);
            seg(t, P(20.f, -36.f), P(62.f, -42.f), w, br);                       // one brow raised
        } else if (expr == BobExpr::Worried) {
            seg(t, P(-62.f, -26.f), P(-20.f, -40.f), w, br);
            seg(t, P(20.f, -40.f), P(62.f, -26.f), w, br);
        } else {
            seg(t, P(-62.f, -36.f), P(-20.f, -40.f), w, br);
            seg(t, P(20.f, -40.f), P(62.f, -36.f), w, br);
        }
    }
    // nose
    ell(t, P(4.f, 40.f), 15.f * s, 12.f * s, pal.skin, pal.ink, 4.f * s);
    ell(t, P(0.f, 36.f), 4.f * s, 3.f * s, sf::Color(255, 255, 255), sf::Color::Transparent, 0.f);
    // mouth
    if (expr == BobExpr::Smirk) {
        List<V> m;
        m.push_back(P(-34.f, 70.f)); m.push_back(P(-8.f, 76.f)); m.push_back(P(24.f, 74.f)); m.push_back(P(46.f, 62.f)); m.push_back(P(56.f, 50.f));
        stroke(t, m, 6.f * s, pal.ink);
        List<V> dimple;
        dimple.push_back(P(52.f, 44.f)); dimple.push_back(P(60.f, 52.f));
        stroke(t, dimple, 4.f * s, pal.ink);
    } else if (expr == BobExpr::Grin) {
        List<V> m;
        m.push_back(P(-44.f, 62.f)); m.push_back(P(-24.f, 84.f)); m.push_back(P(0.f, 90.f)); m.push_back(P(24.f, 84.f)); m.push_back(P(44.f, 62.f));
        m.push_back(P(0.f, 68.f));
        blob(t, m, sf::Color(70, 40, 40), pal.ink, 4.f * s);
        ell(t, P(0.f, 70.f), 22.f * s, 6.f * s, sf::Color(252, 252, 250), sf::Color::Transparent, 0.f);
    } else if (expr == BobExpr::Shocked) {
        ell(t, P(0.f, 74.f), 15.f * s, 20.f * s, sf::Color(64, 36, 36), pal.ink, 4.f * s);
        ell(t, P(0.f, 82.f), 9.f * s, 7.f * s, sf::Color(200, 110, 110), sf::Color::Transparent, 0.f);
    } else {
        List<V> m;
        for (int i = 0; i <= 6; ++i) m.push_back(P(-36.f + (float)i * 12.f, 74.f + ((i % 2) ? -5.f : 3.f)));
        stroke(t, m, 5.5f * s, pal.ink);
    }
    // the striped beanie: dome, stripes, folded rim and pom-pom
    {
        List<V> d;
        d.push_back(P(-106.f, -34.f)); d.push_back(P(-102.f, -72.f)); d.push_back(P(-74.f, -118.f)); d.push_back(P(-32.f, -146.f)); d.push_back(P(0.f, -152.f));
        d.push_back(P(32.f, -146.f)); d.push_back(P(74.f, -118.f)); d.push_back(P(102.f, -72.f)); d.push_back(P(106.f, -34.f));
        d.push_back(P(56.f, -44.f)); d.push_back(P(0.f, -48.f)); d.push_back(P(-56.f, -44.f));
        blob(t, d, pal.beanie, pal.ink, ol);
        for (int i = 0; i < 5; ++i) {                                           // stripes running from the rim over the dome
            float x = -78.f + (float)i * 39.f;
            List<V> st;
            st.push_back(P(x, -52.f)); st.push_back(P(x * 0.86f, -98.f)); st.push_back(P(x * 0.5f, -136.f));
            stroke(t, st, 11.f * s, pal.beanieStripe);
        }
        ell(t, P(-40.f, -118.f), 34.f * s, 12.f * s, withAlpha(sf::Color(255, 255, 255), 0.14f), sf::Color::Transparent, 0.f, -32.f * f);          // a shine
        List<V> r;
        r.push_back(P(-114.f, -44.f)); r.push_back(P(-106.f, -68.f)); r.push_back(P(0.f, -78.f)); r.push_back(P(106.f, -68.f)); r.push_back(P(114.f, -44.f));
        r.push_back(P(106.f, -26.f)); r.push_back(P(0.f, -20.f)); r.push_back(P(-106.f, -26.f));
        blob(t, r, pal.rim, pal.ink, 4.f * s);
        for (int i = -5; i <= 5; ++i) seg(t, P((float)i * 19.f, -68.f), P((float)i * 19.5f, -26.f), 3.f * s, withAlpha(pal.ink, 0.7f));
        ell(t, P(0.f, -160.f), 27.f * s, 26.f * s, pal.rim, pal.ink, 4.5f * s);
        for (int i = 0; i < 7; ++i) {                                           // fluffy pom-pom
            float a = (float)i * 51.4f * Maths::Pi / 180.f;
            ell(t, P(std::cos(a) * 18.f, -160.f + std::sin(a) * 17.f), 9.f * s, 9.f * s, shade(pal.rim, 0.12f), sf::Color::Transparent, 0.f);
        }
        ell(t, P(-8.f, -168.f), 7.f * s, 5.f * s, sf::Color(255, 255, 255, 120), sf::Color::Transparent, 0.f);
    }
    if (expr == BobExpr::Shocked || expr == BobExpr::Worried) sweat(t, pal, P(96.f, -44.f), s);
}

// ------------------------------------------------------------------------------------------------------------------------------------
void BobArt::torso(sf::RenderTarget& t, const Pal& pal, V c, float s, int facing, bool remote, double time) {
    const float f = facing < 0 ? -1.f : 1.f;
    auto P = [&](float dx, float dy) { return V(c.x + f * dx * s, c.y + dy * s); };
    const float ol = 5.f * s;
    // far arm (resting on the armrest), behind the body
    limb(t, P(-112.f, 30.f), P(-150.f, 128.f), 52.f * s, pal.shirtB, pal.ink, ol);
    limb(t, P(-150.f, 128.f), P(-96.f, 196.f), 46.f * s, pal.shirtA, pal.ink, ol);
    ell(t, P(-92.f, 204.f), 24.f * s, 22.f * s, pal.skin, pal.ink, 4.f * s);
    // neck and body
    ell(t, P(0.f, 6.f), 42.f * s, 30.f * s, pal.skinShade, pal.ink, 4.f * s);
    List<V> body;
    body.push_back(P(-72.f, 8.f)); body.push_back(P(0.f, 20.f)); body.push_back(P(72.f, 8.f)); body.push_back(P(118.f, 80.f));
    body.push_back(P(134.f, 240.f)); body.push_back(P(0.f, 262.f)); body.push_back(P(-134.f, 240.f)); body.push_back(P(-118.f, 80.f));
    blob(t, body, pal.shirtA, pal.ink, ol);
    for (int i = 0; i < 7; ++i) {                                               // horizontal stripes following the body outline
        float y0 = 52.f + (float)i * 34.f, y1 = y0 + 16.f;
        auto halfW = [](float y) { return 78.f + (y - 20.f) * 0.24f; };
        List<V> q;
        q.push_back(P(-halfW(y0), y0)); q.push_back(P(halfW(y0), y0)); q.push_back(P(halfW(y1), y1)); q.push_back(P(-halfW(y1), y1));
        sf::ConvexShape sh(4);
        for (size_t k = 0; k < 4; ++k) sh.setPoint(k, q[k]);
        sh.setFillColor(pal.shirtB);
        t.draw(sh);
    }
    // collar
    List<V> col;
    col.push_back(P(-44.f, 14.f)); col.push_back(P(0.f, 36.f)); col.push_back(P(44.f, 14.f)); col.push_back(P(0.f, 26.f));
    stroke(t, col, 5.f * s, pal.ink);
    // near arm holding the remote, bent up in front of the chest
    V sh1 = P(108.f, 34.f), el = P(168.f, 120.f), hand = P(70.f, 150.f);
    limb(t, sh1, el, 56.f * s, pal.shirtB, pal.ink, ol);
    limb(t, el, hand, 50.f * s, pal.shirtA, pal.ink, ol);
    for (int i = 0; i < 4; ++i) {                                               // sleeve stripes
        V m = el + (hand - el) * (0.2f + 0.2f * (float)i);
        V d = hand - el;
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        V n(-d.y / len, d.x / len);
        seg(t, m - n * (22.f * s), m + n * (22.f * s), 9.f * s, pal.shirtB);
    }
    ell(t, hand, 26.f * s, 24.f * s, pal.skin, pal.ink, 4.f * s);
    if (remote) {                                                               // the TV remote, pointed at the screen
        float a = (f > 0 ? -22.f : 22.f);
        sf::RectangleShape r(V(36.f * s, 120.f * s));
        r.setOrigin(18.f * s, 60.f * s);
        r.setPosition(P(52.f, 118.f));
        r.setRotation(a);
        r.setFillColor(pal.mask);
        r.setOutlineThickness(4.f * s);
        r.setOutlineColor(pal.ink);
        t.draw(r);
        for (int i = 0; i < 3; ++i) {
            sf::CircleShape b(5.5f * s);
            b.setOrigin(5.5f * s, 5.5f * s);
            sf::Transform tr;
            tr.rotate(a, r.getPosition());
            b.setPosition(tr.transformPoint(V(r.getPosition().x, r.getPosition().y - 34.f * s + (float)i * 26.f * s)));
            b.setFillColor(pal.beanieStripe);
            t.draw(b);
        }
        ell(t, hand + V(f * -4.f * s, -6.f * s), 22.f * s, 20.f * s, pal.skin, pal.ink, 4.f * s);                    // the fingers over the remote
    }
    (void)time;
}

// ------------------------------------------------------------------------------------------------------------------------------------
void BobArt::armchair(sf::RenderTarget& t, const Pal& pal, V c, float s) {
    auto P = [&](float dx, float dy) { return V(c.x + dx * s, c.y + dy * s); };
    const float ol = 7.f * s;
    // tall rounded back
    List<V> back;
    back.push_back(P(-230.f, 90.f)); back.push_back(P(-250.f, -120.f)); back.push_back(P(-210.f, -330.f)); back.push_back(P(-120.f, -420.f));
    back.push_back(P(0.f, -440.f)); back.push_back(P(120.f, -420.f)); back.push_back(P(210.f, -330.f)); back.push_back(P(250.f, -120.f));
    back.push_back(P(230.f, 90.f)); back.push_back(P(0.f, 120.f));
    blob(t, back, pal.chair, pal.ink, ol);
    List<V> inner;
    inner.push_back(P(-170.f, 70.f)); inner.push_back(P(-184.f, -110.f)); inner.push_back(P(-150.f, -290.f)); inner.push_back(P(-80.f, -366.f));
    inner.push_back(P(0.f, -382.f)); inner.push_back(P(80.f, -366.f)); inner.push_back(P(150.f, -290.f)); inner.push_back(P(184.f, -110.f));
    inner.push_back(P(170.f, 70.f)); inner.push_back(P(0.f, 96.f));
    blob(t, inner, pal.chairShade, pal.ink, 4.f * s);
    for (int row = 0; row < 3; ++row)                                           // tufted buttons
        for (int col = -2; col <= 2; ++col) {
            if ((row % 2 == 1) && col == 2) continue;
            V b = P((float)col * 66.f + (row % 2 ? 33.f : 0.f), -300.f + (float)row * 96.f);
            ell(t, b, 11.f * s, 11.f * s, pal.chair, pal.ink, 3.f * s);
            seg(t, b + V(-18.f * s, 0.f), b + V(18.f * s, 0.f), 2.5f * s, withAlpha(pal.ink, 0.5f));
        }
}

void BobArt::armchairFront(sf::RenderTarget& t, const Pal& pal, V c, float s) {
    auto P = [&](float dx, float dy) { return V(c.x + dx * s, c.y + dy * s); };
    const float ol = 7.f * s;
    for (int side = -1; side <= 1; side += 2) {                                 // the two rolled armrests
        List<V> a;
        a.push_back(P((float)side * 262.f, -60.f)); a.push_back(P((float)side * 226.f, -92.f)); a.push_back(P((float)side * 170.f, -70.f));
        a.push_back(P((float)side * 160.f, 70.f)); a.push_back(P((float)side * 176.f, 150.f)); a.push_back(P((float)side * 250.f, 150.f)); a.push_back(P((float)side * 270.f, 40.f));
        blob(t, a, pal.chair, pal.ink, ol);
        ell(t, P((float)side * 214.f, -60.f), 40.f * s, 20.f * s, pal.chairShade, pal.ink, 4.f * s);
    }
    List<V> cu;
    cu.push_back(P(-170.f, 60.f)); cu.push_back(P(-120.f, 40.f)); cu.push_back(P(0.f, 34.f)); cu.push_back(P(120.f, 40.f)); cu.push_back(P(170.f, 60.f));
    cu.push_back(P(190.f, 130.f)); cu.push_back(P(0.f, 150.f)); cu.push_back(P(-190.f, 130.f));
    blob(t, cu, pal.chairShade, pal.ink, ol);
}

void BobArt::sack(sf::RenderTarget& t, const Pal& pal, const Fonts& fonts, V c, float s) {
    auto P = [&](float dx, float dy) { return V(c.x + dx * s, c.y + dy * s); };
    List<V> b;
    b.push_back(P(-96.f, 0.f)); b.push_back(P(-118.f, -76.f)); b.push_back(P(-92.f, -134.f)); b.push_back(P(-38.f, -156.f)); b.push_back(P(-26.f, -184.f));
    b.push_back(P(26.f, -184.f)); b.push_back(P(38.f, -156.f)); b.push_back(P(92.f, -134.f)); b.push_back(P(118.f, -76.f)); b.push_back(P(96.f, 0.f)); b.push_back(P(0.f, 14.f));
    blob(t, b, pal.sack, pal.ink, 5.f * s);
    ell(t, P(46.f, -60.f), 52.f * s, 70.f * s, withAlpha(pal.sackShade, 0.55f), sf::Color::Transparent, 0.f, 12.f);                               // shading
    List<V> hi;
    hi.push_back(P(-82.f, -100.f)); hi.push_back(P(-66.f, -56.f)); hi.push_back(P(-62.f, -26.f));
    stroke(t, hi, 7.f * s, withAlpha(sf::Color(255, 255, 255), 0.5f));
    // the gold bar sticking out of the top, the knot of the rope and the frills of the neck
    sf::RectangleShape bar(V(70.f * s, 28.f * s));
    bar.setOrigin(35.f * s, 14.f * s);
    bar.setPosition(P(10.f, -196.f));
    bar.setRotation(-14.f);
    bar.setFillColor(pal.gold);
    bar.setOutlineThickness(4.f * s);
    bar.setOutlineColor(pal.ink);
    t.draw(bar);
    ell(t, P(-24.f, -176.f), 20.f * s, 12.f * s, pal.sack, pal.ink, 4.f * s, 24.f);
    ell(t, P(24.f, -176.f), 20.f * s, 12.f * s, pal.sack, pal.ink, 4.f * s, -24.f);
    seg(t, P(-36.f, -158.f), P(36.f, -158.f), 12.f * s, pal.ink);
    seg(t, P(-34.f, -158.f), P(34.f, -158.f), 7.f * s, pal.sackShade);
    ell(t, P(0.f, -154.f), 12.f * s, 12.f * s, pal.sackShade, pal.ink, 3.f * s);
    sf::Text d;
    d.setFont(fonts.victory());
    d.setString("$");
    d.setCharacterSize((unsigned)(86.f * s));
    d.setFillColor(pal.ink);
    sf::FloatRect bb = d.getLocalBounds();
    d.setOrigin(bb.left + bb.width / 2.f, bb.top + bb.height / 2.f);
    d.setPosition(P(0.f, -64.f));
    t.draw(d);
}

void BobArt::presenter(sf::RenderTarget& t, const Pal& pal, V c, float s, double time) {
    auto P = [&](float dx, float dy) { return V(c.x + dx * s, c.y + dy * s); };
    const float ol = 4.5f * s;
    sf::Color suit = pal.shirtB, white = pal.shirtA, hair = pal.mask;
    // jacket and shirt
    List<V> jk;
    jk.push_back(P(-150.f, 150.f)); jk.push_back(P(-140.f, 20.f)); jk.push_back(P(-70.f, -12.f)); jk.push_back(P(0.f, -4.f));
    jk.push_back(P(70.f, -12.f)); jk.push_back(P(140.f, 20.f)); jk.push_back(P(150.f, 150.f));
    blob(t, jk, suit, pal.ink, ol);
    List<V> sh;
    sh.push_back(P(-40.f, -8.f)); sh.push_back(P(0.f, 70.f)); sh.push_back(P(40.f, -8.f)); sh.push_back(P(0.f, 6.f));
    blob(t, sh, white, pal.ink, 3.f * s);
    List<V> tie;
    tie.push_back(P(-10.f, 6.f)); tie.push_back(P(10.f, 6.f)); tie.push_back(P(16.f, 90.f)); tie.push_back(P(0.f, 110.f)); tie.push_back(P(-16.f, 90.f));
    blob(t, tie, pal.rim, pal.ink, 3.f * s);
    // neck, head, ears
    ell(t, P(0.f, -22.f), 34.f * s, 26.f * s, pal.skinShade, pal.ink, 4.f * s);
    ell(t, P(-72.f, -96.f), 14.f * s, 20.f * s, pal.skinShade, pal.ink, 3.5f * s);
    ell(t, P(72.f, -96.f), 14.f * s, 20.f * s, pal.skinShade, pal.ink, 3.5f * s);
    ell(t, P(0.f, -92.f), 68.f * s, 76.f * s, pal.skin, pal.ink, ol);
    // hair with a side parting
    List<V> h;
    h.push_back(P(-72.f, -96.f)); h.push_back(P(-66.f, -142.f)); h.push_back(P(-20.f, -172.f)); h.push_back(P(40.f, -168.f)); h.push_back(P(74.f, -134.f));
    h.push_back(P(72.f, -96.f)); h.push_back(P(52.f, -128.f)); h.push_back(P(-6.f, -138.f)); h.push_back(P(-52.f, -124.f));
    blob(t, h, hair, pal.ink, 3.f * s);
    // glasses
    for (int side = -1; side <= 1; side += 2) {
        V lc = P((float)side * 32.f, -98.f);
        ell(t, lc, 26.f * s, 19.f * s, sf::Color(250, 250, 250), pal.ink, 4.5f * s);
        ell(t, lc + V((float)side * 2.f * s, 1.f * s), 6.5f * s, 6.5f * s, pal.ink, pal.ink, 0.f);
        ell(t, lc + V(-8.f * s, -7.f * s), 4.f * s, 3.f * s, sf::Color(255, 255, 255), sf::Color::Transparent, 0.f);
    }
    seg(t, P(-6.f, -98.f), P(6.f, -98.f), 4.5f * s, pal.ink);
    // brows, nose, talking mouth
    seg(t, P(-58.f, -128.f), P(-10.f, -124.f), 6.f * s, hair);
    seg(t, P(10.f, -124.f), P(58.f, -128.f), 6.f * s, hair);
    ell(t, P(4.f, -76.f), 12.f * s, 10.f * s, pal.skin, pal.ink, 3.5f * s);
    float open = 5.f + 7.f * (0.5f + 0.5f * (float)std::sin(time * 9.0));
    ell(t, P(0.f, -50.f), 17.f * s, open * s, sf::Color(70, 38, 38), pal.ink, 3.5f * s);
    // the paper he reads from, held in both hands
    sf::RectangleShape paper(V(130.f * s, 84.f * s));
    paper.setOrigin(65.f * s, 42.f * s);
    paper.setPosition(P(-6.f, 118.f));
    paper.setRotation(-6.f);
    paper.setFillColor(sf::Color(250, 250, 248));
    paper.setOutlineThickness(3.5f * s);
    paper.setOutlineColor(pal.ink);
    t.draw(paper);
    for (int i = 0; i < 4; ++i) seg(t, P(-54.f, 96.f + (float)i * 14.f), P(48.f - (float)i * 6.f, 92.f + (float)i * 14.f), 3.f * s, withAlpha(pal.ink, 0.7f));
    ell(t, P(-70.f, 130.f), 17.f * s, 15.f * s, pal.skin, pal.ink, 3.5f * s);
    ell(t, P(60.f, 124.f), 17.f * s, 15.f * s, pal.skin, pal.ink, 3.5f * s);
}


// ------------------------------------------------------------------------------------------------------------------------------------
// The full-body Bob.  Master coordinates: the feet are at (0, 0), the top of the beanie at about y = -372; everything is multiplied by `scale * 0.2`.
void BobArt::walker(sf::RenderTarget& t, V feet, float scale, double time, int pose, int facing, int outfit) {
    const Pal pal = Pal::Outfit(outfit);
    const float f = facing < 0 ? -1.f : 1.f, s = scale * 0.2f;
    const float ol = maxOf(5.f * s, 1.5f);
    const bool walking = pose == 1, cheer = pose == 2, busted = pose == 3;
    const float ph = (float)(time * 7.0), sw = walking ? std::sin(ph) : 0.f, cw = walking ? std::cos(ph) : 0.f;
    const float bob = walking ? -5.f * std::fabs(sw) : (cheer ? -10.f * std::fabs((float)std::sin(time * 6.0)) : -2.f * (float)std::sin(time * 2.0));
    auto P = [&](float dx, float dy) { return V(feet.x + f * dx * s, feet.y + (dy + bob) * s); };
    const sf::Color pants = pal.shirtB, shoe = sf::Color((sf::Uint8)(pal.sack.r * 0.55f), (sf::Uint8)(pal.sack.g * 0.45f), (sf::Uint8)(pal.sack.b * 0.4f));
    // legs: hips at y = -108; the swinging foot lifts
    for (int i = 0; i < 2; ++i) {
        float side = i == 0 ? -1.f : 1.f, swing = side * sw, lift = walking && side * cw > 0.f ? 14.f : 0.f;
        V hip = P(side * 22.f, -108.f), foot = V(P(side * 22.f + swing * 34.f, 0.f).x, feet.y - (12.f + lift) * s);
        if (busted || cheer) foot = P(side * 34.f, -10.f);
        limb(t, hip, foot, 36.f * s, pants, pal.ink, ol);
        ell(t, foot + V(f * 10.f * s, 2.f * s), 24.f * s, 13.f * s, shoe, pal.ink, ol);
    }
    // the loot sack on his back, behind the body
    ell(t, P(-58.f, -176.f), 44.f * s, 52.f * s, pal.sack, pal.ink, ol);
    ell(t, P(-46.f, -168.f), 24.f * s, 38.f * s, withAlpha(pal.sackShade, 0.6f), sf::Color::Transparent, 0.f);
    ell(t, P(-58.f, -230.f), 14.f * s, 9.f * s, pal.sackShade, pal.ink, ol);
    // the far arm (behind the body)
    V sh0 = P(-52.f, -210.f), hand0 = busted ? P(-78.f, -300.f) : cheer ? P(-76.f, -150.f) : P(-62.f - 22.f * sw, -126.f);
    limb(t, sh0, hand0, 28.f * s, pal.shirtB, pal.ink, ol);
    ell(t, hand0, 14.f * s, 14.f * s, pal.skin, pal.ink, ol);
    // the body: striped shirt
    List<V> body;
    body.push_back(P(-52.f, -222.f)); body.push_back(P(0.f, -230.f)); body.push_back(P(52.f, -222.f)); body.push_back(P(58.f, -170.f));
    body.push_back(P(48.f, -100.f)); body.push_back(P(0.f, -92.f)); body.push_back(P(-48.f, -100.f)); body.push_back(P(-58.f, -170.f));
    blob(t, body, pal.shirtA, pal.ink, ol);
    for (int i = 0; i < 5; ++i) {
        float y0 = -206.f + (float)i * 22.f;
        List<V> q;
        q.push_back(P(-55.f, y0)); q.push_back(P(55.f, y0)); q.push_back(P(52.f, y0 + 9.f)); q.push_back(P(-52.f, y0 + 9.f));
        sf::ConvexShape sh(4);
        for (size_t k = 0; k < 4; ++k) sh.setPoint(k, q[k]);
        sh.setFillColor(pal.shirtB);
        t.draw(sh);
    }
    // the near arm
    V sh1 = P(52.f, -210.f), hand1 = busted ? P(78.f, -300.f) : cheer ? P(84.f, -300.f - 14.f * (float)std::sin(time * 8.0)) : P(62.f + 22.f * sw, -126.f);
    limb(t, sh1, hand1, 28.f * s, pal.shirtA, pal.ink, ol);
    ell(t, hand1, 14.f * s, 14.f * s, pal.skin, pal.ink, ol);
    // the head (a big expressive head, small body: the look of the story scenes)
    const int expr = busted ? BobExpr::Shocked : cheer ? BobExpr::Grin : BobExpr::Smirk;
    head(t, pal, P(2.f, -292.f), 0.62f * s, expr, facing, 0.6f, time);
}
