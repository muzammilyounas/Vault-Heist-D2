#include "LogoArt.h"
#include <cmath>
#include "Cartoon.h"
#include "Theme.h"

namespace {
static void coin(sf::RenderTarget& t, const Fonts& f, sf::Vector2f c, float r, float tilt) {
    sf::CircleShape sh(r, 32);
    sh.setOrigin(r, r); sh.setPosition(c.x + 3.f, c.y + 4.f); sh.setFillColor(sf::Color(0, 0, 0, 90)); sh.setScale(std::fabs(std::cos(tilt)) * 0.3f + 0.7f, 1.f);
    t.draw(sh);
    sf::CircleShape d(r, 32);
    d.setOrigin(r, r); d.setPosition(c); d.setFillColor(Theme::Gold()); d.setOutlineThickness(r * 0.16f); d.setOutlineColor(Theme::Ink());
    d.setScale(std::fabs(std::cos(tilt)) * 0.3f + 0.7f, 1.f);
    t.draw(d);
    sf::CircleShape in(r * 0.66f, 32);
    in.setOrigin(r * 0.66f, r * 0.66f); in.setPosition(c); in.setFillColor(sf::Color(255, 226, 110)); in.setOutlineThickness(r * 0.07f); in.setOutlineColor(sf::Color(190, 130, 20));
    in.setScale(d.getScale());
    t.draw(in);
    drawText(t, f.hud(), "$", c.x, c.y - r * 0.62f, (unsigned)(r * 1.2f), sf::Color(150, 92, 10), true);
}
static void door(sf::RenderTarget& t, sf::Vector2f c, float R, double time) {
    sf::CircleShape sh(R, 80);
    sh.setOrigin(R, R); sh.setPosition(c.x + 8.f, c.y + 12.f); sh.setFillColor(sf::Color(0, 0, 0, 110)); t.draw(sh);
    sf::CircleShape o(R, 80);
    o.setOrigin(R, R); o.setPosition(c); o.setFillColor(sf::Color(70, 70, 112)); o.setOutlineThickness(9.f); o.setOutlineColor(Theme::Ink());
    t.draw(o);
    sf::CircleShape m(R * 0.78f, 80);
    m.setOrigin(R * 0.78f, R * 0.78f); m.setPosition(c); m.setFillColor(sf::Color(106, 106, 152)); m.setOutlineThickness(6.f); m.setOutlineColor(Theme::Ink());
    t.draw(m);
    for (int i = 0; i < 16; ++i) {
        float a = (float)i * 22.5f * 3.14159f / 180.f;
        sf::CircleShape b(R * 0.035f, 12);
        b.setOrigin(R * 0.035f, R * 0.035f); b.setPosition(c.x + R * 0.9f * std::cos(a), c.y + R * 0.9f * std::sin(a));
        b.setFillColor(Theme::Gold()); b.setOutlineThickness(2.f); b.setOutlineColor(Theme::Ink());
        t.draw(b);
    }
    for (int i = 0; i < 6; ++i) {
        sf::RectangleShape sp(sf::Vector2f(R * 0.66f, R * 0.07f));
        sp.setOrigin(0.f, R * 0.035f); sp.setPosition(c); sp.setRotation((float)(time * 8.0) + (float)i * 60.f);
        sp.setFillColor(sf::Color(44, 44, 80)); sp.setOutlineThickness(3.f); sp.setOutlineColor(Theme::Ink());
        t.draw(sp);
    }
    sf::CircleShape hub(R * 0.14f, 30);
    hub.setOrigin(R * 0.14f, R * 0.14f); hub.setPosition(c); hub.setFillColor(Theme::Gold()); hub.setOutlineThickness(5.f); hub.setOutlineColor(Theme::Ink());
    t.draw(hub);
}

static void diamond(sf::RenderTarget& t, sf::Vector2f c, float s, float tilt) {
    const sf::Vector2f p[6] = {sf::Vector2f(-1.f, -0.35f), sf::Vector2f(-0.55f, -0.85f), sf::Vector2f(0.55f, -0.85f), sf::Vector2f(1.f, -0.35f), sf::Vector2f(0.f, 1.f), sf::Vector2f(0.f, -0.35f)};
    sf::ConvexShape g(5);
    for (int i = 0; i < 5; ++i) g.setPoint((size_t)i, sf::Vector2f(p[i].x * s, p[i].y * s));
    g.setPosition(c); g.setRotation(tilt);
    g.setFillColor(sf::Color(54, 150, 236)); g.setOutlineThickness(s * 0.09f); g.setOutlineColor(Theme::Ink());
    t.draw(g);
    sf::ConvexShape top(4);
    top.setPoint(0, sf::Vector2f(-1.f * s, -0.35f * s)); top.setPoint(1, sf::Vector2f(-0.55f * s, -0.85f * s));
    top.setPoint(2, sf::Vector2f(0.55f * s, -0.85f * s)); top.setPoint(3, sf::Vector2f(1.f * s, -0.35f * s));
    top.setPosition(c); top.setRotation(tilt); top.setFillColor(sf::Color(150, 214, 255));
    t.draw(top);
    sf::ConvexShape facet(3);
    facet.setPoint(0, sf::Vector2f(-0.2f * s, -0.35f * s)); facet.setPoint(1, sf::Vector2f(0.2f * s, -0.35f * s)); facet.setPoint(2, sf::Vector2f(0.f, 0.8f * s));
    facet.setPosition(c); facet.setRotation(tilt); facet.setFillColor(sf::Color(30, 110, 210));
    t.draw(facet);
}
static void goldBar(sf::RenderTarget& t, sf::Vector2f c, float w, float h, float rot) {
    sf::ConvexShape b(4);
    b.setPoint(0, sf::Vector2f(-w * 0.5f, h * 0.5f)); b.setPoint(1, sf::Vector2f(w * 0.5f, h * 0.5f));
    b.setPoint(2, sf::Vector2f(w * 0.38f, -h * 0.5f)); b.setPoint(3, sf::Vector2f(-w * 0.38f, -h * 0.5f));
    b.setPosition(c); b.setRotation(rot); b.setFillColor(sf::Color(246, 178, 40)); b.setOutlineThickness(5.f); b.setOutlineColor(Theme::Ink());
    t.draw(b);
    sf::ConvexShape sh(4);
    sh.setPoint(0, sf::Vector2f(-w * 0.34f, -h * 0.4f)); sh.setPoint(1, sf::Vector2f(w * 0.34f, -h * 0.4f));
    sh.setPoint(2, sf::Vector2f(w * 0.3f, -h * 0.1f)); sh.setPoint(3, sf::Vector2f(-w * 0.3f, -h * 0.1f));
    sh.setPosition(c); sh.setRotation(rot); sh.setFillColor(sf::Color(255, 230, 130));
    t.draw(sh);
}
// the black burglar peeking over the lettering: dark head, ribbed beanie, glaring white eyes (hands are drawn after the letters)
static void robberHead(sf::RenderTarget& t, sf::Vector2f c, float s, double time) {
    float bob = 3.f * s * (float)std::sin(time * 2.0);
    c.y += bob;
    sf::CircleShape head(60.f * s, 48);
    head.setOrigin(60.f * s, 60.f * s); head.setPosition(c);
    head.setFillColor(sf::Color(34, 30, 34)); head.setOutlineThickness(6.f * s); head.setOutlineColor(Theme::Ink());
    t.draw(head);
    sf::ConvexShape dome(18);
    for (int i = 0; i < 18; ++i) {
        float a = 3.14159f + 3.14159f * (float)i / 17.f;
        dome.setPoint((size_t)i, sf::Vector2f(c.x + 64.f * s * std::cos(a), c.y - 26.f * s + 60.f * s * std::sin(a)));
    }
    dome.setFillColor(sf::Color(78, 72, 78)); dome.setOutlineThickness(6.f * s); dome.setOutlineColor(Theme::Ink());
    t.draw(dome);
    sf::RectangleShape band(sf::Vector2f(138.f * s, 26.f * s));              // ribbed folded brim
    band.setOrigin(69.f * s, 0.f); band.setPosition(c.x, c.y - 30.f * s);
    band.setFillColor(sf::Color(92, 86, 92)); band.setOutlineThickness(5.f * s); band.setOutlineColor(Theme::Ink());
    t.draw(band);
    for (int i = -4; i <= 4; ++i) {
        sf::RectangleShape rib(sf::Vector2f(3.f * s, 22.f * s));
        rib.setOrigin(1.5f * s, 0.f); rib.setPosition(c.x + (float)i * 14.f * s, c.y - 28.f * s);
        rib.setFillColor(sf::Color(52, 46, 52)); t.draw(rib);
    }
    for (int e = -1; e <= 1; e += 2) {                                      // angry white eyes
        sf::ConvexShape eye(4);
        eye.setPoint(0, sf::Vector2f(-17.f * s, -4.f * s * (float)e)); eye.setPoint(1, sf::Vector2f(14.f * s, 8.f * s));
        eye.setPoint(2, sf::Vector2f(16.f * s, 17.f * s)); eye.setPoint(3, sf::Vector2f(-12.f * s, 14.f * s));
        eye.setPosition(c.x + (float)e * 24.f * s, c.y + 6.f * s);
        eye.setScale((float)-e, 1.f);
        eye.setFillColor(sf::Color(250, 250, 250));
        t.draw(eye);
    }
}
static void fingers(sf::RenderTarget& t, sf::Vector2f c, float s) {
    for (int i = 0; i < 4; ++i) {
        sf::CircleShape f(15.f * s, 20);
        f.setOrigin(15.f * s, 15.f * s); f.setPosition(c.x + ((float)i - 1.5f) * 26.f * s, c.y - 4.f * s * (float)std::fabs((float)i - 1.5f));
        f.setFillColor(sf::Color(52, 48, 52)); f.setOutlineThickness(4.f * s); f.setOutlineColor(Theme::Ink());
        t.draw(f);
    }
}


} // namespace

void LogoArt::draw(sf::RenderTarget& w, const Fonts& fonts, sf::Vector2f centre, float scale, double t_) {
    // all master coordinates are written for a 1360x805 screen with the artwork around (680, 440); a scaled view maps them to `centre`
    sf::View base = w.getView();
    sf::View v = base;
    sf::Vector2f anchor(680.f, 440.f);
    v.setSize(base.getSize().x / scale, base.getSize().y / scale);
    v.setCenter(anchor.x - (centre.x - base.getCenter().x) / scale, anchor.y - (centre.y - base.getCenter().y) / scale);
    w.setView(v);
    const sf::Font& lf = fonts.logo();
    float bob = 3.f * (float)std::sin(t_ * 1.6);
    {   // warm glow behind everything
        sf::FloatRect g(380.f, 190.f, 640.f, 520.f);
        drawGlow(w, g, 200.f, Theme::Gold(), 0.22f + 0.08f * (float)std::sin(t_ * 2.0));
    }
    door(w, sf::Vector2f(700.f, 470.f + bob), 300.f, t_);
    goldBar(w, sf::Vector2f(300.f, 610.f), 130.f, 70.f, -24.f);
    goldBar(w, sf::Vector2f(370.f, 668.f), 120.f, 62.f, -6.f);
    goldBar(w, sf::Vector2f(1090.f, 640.f), 120.f, 64.f, 20.f);
    robberHead(w, sf::Vector2f(520.f, 178.f), 1.35f, t_);
    vault_.draw(w, lf, "VAULT", sf::Vector2f(680.f, 360.f + bob), 190, t_, 0.26f, vaultScheme_);
    fingers(w, sf::Vector2f(500.f, 248.f + bob), 1.3f);
    heist_.draw(w, lf, "HEIST", sf::Vector2f(680.f, 540.f + bob), 160, t_ + 1.9, 0.22f, heistScheme_);
    diamond(w, sf::Vector2f(930.f, 222.f + 6.f * (float)std::sin(t_ * 2.2)), 54.f, 12.f);
    coin(w, fonts, sf::Vector2f(300.f, 250.f), 32.f, (float)(t_ * 2.0));
    coin(w, fonts, sf::Vector2f(250.f, 360.f), 24.f, (float)(t_ * 2.6));
    coin(w, fonts, sf::Vector2f(1110.f, 380.f), 30.f, (float)(t_ * 2.3));
    coin(w, fonts, sf::Vector2f(1010.f, 700.f), 28.f, (float)(t_ * 1.9));
    coin(w, fonts, sf::Vector2f(240.f, 520.f), 20.f, (float)(t_ * 2.9));
    for (int i = 0; i < 9; ++i) {                                        // twinkling sparkles around the lettering
        float tw = 0.5f + 0.5f * (float)std::sin(t_ * 3.0 + i * 1.9);
        drawStar(w, sf::Vector2f(300.f + hash01(i + 11) * 760.f, 220.f + hash01(i + 31) * 420.f), 4.f + 8.f * tw, withAlpha(sf::Color(255, 244, 190), tw), (float)(t_ * 50.0 + i * 30));
    }
    w.setView(base);
}
