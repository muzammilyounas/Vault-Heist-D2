#include "ComicArt.h"
#include <cmath>
#include "BobArt.h"
#include "Characters.h"
#include "CityScene.h"
#include "Theme.h"
#include "ViewClip.h"

void ComicTiles::load(const std::string& assetDir) {
    const std::string d = assetDir + "/kenney/";
    sf::Texture* all[3] = {&brick, &stone, &planks};
    const char* names[3] = {"wall_brick_small_stone", "wall_stone", "floor_wood_planks_wide"};
    for (int i = 0; i < 3; ++i)
        if (all[i]->loadFromFile(d + names[i] + ".png")) {
            all[i]->setRepeated(true);
            all[i]->setSmooth(false);
        }
}

namespace {

struct Maths { static constexpr float Pi = 3.14159265f; };


sf::Color inkc() { return sf::Color(28, 22, 20); }
float smooth(float k) { k = clamp01(k); return k * k * (3.f - 2.f * k); }
sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float k) { return sf::Vector2f(a.x + (b.x - a.x) * k, a.y + (b.y - a.y) * k); }

void tile(sf::RenderTarget& t, const sf::Texture& tex, sf::FloatRect r, float scale) {
    if (tex.getSize().x == 0) return;
    sf::Sprite s(tex);
    s.setTextureRect(sf::IntRect(0, 0, (int)(r.width / scale) + 1, (int)(r.height / scale) + 1));
    s.setScale(scale, scale);
    s.setPosition(r.left, r.top);
    t.draw(s);
}

// a light wash over a texture so the line art stays readable
void wash(sf::RenderTarget& t, sf::FloatRect r, sf::Uint8 a) {
    sf::RectangleShape s(sf::Vector2f(r.width, r.height));
    s.setPosition(r.left, r.top);
    s.setFillColor(sf::Color(244, 244, 244, a));
    t.draw(s);
}

void line(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float th, sf::Color c) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.5f) return;
    sf::RectangleShape r(sf::Vector2f(len, th));
    r.setOrigin(0.f, th / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.f / Maths::Pi);
    r.setFillColor(c);
    t.draw(r);
}

void seg(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color c) { line(t, a, b, w, c); }

void box(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color(8, 6, 20), float th = 3.f) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setPosition(x, y);
    r.setFillColor(fill);
    r.setOutlineThickness(edge.a ? th : 0.f);
    r.setOutlineColor(edge);
    t.draw(r);
}

void dashed(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float th, sf::Color c, float dash) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 1.f) return;
    for (float s = 0.f; s < len; s += dash * 2.f) {
        float e = s + dash < len ? s + dash : len;
        line(t, a + d * (s / len), a + d * (e / len), th, c);
    }
}

// a spiky comic "burst" (outer / inner radius, `points` spikes)
void spiky(sf::RenderTarget& t, sf::Vector2f c, float outer, float inner, int points, sf::Color fill, sf::Color edge, float rotDeg) {
    sf::ConvexShape s((std::size_t)(points * 2));
    for (int i = 0; i < points * 2; ++i) {
        float a = (rotDeg + (float)i * 180.f / (float)points) * Maths::Pi / 180.f;
        float rad = (i % 2 == 0) ? outer : inner;
        s.setPoint((std::size_t)i, sf::Vector2f(c.x + rad * std::cos(a), c.y + rad * std::sin(a)));
    }
    s.setFillColor(fill);
    s.setOutlineThickness(4.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void vaultDoor(sf::RenderTarget& t, sf::Vector2f c, float R, float spin) {
    sf::CircleShape back(R + 14.f, 60);
    back.setOrigin(R + 14.f, R + 14.f);
    back.setPosition(c);
    back.setFillColor(sf::Color(250, 250, 250));
    back.setOutlineThickness(8.f);
    back.setOutlineColor(inkc());
    t.draw(back);
    sf::CircleShape door(R, 60);
    door.setOrigin(R, R);
    door.setPosition(c);
    door.setFillColor(sf::Color(150, 150, 150));
    door.setOutlineThickness(8.f);
    door.setOutlineColor(inkc());
    t.draw(door);
    sf::CircleShape face(R * 0.72f, 50);
    face.setOrigin(R * 0.72f, R * 0.72f);
    face.setPosition(c);
    face.setFillColor(sf::Color(196, 196, 196));
    face.setOutlineThickness(5.f);
    face.setOutlineColor(inkc());
    t.draw(face);
    for (int i = 0; i < 12; ++i) {
        float a = (float)i * 30.f * Maths::Pi / 180.f;
        sf::CircleShape bolt(8.f, 12);
        bolt.setOrigin(8.f, 8.f);
        bolt.setPosition(c.x + (R - 22.f) * std::cos(a), c.y + (R - 22.f) * std::sin(a));
        bolt.setFillColor(inkc());
        t.draw(bolt);
    }
    for (int i = 0; i < 6; ++i) {
        sf::RectangleShape sp(sf::Vector2f(R * 0.62f, 14.f));
        sp.setOrigin(0.f, 7.f);
        sp.setPosition(c);
        sp.setRotation(spin + (float)i * 60.f);
        sp.setFillColor(inkc());
        t.draw(sp);
    }
    sf::CircleShape hub(R * 0.12f, 24);
    hub.setOrigin(R * 0.12f, R * 0.12f);
    hub.setPosition(c);
    hub.setFillColor(sf::Color(250, 250, 250));
    hub.setOutlineThickness(5.f);
    hub.setOutlineColor(inkc());
    t.draw(hub);
}

void goldBar(sf::RenderTarget& t, sf::FloatRect r, float alpha) {
    sf::RectangleShape b(sf::Vector2f(r.width, r.height));
    b.setPosition(r.left, r.top);
    b.setFillColor(withAlpha(sf::Color(226, 226, 226), alpha));
    b.setOutlineThickness(5.f);
    b.setOutlineColor(withAlpha(inkc(), alpha));
    t.draw(b);
    sf::RectangleShape shine(sf::Vector2f(r.width * 0.5f, 7.f));       // a highlight so it reads as metal
    shine.setPosition(r.left + r.width * 0.15f, r.top + 12.f);
    shine.setFillColor(withAlpha(sf::Color(255, 255, 255), alpha));
    t.draw(shine);
}

void coin(sf::RenderTarget& t, sf::Vector2f c, float r) {
    sf::CircleShape s(r);
    s.setOrigin(r, r);
    s.setPosition(c);
    s.setFillColor(sf::Color(250, 250, 250));
    s.setOutlineThickness(4.f);
    s.setOutlineColor(inkc());
    t.draw(s);
}

// ------------------------------------------------------------------------------------------------------------------------
// shared pieces of the TV scenes
void wallpaper(sf::RenderTarget& t, sf::FloatRect r) {
    sf::RectangleShape wall(sf::Vector2f(r.width, r.height));
    wall.setFillColor(sf::Color(198, 198, 198));
    t.draw(wall);
    for (float x = 0.f; x < r.width; x += 64.f) {
        sf::RectangleShape st(sf::Vector2f(26.f, r.height));
        st.setPosition(x, 0.f);
        st.setFillColor(sf::Color(176, 176, 176));
        t.draw(st);
    }
    sf::RectangleShape fl(sf::Vector2f(r.width, 90.f));
    fl.setPosition(0.f, r.height - 90.f);
    fl.setFillColor(sf::Color(122, 122, 122));
    fl.setOutlineThickness(4.f);
    fl.setOutlineColor(inkc());
    t.draw(fl);
}

// the TV set (antenna, cabinet, bezel, knobs, speaker); returns the screen rectangle
sf::FloatRect tvFrame(sf::RenderTarget& t, sf::FloatRect cab) {
    line(t, sf::Vector2f(cab.left + cab.width * 0.46f, cab.top + 6.f), sf::Vector2f(cab.left + cab.width * 0.34f, cab.top - 62.f), 7.f, inkc());
    line(t, sf::Vector2f(cab.left + cab.width * 0.54f, cab.top + 6.f), sf::Vector2f(cab.left + cab.width * 0.68f, cab.top - 54.f), 7.f, inkc());
    drawRoundRect(t, sf::FloatRect(cab.left + 14.f, cab.top + 14.f, cab.width, cab.height), 46.f, sf::Color(70, 70, 70, 150), sf::Color::Transparent, 0.f);
    drawRoundRect(t, cab, 46.f, sf::Color(104, 104, 104), inkc(), 7.f);
    const float sideW = cab.width * 0.20f;
    sf::FloatRect scr(cab.left + 36.f, cab.top + 36.f, cab.width - sideW - 56.f, cab.height - 72.f);
    drawRoundRect(t, sf::FloatRect(scr.left - 12.f, scr.top - 12.f, scr.width + 24.f, scr.height + 24.f), 34.f, sf::Color(58, 58, 58), inkc(), 5.f);
    for (int i = 0; i < 2; ++i) {
        sf::CircleShape kn(cab.width * 0.04f, 24);
        kn.setOrigin(kn.getRadius(), kn.getRadius());
        kn.setPosition(cab.left + cab.width - sideW * 0.5f - 6.f, cab.top + 100.f + (float)i * 96.f);
        kn.setFillColor(sf::Color(150, 150, 150));
        kn.setOutlineThickness(5.f);
        kn.setOutlineColor(inkc());
        t.draw(kn);
        line(t, kn.getPosition(), kn.getPosition() + sf::Vector2f(14.f, -14.f), 6.f, inkc());
    }
    for (int i = 0; i < 6; ++i)
        line(t, sf::Vector2f(cab.left + cab.width - sideW + 10.f, cab.top + cab.height - 170.f + (float)i * 14.f), sf::Vector2f(cab.left + cab.width - 24.f, cab.top + cab.height - 170.f + (float)i * 14.f), 5.f, inkc());
    return scr;
}

void tvTicker(sf::RenderTarget& t, const Fonts& fonts, sf::FloatRect scr, const std::string& msg, float p) {
    sf::RectangleShape tick(sf::Vector2f(scr.width, 46.f));
    tick.setPosition(scr.left, scr.top + scr.height - 46.f);
    tick.setFillColor(sf::Color(36, 36, 36));
    t.draw(tick);
    float tw = textWidth(fonts.hud(), msg, 26);
    float off = std::fmod(p * 90.f, tw);
    drawText(t, fonts.hud(), msg, scr.left + 10.f - off, scr.top + scr.height - 42.f, 26, sf::Color(250, 250, 250), false);
    drawText(t, fonts.hud(), msg, scr.left + 10.f - off + tw, scr.top + scr.height - 42.f, 26, sf::Color(250, 250, 250), false);
    for (float y = scr.top; y < scr.top + scr.height; y += 6.f)
        line(t, sf::Vector2f(scr.left, y), sf::Vector2f(scr.left + scr.width, y), 1.5f, sf::Color(40, 40, 40, 36));
}

void newsTags(sf::RenderTarget& t, const Fonts& fonts, sf::FloatRect scr, float p) {
    drawRoundRect(t, sf::FloatRect(scr.left + 14.f, scr.top + 14.f, 160.f, 54.f), 8.f, sf::Color(40, 40, 40), inkc(), 4.f);
    drawText(t, fonts.victory(), "NEWS 1", scr.left + 94.f, scr.top + 22.f, 30, sf::Color(250, 250, 250), true);
    if (std::sin(p * 6.f) > -0.3f) {
        drawRoundRect(t, sf::FloatRect(scr.left + scr.width - 100.f, scr.top + 18.f, 82.f, 36.f), 8.f, sf::Color(250, 250, 250), inkc(), 4.f);
        drawText(t, fonts.victory(), "LIVE", scr.left + scr.width - 59.f, scr.top + 21.f, 22, inkc(), true);
    }
}

// a wavy power cable from the TV to the wall socket
void cableAndSocket(sf::RenderTarget& t, sf::Vector2f from, sf::Vector2f socket) {
    List<sf::Vector2f> pts;
    for (int i = 0; i <= 12; ++i) {
        float k = (float)i / 12.f;
        pts.push_back(sf::Vector2f(from.x + (socket.x - from.x) * k + 26.f * std::sin(k * 9.f), from.y + (socket.y - from.y) * k + 40.f * std::sin(k * 3.14f)));
    }
    for (size_t i = 0; i + 1 < pts.size(); ++i) line(t, pts[i], pts[i + 1], 7.f, inkc());
    drawRoundRect(t, sf::FloatRect(socket.x - 6.f, socket.y - 40.f, 54.f, 80.f), 8.f, sf::Color(232, 232, 232), inkc(), 4.f);
    for (int i = 0; i < 2; ++i) line(t, sf::Vector2f(socket.x + 12.f + (float)i * 18.f, socket.y - 14.f), sf::Vector2f(socket.x + 12.f + (float)i * 18.f, socket.y + 10.f), 5.f, inkc());
}

// ------------------------------------------------------------------------------------------------------------------------
// FLASHBACK ("Previously, in the Living Vault ...") - the heist of Deliverable 1 in five pictures

// flashback 1: the vault door nobody could crack, its rooms growing like a tree (the guard's patrol visits them in order); Bob peeks round the corner
void fbTraversal(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour) {
    tile(t, tiles.stone, r, 4.f);
    wash(t, r, 168);
    vaultDoor(t, sf::Vector2f(r.width * 0.84f, r.height * 0.52f), 170.f, p * 6.f);
    const float cx = r.width * 0.43f, top = 80.f, dx = 140.f, dy = 150.f;
    const int par[7] = {-1, 0, 0, 1, 1, 2, 2};
    const int order[7] = {1, 2, 5, 3, 4, 6, 7};              // the order a guard visits them (preorder)
    sf::Vector2f pos[7];
    for (int i = 0; i < 7; ++i) {
        int lvl = i == 0 ? 0 : (i < 3 ? 1 : 2);
        float off = lvl == 0 ? 0.f : (lvl == 1 ? (i == 1 ? -dx : dx) : ((float)(i - 3) - 1.5f) * dx * 0.78f);
        pos[i] = sf::Vector2f(cx + off, top + (float)lvl * dy);
    }
    for (int i = 1; i < 7; ++i) {
        float k = smooth((p - 0.1f - 0.18f * (float)i) / 0.3f);
        if (k > 0.f) line(t, pos[par[i]], lerp(pos[par[i]], pos[i], k), 8.f, inkc());
    }
    for (int i = 0; i < 7; ++i) {
        float k = i == 0 ? smooth(p / 0.4f) : smooth((p - 0.05f - 0.18f * (float)i) / 0.3f);
        if (k <= 0.f) continue;
        sf::CircleShape room(38.f * (0.6f + 0.4f * easeOutBack(k)), 28);
        room.setOrigin(room.getRadius(), room.getRadius());
        room.setPosition(pos[i]);
        room.setFillColor(i == 0 ? sf::Color(170, 170, 170) : sf::Color(250, 250, 250));
        room.setOutlineThickness(5.f);
        room.setOutlineColor(inkc());
        t.draw(room);
    }
    // the patrol: numbers 1..7 stamped in the order the guard visits the rooms
    for (int i = 0; i < 7; ++i) {
        float k = smooth((p - 1.9f - 0.28f * (float)(order[i] - 1)) / 0.3f);
        if (k <= 0.f) continue;
        sf::Vector2f c = pos[i] + sf::Vector2f(34.f, -34.f);
        spiky(t, c, 24.f * easeOutBack(k), 16.f * easeOutBack(k), 9, sf::Color(250, 250, 250), inkc(), 0.f);
        drawText(t, fonts.hud(), std::to_string(order[i]), c.x, c.y - 14.f, 26, inkc(), true);
    }
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    sf::FloatRect peekArea(0.f, 0.f, r.width * 0.24f, r.height);                 // Bob peeks round the corner of the left wall
    sf::RectangleShape corner(sf::Vector2f(120.f, r.height));
    corner.setPosition(0.f, 0.f);
    corner.setFillColor(sf::Color(96, 96, 98));
    corner.setOutlineThickness(5.f);
    corner.setOutlineColor(inkc());
    t.draw(corner);
    (void)peekArea;
    BobArt::head(t, pal, sf::Vector2f(190.f, r.height - 170.f + 4.f * std::sin(p * 2.f)), 0.8f, p > 2.6f ? BobExpr::Grin : BobExpr::Worried, 1, 1.f, time);
}

// flashback 2: three rooms out of balance rotate into a balanced tree, the loot ends up sorted; Bob grins, the Lazy Architect yawns
void fbRotation(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour) {
    tile(t, tiles.stone, r, 4.f);
    wash(t, r, 170);
    const float cx = r.width * 0.5f, top = 90.f;
    sf::Vector2f a0(cx - 150.f, top + 20.f), b0(cx, top + 170.f), c0(cx + 150.f, top + 320.f);      // a chain: 10 - 20 - 30 (lopsided)
    sf::Vector2f a1(cx - 160.f, top + 190.f), b1(cx, top + 20.f), c1(cx + 160.f, top + 190.f);      // after the left rotation: balanced
    float k = smooth((p - 1.4f) / 1.5f);
    sf::Vector2f A = lerp(a0, a1, k), B = lerp(b0, b1, k), C = lerp(c0, c1, k);
    line(t, A, B, 9.f, inkc());
    line(t, B, C, 9.f, inkc());
    auto room = [&](sf::Vector2f c, const char* v, sf::Color fill) {
        sf::CircleShape d(46.f, 30);
        d.setOrigin(46.f, 46.f);
        d.setPosition(c);
        d.setFillColor(fill);
        d.setOutlineThickness(5.f);
        d.setOutlineColor(inkc());
        t.draw(d);
        drawText(t, fonts.hud(), v, c.x, c.y - 28.f, 44, inkc(), true);
    };
    room(A, "10", sf::Color(250, 250, 250));
    room(C, "30", sf::Color(250, 250, 250));
    room(B, "20", sf::Color(170, 170, 170));
    for (int i = 0; i < 3; ++i) {                                              // swirl marks while it turns
        float a = (float)(p * 3.0 + i * 2.094);
        sf::CircleShape dot(7.f);
        dot.setOrigin(7.f, 7.f);
        dot.setPosition(B.x + 84.f * std::cos(a), B.y + 84.f * std::sin(a));
        dot.setFillColor(k > 0.f && k < 1.f ? inkc() : sf::Color(0, 0, 0, 0));
        t.draw(dot);
    }
    for (int i = 0; i < 5; ++i) {                                              // the sorted loot: gold bars from the smallest to the largest
        float kk = smooth((p - 2.2f - 0.25f * (float)i) / 0.35f);
        if (kk <= 0.f) continue;
        float h = 46.f + 34.f * (float)i;
        goldBar(t, sf::FloatRect(r.width * 0.34f + (float)i * 78.f, r.height - 30.f - h * kk, 62.f, h), 1.f);
    }
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    BobArt::torso(t, pal, sf::Vector2f(180.f, r.height - 250.f), 0.9f, 1, false, time);
    BobArt::head(t, pal, sf::Vector2f(188.f, r.height - 348.f), 0.9f, p > 2.6f ? BobExpr::Grin : BobExpr::Smirk, 1, 1.f, time);
    // the Lazy Architect: a presenter-like man in a hard hat, yawning on the right
    sf::Vector2f arch(r.width * 0.86f, r.height - 150.f);
    BobArt::presenter(t, pal, arch, 1.0f, time * 0.4);
    sf::CircleShape hat(66.f, 30);
    hat.setOrigin(66.f, 66.f);
    hat.setScale(1.f, 0.62f);
    hat.setPosition(arch.x, arch.y - 168.f);
    hat.setFillColor(sf::Color(226, 226, 226));
    hat.setOutlineThickness(5.f);
    hat.setOutlineColor(inkc());
    t.draw(hat);
    sf::RectangleShape brim(sf::Vector2f(150.f, 14.f));
    brim.setOrigin(75.f, 7.f);
    brim.setPosition(arch.x, arch.y - 150.f);
    brim.setFillColor(sf::Color(190, 190, 190));
    brim.setOutlineThickness(4.f);
    brim.setOutlineColor(inkc());
    t.draw(brim);
}

// flashback 3: but one last trick: the silent alarm lights up behind the painting
void fbAlarm(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour) {
    tile(t, tiles.stone, r, 4.f);
    wash(t, r, 160);
    sf::FloatRect frame(r.width * 0.46f, 56.f, 400.f, 290.f);
    sf::RectangleShape fr(sf::Vector2f(frame.width, frame.height));
    fr.setPosition(frame.left, frame.top);
    fr.setFillColor(sf::Color(120, 120, 120));
    fr.setOutlineThickness(8.f);
    fr.setOutlineColor(inkc());
    t.draw(fr);
    sf::RectangleShape canvas(sf::Vector2f(frame.width - 44.f, frame.height - 44.f));
    canvas.setPosition(frame.left + 22.f, frame.top + 22.f);
    canvas.setFillColor(sf::Color(238, 238, 238));
    canvas.setOutlineThickness(4.f);
    canvas.setOutlineColor(inkc());
    t.draw(canvas);
    sf::ConvexShape hill(3);
    hill.setPoint(0, sf::Vector2f(frame.left + 30.f, frame.top + frame.height - 26.f));
    hill.setPoint(1, sf::Vector2f(frame.left + 150.f, frame.top + 120.f));
    hill.setPoint(2, sf::Vector2f(frame.left + 270.f, frame.top + frame.height - 26.f));
    hill.setFillColor(sf::Color(170, 170, 170));
    hill.setOutlineThickness(4.f);
    hill.setOutlineColor(inkc());
    t.draw(hill);
    coin(t, sf::Vector2f(frame.left + frame.width - 90.f, frame.top + 90.f), 30.f);
    sf::Vector2f lamp(frame.left + frame.width + 60.f, frame.top + 70.f);
    bool on = p > 0.5f && std::sin(p * 11.f) > -0.2f;
    if (on)
        for (int i = 0; i < 10; ++i) {
            float a = (float)(i * 36.0 + p * 40.0) * Maths::Pi / 180.f;
            line(t, lamp + sf::Vector2f(std::cos(a) * 50.f, std::sin(a) * 50.f), lamp + sf::Vector2f(std::cos(a) * 104.f, std::sin(a) * 104.f), 9.f, colour ? sf::Color(255, 90, 60) : sf::Color(255, 255, 255));
        }
    sf::CircleShape bulb(36.f);
    bulb.setOrigin(36.f, 36.f);
    bulb.setPosition(lamp);
    bulb.setFillColor(on ? (colour ? sf::Color(240, 50, 40) : sf::Color(255, 255, 255)) : sf::Color(150, 150, 150));       // the alarm lamp glows red
    bulb.setOutlineThickness(6.f);
    bulb.setOutlineColor(inkc());
    t.draw(bulb);
    sf::RectangleShape base(sf::Vector2f(84.f, 22.f));
    base.setOrigin(42.f, 0.f);
    base.setPosition(lamp.x, lamp.y + 30.f);
    base.setFillColor(sf::Color(110, 110, 110));
    base.setOutlineThickness(5.f);
    base.setOutlineColor(inkc());
    t.draw(base);
    if (p > 0.5f) {
        float k = easeOutBack(clamp01((p - 0.5f) / 0.35f));
        spiky(t, sf::Vector2f(r.width * 0.60f, 450.f), 150.f * k, 98.f * k, 14, colour ? sf::Color(240, 50, 40) : sf::Color(250, 250, 250), inkc(), p * 12.f);       // a red burst with yellow lettering
        drawRole(t, fonts, TypeRole::Victory, "BZZZT!", r.width * 0.60f, 408.f, 58, true, colour ? sf::Color(255, 226, 60) : sf::Color(40, 40, 40));
    }
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    float shake = p > 0.5f ? 3.f * std::sin(p * 40.f) : 0.f;
    BobArt::sack(t, pal, fonts, sf::Vector2f(r.width * 0.07f, r.height - 8.f), 0.9f);
    BobArt::torso(t, pal, sf::Vector2f(r.width * 0.25f + shake, r.height - 250.f), 0.95f, 1, false, time);
    BobArt::head(t, pal, sf::Vector2f(r.width * 0.25f + 8.f + shake, r.height - 354.f), 0.95f, p > 0.5f ? BobExpr::Shocked : BobExpr::Smirk, 1, 1.f, time);
}

// ------------------------------------------------------------------------------------------------------------------------
// INTRO: Bob watches the evening news

// 1: Bob in his armchair, remote in hand, smug, watching the news about the vault job; his loot sack leans against the chair
void inTvBob(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    wallpaper(t, r);
    cableAndSocket(t, sf::Vector2f(130.f, r.height - 140.f), sf::Vector2f(30.f, r.height - 120.f));
    sf::FloatRect scr = tvFrame(t, sf::FloatRect(110.f, 64.f, 680.f, 450.f));
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    {
        ViewClip clip(t, scr);
        sf::RectangleShape bg(sf::Vector2f(scr.width, scr.height));
        bg.setPosition(scr.left, scr.top);
        bg.setFillColor(sf::Color(216, 216, 216));
        t.draw(bg);
        BobArt::presenter(t, pal, sf::Vector2f(scr.left + scr.width * 0.50f, scr.top + scr.height * 0.80f), 1.55f, time);
        newsTags(t, fonts, scr, p);
        tvTicker(t, fonts, scr, "BREAKING NEWS  *  BANK VAULT EMPTY  *  NO SUSPECTS  *  ", p);
    }
    BobArt::armchair(t, pal, sf::Vector2f(1010.f, r.height - 24.f), 0.96f);
    float bob = 3.f * std::sin(p * 1.6f);
    BobArt::torso(t, pal, sf::Vector2f(992.f, 352.f + bob), 0.96f, -1, true, time);
    BobArt::head(t, pal, sf::Vector2f(984.f, 262.f + bob), 0.96f, BobExpr::Smirk, -1, 1.f, time);
    BobArt::armchairFront(t, pal, sf::Vector2f(1010.f, r.height - 24.f), 0.96f);
    BobArt::sack(t, pal, fonts, sf::Vector2f(1218.f, r.height - 10.f), 0.78f);
}

// the TV with Inspector Vex at his podium (shared by intro 3)
void tvVex(sf::RenderTarget& t, sf::FloatRect scr, float p, double time, const Fonts& fonts) {
    ViewClip clip(t, scr);
    sf::RectangleShape bg(sf::Vector2f(scr.width, scr.height));
    bg.setPosition(scr.left, scr.top);
    bg.setFillColor(sf::Color(214, 214, 214));
    t.draw(bg);
    for (int i = 0; i < 14; ++i) {
        sf::RectangleShape b(sf::Vector2f(34.f, 60.f + 90.f * hash01(i + 70)));
        b.setPosition(scr.left + 10.f + (float)i * 38.f, scr.top + 250.f - b.getSize().y * 0.4f);
        b.setFillColor(sf::Color(170, 170, 170));
        b.setOutlineThickness(3.f);
        b.setOutlineColor(inkc());
        t.draw(b);
    }
    const float tremble = 2.f * std::sin(p * 30.f);
    Characters::guard(t, sf::Vector2f(scr.left + scr.width * 0.5f + tremble, scr.top + scr.height + 34.f), 4.3f, time, GuardPose::Angry, 1);
    sf::FloatRect pod(scr.left + 90.f, scr.top + scr.height - 92.f, 340.f, 120.f);
    drawRoundRect(t, pod, 12.f, sf::Color(120, 120, 120), inkc(), 5.f);
    for (int i = 0; i < 2; ++i) {
        line(t, sf::Vector2f(pod.left + 150.f + (float)i * 50.f, pod.top), sf::Vector2f(pod.left + 160.f + (float)i * 50.f, pod.top - 46.f), 5.f, inkc());
        sf::CircleShape mic(13.f);
        mic.setOrigin(13.f, 13.f);
        mic.setPosition(pod.left + 160.f + (float)i * 50.f, pod.top - 54.f);
        mic.setFillColor(sf::Color(70, 70, 70));
        mic.setOutlineThickness(4.f);
        mic.setOutlineColor(inkc());
        t.draw(mic);
    }
    newsTags(t, fonts, scr, p);
    tvTicker(t, fonts, scr, "INSPECTOR VEX: NOBODY LEAVES THE CITY  *  ", p);
}

// 3: Inspector Vex takes the microphone; Bob's smirk is gone
void inTvVex(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    wallpaper(t, r);
    cableAndSocket(t, sf::Vector2f(130.f, r.height - 140.f), sf::Vector2f(30.f, r.height - 120.f));
    sf::FloatRect scr = tvFrame(t, sf::FloatRect(110.f, 64.f, 680.f, 450.f));
    tvVex(t, scr, p, time, fonts);
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    BobArt::armchair(t, pal, sf::Vector2f(1010.f, r.height - 24.f), 0.96f);
    float shake = p > 0.8f ? 2.5f * std::sin(p * 38.f) : 0.f;
    BobArt::torso(t, pal, sf::Vector2f(992.f + shake, 352.f), 0.96f, -1, true, time);
    BobArt::head(t, pal, sf::Vector2f(984.f + shake, 262.f), 0.96f, p > 0.8f ? BobExpr::Shocked : BobExpr::Smirk, -1, 1.f, time);
    BobArt::armchairFront(t, pal, sf::Vector2f(1010.f, r.height - 24.f), 0.96f);
    BobArt::sack(t, pal, fonts, sf::Vector2f(1218.f, r.height - 10.f), 0.78f);
    if (p > 0.8f) {
        float k = easeOutBack(clamp01((p - 0.8f) / 0.3f));
        spiky(t, sf::Vector2f(880.f, 120.f), 54.f * k, 32.f * k, 9, sf::Color(250, 250, 250), inkc(), p * 20.f);
        drawText(t, fonts.victory(), "!", 880.f, 80.f, 50, inkc(), true);
    }
}

// 4: the TV shows the lockdown: a map of streets with roadblocks and patrol cars (the graph of the game); Bob peeks in at the bottom
void inTvLockdown(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    wallpaper(t, r);
    sf::FloatRect scr = tvFrame(t, sf::FloatRect(150.f, 24.f, 980.f, 560.f));
    {
        ViewClip clip(t, scr);
        sf::RectangleShape bg(sf::Vector2f(scr.width, scr.height));
        bg.setPosition(scr.left, scr.top);
        bg.setFillColor(sf::Color(196, 196, 196));
        t.draw(bg);
        const sf::Vector2f v[8] = {
            sf::Vector2f(scr.left + 90.f, scr.top + 240.f), sf::Vector2f(scr.left + 230.f, scr.top + 120.f), sf::Vector2f(scr.left + 230.f, scr.top + 360.f),
            sf::Vector2f(scr.left + 380.f, scr.top + 240.f), sf::Vector2f(scr.left + 520.f, scr.top + 110.f), sf::Vector2f(scr.left + 520.f, scr.top + 380.f),
            sf::Vector2f(scr.left + 660.f, scr.top + 240.f), sf::Vector2f(scr.left + 380.f, scr.top + 410.f)};
        const int e[11][2] = {{0, 1}, {0, 2}, {1, 2}, {1, 3}, {2, 3}, {3, 4}, {3, 5}, {4, 6}, {5, 6}, {2, 7}, {7, 5}};
        for (int i = 0; i < 11; ++i) line(t, v[e[i][0]], v[e[i][1]], 12.f, sf::Color(70, 70, 72));
        for (int i = 0; i < 11; ++i) line(t, v[e[i][0]], v[e[i][1]], 3.f, sf::Color(236, 236, 236));
        for (int i = 0; i < 8; ++i) {                                          // districts
            sf::CircleShape d(i == 0 || i == 6 ? 26.f : 19.f, 24);
            d.setOrigin(d.getRadius(), d.getRadius());
            d.setPosition(v[i]);
            d.setFillColor(sf::Color(250, 250, 250));
            d.setOutlineThickness(5.f);
            d.setOutlineColor(inkc());
            t.draw(d);
        }
        // roadblocks appear one after the other on the streets (red crosses), and a patrol car circles
        for (int i = 0; i < 11; ++i) {
            float k = smooth((p - 0.4f - 0.2f * (float)i) / 0.3f);
            if (k <= 0.f) continue;
            sf::Vector2f m = (v[e[i][0]] + v[e[i][1]]) * 0.5f;
            spiky(t, m, 22.f * easeOutBack(k), 14.f * easeOutBack(k), 8, sf::Color(40, 40, 40), inkc(), 0.f);
            line(t, m + sf::Vector2f(-9.f, -9.f), m + sf::Vector2f(9.f, 9.f), 5.f, sf::Color(250, 250, 250));
            line(t, m + sf::Vector2f(-9.f, 9.f), m + sf::Vector2f(9.f, -9.f), 5.f, sf::Color(250, 250, 250));
        }
        drawRoundRect(t, sf::FloatRect(scr.left + 20.f, scr.top + 14.f, 360.f, 60.f), 8.f, sf::Color(30, 30, 30), inkc(), 4.f);
        drawText(t, fonts.victory(), "CITY LOCKDOWN", scr.left + 200.f, scr.top + 22.f, 36, sf::Color(250, 250, 250), true);
        tvTicker(t, fonts, scr, "EVERY STREET IS WATCHED  *  ROADBLOCKS ON ALL ROADS  *  ", p);
    }
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    BobArt::head(t, pal, sf::Vector2f(1190.f, r.height - 40.f + 4.f * std::sin(p * 3.f)), 0.62f, BobExpr::Worried, -1, 1.f, time);
}

// 5: Bob unrolls the street map of the city (the title card is added by the player)
void inMap(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour) {
    tile(t, tiles.planks, r, 4.f);
    wash(t, r, 150);
    float k = smooth(p / 1.0f);
    sf::FloatRect paper(r.width * 0.34f, 60.f, 700.f * k, 470.f);
    sf::RectangleShape sh(sf::Vector2f(paper.width, paper.height));
    sh.setPosition(paper.left + 10.f, paper.top + 12.f);
    sh.setFillColor(sf::Color(120, 120, 120, 150));
    t.draw(sh);
    sf::RectangleShape pa(sf::Vector2f(paper.width, paper.height));
    pa.setPosition(paper.left, paper.top);
    pa.setFillColor(sf::Color(250, 250, 250));
    pa.setOutlineThickness(5.f);
    pa.setOutlineColor(inkc());
    t.draw(pa);
    sf::RectangleShape rollL(sf::Vector2f(26.f, paper.height + 24.f));
    rollL.setPosition(paper.left + paper.width - 4.f, paper.top - 12.f);
    rollL.setFillColor(sf::Color(206, 206, 206));
    rollL.setOutlineThickness(4.f);
    rollL.setOutlineColor(inkc());
    t.draw(rollL);
    if (k >= 1.f) {
        const sf::Vector2f v[8] = {
            sf::Vector2f(paper.left + 80.f, paper.top + 240.f), sf::Vector2f(paper.left + 220.f, paper.top + 100.f), sf::Vector2f(paper.left + 220.f, paper.top + 380.f),
            sf::Vector2f(paper.left + 360.f, paper.top + 240.f), sf::Vector2f(paper.left + 500.f, paper.top + 90.f), sf::Vector2f(paper.left + 500.f, paper.top + 390.f),
            sf::Vector2f(paper.left + 620.f, paper.top + 240.f), sf::Vector2f(paper.left + 360.f, paper.top + 420.f)};
        const int e[11][2] = {{0, 1}, {0, 2}, {1, 2}, {1, 3}, {2, 3}, {3, 4}, {3, 5}, {4, 6}, {5, 6}, {2, 7}, {7, 5}};
        float ek = smooth((p - 1.0f) / 0.8f);
        for (int i = 0; i < 11; ++i) line(t, v[e[i][0]], lerp(v[e[i][0]], v[e[i][1]], ek), 6.f, inkc());
        const int route[5] = {0, 1, 3, 4, 6};
        float rk = smooth((p - 1.7f) / 1.0f);
        for (int i = 0; i < 4; ++i) {
            float seg0 = (float)i / 4.f, seg1 = (float)(i + 1) / 4.f;
            float kk = clamp01((rk - seg0) / (seg1 - seg0));
            if (kk > 0.f) dashed(t, v[route[i]], lerp(v[route[i]], v[route[i + 1]], kk), 10.f, sf::Color(90, 90, 90), 14.f);
        }
        for (int i = 0; i < 8; ++i) {
            sf::CircleShape d(i == 0 || i == 6 ? 24.f : 18.f, 24);
            d.setOrigin(d.getRadius(), d.getRadius());
            d.setPosition(v[i]);
            d.setFillColor(i == 0 ? sf::Color(170, 170, 170) : (i == 6 ? sf::Color(255, 255, 255) : sf::Color(236, 236, 236)));
            d.setOutlineThickness(5.f);
            d.setOutlineColor(inkc());
            t.draw(d);
        }
        drawText(t, fonts.ui(), "VAULT", v[0].x, v[0].y + 30.f, 22, inkc(), true);
        drawText(t, fonts.ui(), "AIRFIELD", v[6].x - 6.f, v[6].y + 30.f, 22, inkc(), true);
    }
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    BobArt::sack(t, pal, fonts, sf::Vector2f(r.width * 0.06f, r.height - 8.f), 0.85f);
    BobArt::torso(t, pal, sf::Vector2f(r.width * 0.22f, r.height - 250.f), 0.95f, 1, false, time);
    BobArt::head(t, pal, sf::Vector2f(r.width * 0.22f + 6.f, r.height - 350.f + 3.f * std::sin(p * 2.4f)), 0.95f, p > 2.0f ? BobExpr::Grin : BobExpr::Smirk, 1, 1.f, time);
}

// ---- act cutscenes (dark spotlight style) -----------------------------------------------------------------------------------------------------

// a WANTED poster pinned to a wall: Bob's masked face, "WANTED", a reward
void wantedPoster(sf::RenderTarget& t, const Fonts& fonts, sf::Vector2f c, float scale, float rotDeg) {
    sf::Transform tr;
    tr.translate(c).rotate(rotDeg).scale(scale, scale);
    sf::RenderStates st(tr);
    sf::RectangleShape sh(sf::Vector2f(210.f, 290.f));
    sh.setOrigin(105.f, 145.f);
    sh.setPosition(8.f, 10.f);
    sh.setFillColor(sf::Color(0, 0, 0, 110));
    t.draw(sh, st);
    sf::RectangleShape paper(sf::Vector2f(210.f, 290.f));
    paper.setOrigin(105.f, 145.f);
    paper.setFillColor(sf::Color(232, 218, 176));
    paper.setOutlineThickness(3.f);
    paper.setOutlineColor(sf::Color(40, 30, 24));
    t.draw(paper, st);
    sf::RectangleShape tear(sf::Vector2f(60.f, 24.f));                         // a torn corner
    tear.setOrigin(30.f, 12.f);
    tear.setPosition(95.f, 135.f);
    tear.setRotation(35.f);
    tear.setFillColor(sf::Color(60, 52, 46));
    t.draw(tear, st);
    sf::Text title;
    title.setFont(fonts.victory());
    title.setString("WANTED");
    title.setCharacterSize(44);
    title.setFillColor(sf::Color(60, 30, 24));
    sf::FloatRect tb = title.getLocalBounds();
    title.setOrigin(tb.left + tb.width / 2.f, 0.f);
    title.setPosition(0.f, -138.f);
    t.draw(title, st);
    sf::CircleShape face(48.f, 32);                                            // Bob's face: striped beanie, mask, grin
    face.setOrigin(48.f, 48.f);
    face.setPosition(0.f, -10.f);
    face.setFillColor(sf::Color(244, 226, 196));
    face.setOutlineThickness(4.f);
    face.setOutlineColor(sf::Color(40, 30, 24));
    t.draw(face, st);
    sf::RectangleShape mask(sf::Vector2f(100.f, 26.f));
    mask.setOrigin(50.f, 13.f);
    mask.setPosition(0.f, -16.f);
    mask.setFillColor(sf::Color(40, 30, 24));
    t.draw(mask, st);
    for (int i = 0; i < 2; ++i) {
        sf::CircleShape eye(7.f);
        eye.setOrigin(7.f, 7.f);
        eye.setPosition(-20.f + (float)i * 40.f, -16.f);
        eye.setFillColor(sf::Color(250, 250, 240));
        t.draw(eye, st);
    }
    sf::RectangleShape beanie(sf::Vector2f(100.f, 34.f));
    beanie.setOrigin(50.f, 34.f);
    beanie.setPosition(0.f, -44.f);
    beanie.setFillColor(sf::Color(176, 56, 56));
    beanie.setOutlineThickness(3.f);
    beanie.setOutlineColor(sf::Color(40, 30, 24));
    t.draw(beanie, st);
    sf::Text rew;
    rew.setFont(fonts.victory());
    rew.setString("REWARD");
    rew.setCharacterSize(30);
    rew.setFillColor(sf::Color(60, 30, 24));
    sf::FloatRect rb = rew.getLocalBounds();
    rew.setOrigin(rb.left + rb.width / 2.f, 0.f);
    rew.setPosition(0.f, 56.f);
    t.draw(rew, st);
    sf::Text amt;
    amt.setFont(fonts.victory());
    amt.setString("$ $ $");
    amt.setCharacterSize(36);
    amt.setFillColor(sf::Color(60, 30, 24));
    sf::FloatRect ab = amt.getLocalBounds();
    amt.setOrigin(ab.left + ab.width / 2.f, 0.f);
    amt.setPosition(0.f, 92.f);
    t.draw(amt, st);
    for (int i = 0; i < 2; ++i) {                                              // two pins
        sf::CircleShape pin(7.f);
        pin.setOrigin(7.f, 7.f);
        pin.setPosition(-80.f + (float)i * 160.f, -134.f);
        pin.setFillColor(sf::Color(190, 60, 50));
        pin.setOutlineThickness(2.f);
        pin.setOutlineColor(sf::Color(40, 30, 24));
        t.draw(pin, st);
    }
}

// act 1: night in the vault district.  Bob sneaks along the street past his own WANTED poster while a searchlight sweeps the road.
void sceneAct1(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts) {
    CityScene::draw(t, sf::Vector2f(r.width, r.height), 1, time, RobberPose::Walk, 0.f, false);
    const float groundY = r.height * 0.80f;
    // a searchlight from a roof on the right sweeping across the street
    sf::Vector2f src(r.width * 0.90f, r.height * 0.20f);
    float aim = 200.f + 38.f * std::sin(p * 0.9f);
    for (int i = 0; i < 2; ++i) {
        float w = i == 0 ? 8.f : 4.f;
        sf::ConvexShape cone(3);
        cone.setPoint(0, src);
        cone.setPoint(1, src + sf::Vector2f(std::cos((aim - w) * Maths::Pi / 180.f), std::sin((aim - w) * Maths::Pi / 180.f)) * 1100.f);
        cone.setPoint(2, src + sf::Vector2f(std::cos((aim + w) * Maths::Pi / 180.f), std::sin((aim + w) * Maths::Pi / 180.f)) * 1100.f);
        cone.setFillColor(sf::Color(255, 244, 200, i == 0 ? 52 : 66));
        t.draw(cone);
    }
    // the bank's side wall (right of the lamp): brick, a cornice, and Bob's own WANTED poster
    sf::FloatRect wall(r.width * 0.60f, r.height * 0.10f, r.width * 0.27f, groundY - r.height * 0.10f);
    sf::RectangleShape base(sf::Vector2f(wall.width, wall.height));
    base.setPosition(wall.left, wall.top);
    base.setFillColor(sf::Color(70, 58, 60));
    base.setOutlineThickness(5.f);
    base.setOutlineColor(sf::Color(18, 14, 16));
    t.draw(base);
    if (tiles.brick.getSize().x) {
        sf::Sprite s(tiles.brick);
        s.setTextureRect(sf::IntRect(0, 0, (int)(wall.width / 3.f), (int)(wall.height / 3.f)));
        s.setScale(3.f, 3.f);
        s.setPosition(wall.left, wall.top);
        s.setColor(sf::Color(150, 124, 120));
        t.draw(s);
    }
    sf::RectangleShape cornice(sf::Vector2f(wall.width + 24.f, 22.f));
    cornice.setPosition(wall.left - 12.f, wall.top - 14.f);
    cornice.setFillColor(sf::Color(96, 84, 84));
    cornice.setOutlineThickness(4.f);
    cornice.setOutlineColor(sf::Color(18, 14, 16));
    t.draw(cornice);
    float flap = 1.5f * std::sin(p * 2.2f);
    wantedPoster(t, fonts, sf::Vector2f(wall.left + wall.width * 0.5f, wall.top + wall.height * 0.46f), 1.0f, -5.f + flap);
    // a street lamp with a warm pool of light
    sf::RectangleShape pole(sf::Vector2f(12.f, 310.f));
    pole.setPosition(r.width * 0.50f, groundY - 310.f);
    pole.setFillColor(sf::Color(28, 26, 32));
    t.draw(pole);
    for (int i = 0; i < 6; ++i) {
        sf::CircleShape glow(210.f - (float)i * 28.f, 40);
        glow.setOrigin(glow.getRadius(), glow.getRadius());
        glow.setPosition(r.width * 0.50f + 6.f, groundY - 306.f);
        glow.setFillColor(sf::Color(255, 214, 130, 16 + i * 4));
        t.draw(glow);
    }
    // Bob, big in the foreground, tiptoeing from the left towards his poster
    float k = smooth(p / 11.f);
    float bx = r.width * (0.17f + 0.33f * k);
    float by = groundY + 78.f;
    float dip = std::fabs(std::sin(p * 5.f)) * 8.f;
    Characters::robber(t, sf::Vector2f(bx, by - dip), 4.0f, time, RobberPose::Walk, 1, 0);
    // dust motes drifting in the lamp light
    for (int i = 0; i < 26; ++i) {
        float x = std::fmod(hash01(i + 400) * r.width + p * (6.f + 9.f * hash01(i + 450)), r.width);
        float y = r.height * 0.15f + std::fmod(hash01(i + 500) * r.height * 0.7f + p * 5.f, r.height * 0.7f);
        sf::CircleShape m(1.6f + 1.6f * hash01(i + 520));
        m.setPosition(x, y);
        m.setFillColor(sf::Color(255, 240, 200, (sf::Uint8)(60 + 80 * hash01(i + 540))));
        t.draw(m);
    }
}

// ---- shared bits of the act scenes --------------------------------------------------------------------------------------------------------------
void dustMotes(sf::RenderTarget& t, sf::FloatRect r, float p, sf::Color col, int n) {
    for (int i = 0; i < n; ++i) {
        float x = std::fmod(hash01(i + 400) * r.width + p * (6.f + 9.f * hash01(i + 450)), r.width);
        float y = r.height * 0.1f + std::fmod(hash01(i + 500) * r.height * 0.8f + p * 5.f, r.height * 0.8f);
        sf::CircleShape m(1.6f + 1.6f * hash01(i + 520));
        m.setPosition(x, y);
        sf::Color c = col;
        c.a = (sf::Uint8)(60 + 80 * hash01(i + 540));
        m.setFillColor(c);
        t.draw(m);
    }
}

// a police car seen from the side with flashing lights and a headlight beam
void policeCarSide(sf::RenderTarget& t, sf::Vector2f c, float s, float p) {
    auto P = [&](float dx, float dy) { return sf::Vector2f(c.x + dx * s, c.y + dy * s); };
    bool red = std::fmod(p, 0.5f) < 0.25f;
    sf::ConvexShape beam(3);                                                   // headlight beam
    beam.setPoint(0, P(170.f, -34.f));
    beam.setPoint(1, P(520.f, -90.f));
    beam.setPoint(2, P(520.f, 30.f));
    beam.setFillColor(sf::Color(255, 244, 200, 36));
    t.draw(beam);
    sf::RectangleShape body(sf::Vector2f(320.f * s, 66.f * s));
    body.setOrigin(160.f * s, 33.f * s);
    body.setPosition(c);
    body.setFillColor(sf::Color(236, 238, 246));
    body.setOutlineThickness(4.f * s);
    body.setOutlineColor(sf::Color(8, 6, 20));
    t.draw(body);
    sf::RectangleShape stripe(sf::Vector2f(318.f * s, 14.f * s));
    stripe.setOrigin(159.f * s, 7.f * s);
    stripe.setPosition(P(0.f, 8.f));
    stripe.setFillColor(sf::Color(40, 70, 170));
    t.draw(stripe);
    sf::ConvexShape cab(4);
    cab.setPoint(0, P(-80.f, -33.f)); cab.setPoint(1, P(-50.f, -76.f)); cab.setPoint(2, P(70.f, -76.f)); cab.setPoint(3, P(110.f, -33.f));
    cab.setFillColor(sf::Color(200, 210, 232));
    cab.setOutlineThickness(4.f * s);
    cab.setOutlineColor(sf::Color(8, 6, 20));
    t.draw(cab);
    for (int i = 0; i < 2; ++i) {
        sf::RectangleShape light(sf::Vector2f(30.f * s, 14.f * s));
        light.setPosition(P(-24.f + (float)i * 32.f, -90.f));
        bool on = (i == 0) == red;
        light.setFillColor(i == 0 ? (on ? sf::Color(255, 60, 60) : sf::Color(110, 30, 30)) : (on ? sf::Color(40, 60, 120) : sf::Color(90, 170, 255)));
        light.setOutlineThickness(3.f * s);
        light.setOutlineColor(sf::Color(8, 6, 20));
        t.draw(light);
    }
    sf::CircleShape glow(120.f * s, 36);
    glow.setOrigin(120.f * s, 120.f * s);
    glow.setPosition(P(-6.f, -84.f));
    glow.setFillColor(red ? sf::Color(255, 50, 50, 50) : sf::Color(70, 150, 255, 50));
    t.draw(glow);
    for (int i = 0; i < 2; ++i) {
        sf::CircleShape wh(30.f * s, 24);
        wh.setOrigin(30.f * s, 30.f * s);
        wh.setPosition(P(-96.f + (float)i * 190.f, 34.f));
        wh.setFillColor(sf::Color(30, 28, 40));
        wh.setOutlineThickness(4.f * s);
        wh.setOutlineColor(sf::Color(8, 6, 20));
        t.draw(wh);
        sf::CircleShape hub(12.f * s, 16);
        hub.setOrigin(12.f * s, 12.f * s);
        hub.setPosition(wh.getPosition());
        hub.setFillColor(sf::Color(170, 176, 196));
        t.draw(hub);
    }
}

// act 2: dusk, sirens.  Bob (big, over his shoulder) runs with the sack while a police car closes in behind him.
void sceneAct2(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts) {
    CityScene::draw(t, sf::Vector2f(r.width, r.height), 2, time, RobberPose::Walk, 0.f, false);
    const float gy = r.height * 0.80f;
    for (int i = 0; i < 16; ++i) {                                              // speed lines: the street rushes past
        float y = r.height * 0.12f + hash01(i + 600) * r.height * 0.8f;
        float x = std::fmod(hash01(i + 640) * r.width - p * (500.f + 300.f * hash01(i + 680)), r.width + 200.f);
        if (x < -200.f) x += r.width + 200.f;
        sf::RectangleShape ln(sf::Vector2f(80.f + 120.f * hash01(i + 700), 3.f));
        ln.setPosition(x, y);
        ln.setFillColor(sf::Color(255, 255, 255, 44));
        t.draw(ln);
    }
    float closing = 0.5f * smooth(p / 10.f);                                     // the car creeps closer during the cutscene
    policeCarSide(t, sf::Vector2f(r.width * (0.18f + closing * 0.35f), gy + 56.f), 1.05f, p);
    Pal pal = Pal::Colour();
    BobArt::sack(t, pal, fonts, sf::Vector2f(r.width * 0.95f, r.height + 6.f), 0.85f);
    BobArt::torso(t, pal, sf::Vector2f(r.width * 0.74f, r.height - 215.f), 1.0f, -1, false, time);
    BobArt::head(t, pal, sf::Vector2f(r.width * 0.74f, r.height - 312.f + 4.f * std::sin(p * 9.f)), 1.0f, BobExpr::Worried, -1, 1.f, time);
    bool red = std::fmod(p, 0.5f) < 0.25f;                                       // the sirens colour the whole scene
    sf::RectangleShape wash2(sf::Vector2f(r.width, r.height));
    wash2.setFillColor(red ? sf::Color(255, 40, 40, 26) : sf::Color(60, 120, 255, 26));
    t.draw(wash2);
}

// act 3: under the bridge: a brick tunnel, a swinging lantern, a pinned plan (the tunnel network as a tree) and Bob with a shovel
void sceneAct3(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts) {
    sf::RectangleShape base(sf::Vector2f(r.width, r.height));
    base.setFillColor(sf::Color(18, 24, 40));
    t.draw(base);
    if (tiles.brick.getSize().x) {
        sf::Sprite s(tiles.brick);
        s.setTextureRect(sf::IntRect(0, 0, (int)(r.width / 3.f), (int)(r.height / 3.f)));
        s.setScale(3.f, 3.f);
        s.setColor(sf::Color(96, 116, 150));
        t.draw(s);
    }
    for (int i = 0; i < 4; ++i) {                                               // wooden support beams
        float x = r.width * (0.10f + 0.27f * (float)i);
        box(t, x, 0.f, 26.f, r.height, sf::Color(92, 64, 44), sf::Color(10, 8, 20), 4.f);
    }
    box(t, 0.f, r.height * 0.86f, r.width, r.height * 0.14f, sf::Color(54, 40, 34), sf::Color(10, 8, 20), 4.f);                    // dirt floor
    // the lantern, swinging
    float sw = 12.f * std::sin(p * 1.6f);
    sf::Vector2f top(r.width * 0.5f, 0.f), lan(r.width * 0.5f + sw, 150.f);
    seg(t, top, lan, 4.f, sf::Color(20, 16, 24));
    box(t, lan.x - 22.f, lan.y - 6.f, 44.f, 64.f, sf::Color(255, 210, 110), sf::Color(10, 8, 20), 4.f);
    box(t, lan.x - 26.f, lan.y - 14.f, 52.f, 12.f, sf::Color(40, 34, 44), sf::Color(10, 8, 20), 3.f);
    for (int i = 0; i < 7; ++i) {
        sf::CircleShape g(260.f - (float)i * 34.f, 48);
        g.setOrigin(g.getRadius(), g.getRadius());
        g.setPosition(lan.x, lan.y + 30.f);
        g.setFillColor(sf::Color(255, 190, 90, (sf::Uint8)(10 + i * 4)));
        t.draw(g);
    }
    // the plan: the cheapest network of tunnels, drawn as a tree
    sf::Vector2f pc(r.width * 0.78f, r.height * 0.40f);
    sf::RectangleShape paper(sf::Vector2f(250.f, 200.f));
    paper.setOrigin(125.f, 100.f);
    paper.setPosition(pc);
    paper.setRotation(3.f);
    paper.setFillColor(sf::Color(236, 226, 190));
    paper.setOutlineThickness(4.f);
    paper.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(paper);
    const sf::Vector2f v[6] = {pc + sf::Vector2f(-86.f, -52.f), pc + sf::Vector2f(-8.f, -66.f), pc + sf::Vector2f(80.f, -34.f), pc + sf::Vector2f(-60.f, 30.f), pc + sf::Vector2f(20.f, 14.f), pc + sf::Vector2f(86.f, 56.f)};
    const int e[9][2] = {{0, 1}, {1, 2}, {0, 3}, {1, 4}, {3, 4}, {2, 4}, {4, 5}, {2, 5}, {3, 5}};
    const bool tree[9] = {true, true, true, true, false, false, true, false, false};     // the tunnels Bob digs: a minimum spanning tree
    for (int i = 0; i < 9; ++i) {
        float k = tree[i] ? smooth((p - 1.0f - 0.45f * (float)i) / 0.5f) : 1.f;
        seg(t, v[e[i][0]], tree[i] ? v[e[i][0]] + (v[e[i][1]] - v[e[i][0]]) * k : v[e[i][1]], tree[i] ? 7.f : 3.f, tree[i] ? sf::Color(60, 160, 90) : sf::Color(120, 110, 100));
    }
    for (int i = 0; i < 6; ++i) {
        sf::CircleShape d(12.f, 20);
        d.setOrigin(12.f, 12.f);
        d.setPosition(v[i]);
        d.setFillColor(sf::Color(250, 244, 226));
        d.setOutlineThickness(3.f);
        d.setOutlineColor(sf::Color(10, 8, 20));
        t.draw(d);
    }
    // Bob with a shovel, digging; a pile of dirt grows beside him
    Pal pal = Pal::Colour();
    float dig = std::sin(p * 3.2f);
    BobArt::torso(t, pal, sf::Vector2f(r.width * 0.30f, r.height - 215.f), 1.0f, 1, false, time);
    BobArt::head(t, pal, sf::Vector2f(r.width * 0.30f + 6.f, r.height - 312.f), 1.0f, BobExpr::Grin, 1, 1.f, time);
    sf::Vector2f hand(r.width * 0.30f + 110.f, r.height - 170.f + 16.f * dig);
    sf::Vector2f tip(r.width * 0.30f + 236.f, r.height - 86.f + 8.f * dig);
    seg(t, hand, tip, 12.f, sf::Color(10, 8, 20));
    seg(t, hand, tip, 8.f, sf::Color(150, 110, 70));
    sf::ConvexShape blade(4);
    blade.setPoint(0, tip + sf::Vector2f(-22.f, -8.f)); blade.setPoint(1, tip + sf::Vector2f(22.f, -8.f)); blade.setPoint(2, tip + sf::Vector2f(18.f, 36.f)); blade.setPoint(3, tip + sf::Vector2f(-18.f, 36.f));
    blade.setFillColor(sf::Color(170, 176, 196));
    blade.setOutlineThickness(3.f);
    blade.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(blade);
    sf::CircleShape pile(90.f + 12.f * smooth(p / 10.f), 24);
    pile.setOrigin(pile.getRadius(), pile.getRadius());
    pile.setScale(1.f, 0.45f);
    pile.setPosition(r.width * 0.56f, r.height * 0.90f);
    pile.setFillColor(sf::Color(84, 62, 48));
    pile.setOutlineThickness(4.f);
    pile.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(pile);
    dustMotes(t, r, p, sf::Color(255, 226, 170), 30);
    (void)fonts;
}

// act 4: the building site: a board with a task diagram (arrows = "this must happen first") and two crew members; Bob plans it
void sceneAct4(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts) {
    CityScene::draw(t, sf::Vector2f(r.width, r.height), 4, time, RobberPose::Walk, 0.f, false);
    Pal pal = Pal::Colour();
    // the board
    sf::FloatRect board(r.width * 0.34f, r.height * 0.10f, r.width * 0.46f, r.height * 0.56f);
    box(t, board.left + 10.f, board.top + 12.f, board.width, board.height, sf::Color(0, 0, 0, 110), sf::Color::Transparent, 0.f);
    box(t, board.left, board.top, board.width, board.height, sf::Color(240, 238, 226), sf::Color(80, 60, 40), 8.f);
    drawText(t, fonts.victory(), "THE PLAN", board.left + board.width / 2.f, board.top + 8.f, 30, sf::Color(190, 50, 60), true);
    const sf::Vector2f n[6] = {sf::Vector2f(board.left + 70.f, board.top + 100.f), sf::Vector2f(board.left + 70.f, board.top + 220.f), sf::Vector2f(board.left + 200.f, board.top + 100.f),
                               sf::Vector2f(board.left + 200.f, board.top + 220.f), sf::Vector2f(board.left + 340.f, board.top + 160.f), sf::Vector2f(board.left + 460.f, board.top + 160.f)};
    const int e[7][2] = {{0, 2}, {1, 2}, {1, 3}, {2, 4}, {3, 4}, {4, 5}, {3, 5}};
    for (int i = 0; i < 7; ++i) {
        float k = smooth((p - 0.6f - 0.5f * (float)i) / 0.5f);
        sf::Vector2f a = n[e[i][0]], b = n[e[i][1]], tipp = a + (b - a) * k;
        seg(t, a, tipp, 5.f, sf::Color(30, 26, 40));
        if (k >= 1.f) {                                                          // an arrowhead
            sf::Vector2f d = b - a;
            float len = std::sqrt(d.x * d.x + d.y * d.y);
            sf::Vector2f u = d / len, nn(-u.y, u.x), tipP = b - u * 27.f, base2 = tipP - u * 20.f;            // the head stops at the edge of the node
            sf::ConvexShape ar(3);
            ar.setPoint(0, tipP); ar.setPoint(1, base2 + nn * 11.f); ar.setPoint(2, base2 - nn * 11.f);
            ar.setFillColor(sf::Color(30, 26, 40));
            t.draw(ar);
        }
    }
    for (int i = 0; i < 6; ++i) {
        sf::CircleShape d(24.f, 28);
        d.setOrigin(24.f, 24.f);
        d.setPosition(n[i]);
        d.setFillColor(i < 3 ? sf::Color(120, 210, 250) : sf::Color(255, 160, 80));       // two crews: two colours
        d.setOutlineThickness(4.f);
        d.setOutlineColor(sf::Color(30, 26, 40));
        t.draw(d);
        drawText(t, fonts.hud(), std::string(1, (char)('A' + i)), n[i].x, n[i].y - 17.f, 30, sf::Color(30, 26, 40), true);
    }
    // Bob points at the plan with a marker; a crew member with a hard hat listens
    BobArt::torso(t, pal, sf::Vector2f(r.width * 0.17f, r.height - 215.f), 1.0f, 1, false, time);
    BobArt::head(t, pal, sf::Vector2f(r.width * 0.17f + 6.f, r.height - 312.f), 1.0f, BobExpr::Smirk, 1, 1.f, time);
    sf::Vector2f hand(r.width * 0.17f + 128.f, r.height - 190.f);
    sf::Vector2f tipp(board.left + 30.f + 14.f * std::sin(p * 2.f), board.top + board.height - 30.f);
    seg(t, hand, tipp, 12.f, sf::Color(10, 8, 20));
    seg(t, hand, tipp, 7.f, sf::Color(220, 60, 70));
    BobArt::presenter(t, pal, sf::Vector2f(r.width * 0.90f, r.height - 150.f), 0.85f, time * 0.3);
    sf::CircleShape hat(58.f, 28);
    hat.setOrigin(58.f, 58.f);
    hat.setScale(1.f, 0.62f);
    hat.setPosition(r.width * 0.90f, r.height - 150.f - 160.f);
    hat.setFillColor(sf::Color(250, 190, 40));
    hat.setOutlineThickness(4.f);
    hat.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(hat);
    dustMotes(t, r, p, sf::Color(255, 220, 160), 22);
}

// act 5: dawn at the airfield: Bob runs for the plane with the loot; the sun rises behind it
void sceneAct5(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts) {
    CityScene::draw(t, sf::Vector2f(r.width, r.height), 5, time, RobberPose::Walk, 0.f, false);
    const float gy = r.height * 0.80f;
    // a big plane on the runway with its door open and a little staircase
    sf::Vector2f c(r.width * 0.70f, gy - 66.f);
    box(t, c.x - 250.f, c.y - 40.f, 520.f, 90.f, sf::Color(244, 244, 252), sf::Color(10, 8, 20), 5.f);
    sf::ConvexShape nose(3);
    nose.setPoint(0, c + sf::Vector2f(270.f, -40.f)); nose.setPoint(1, c + sf::Vector2f(270.f, 50.f)); nose.setPoint(2, c + sf::Vector2f(340.f, 14.f));
    nose.setFillColor(sf::Color(244, 244, 252));
    nose.setOutlineThickness(5.f);
    nose.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(nose);
    sf::ConvexShape tail(4);
    tail.setPoint(0, c + sf::Vector2f(-250.f, -40.f)); tail.setPoint(1, c + sf::Vector2f(-290.f, -150.f)); tail.setPoint(2, c + sf::Vector2f(-200.f, -150.f)); tail.setPoint(3, c + sf::Vector2f(-150.f, -40.f));
    tail.setFillColor(sf::Color(226, 70, 70));
    tail.setOutlineThickness(5.f);
    tail.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(tail);
    sf::ConvexShape wing(4);
    wing.setPoint(0, c + sf::Vector2f(-30.f, 30.f)); wing.setPoint(1, c + sf::Vector2f(90.f, 30.f)); wing.setPoint(2, c + sf::Vector2f(30.f, 100.f)); wing.setPoint(3, c + sf::Vector2f(-60.f, 100.f));
    wing.setFillColor(sf::Color(206, 212, 232));
    wing.setOutlineThickness(5.f);
    wing.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(wing);
    for (int i = 0; i < 7; ++i) box(t, c.x - 120.f + (float)i * 44.f, c.y - 22.f, 24.f, 24.f, sf::Color(120, 190, 240), sf::Color(10, 8, 20), 3.f);
    box(t, c.x + 140.f, c.y - 30.f, 50.f, 74.f, sf::Color(30, 26, 44), sf::Color(10, 8, 20), 4.f);                                   // the open door
    for (int i = 0; i < 4; ++i) box(t, c.x + 90.f - (float)i * 18.f, c.y + 50.f - (float)i * -14.f, 18.f, 18.f, sf::Color(150, 150, 170), sf::Color(10, 8, 20), 2.f);
    // propeller blur
    sf::CircleShape prop(34.f, 24);
    prop.setOrigin(34.f, 34.f);
    prop.setScale(0.25f, 1.f);
    prop.setPosition(c + sf::Vector2f(330.f, 14.f));
    prop.setFillColor(sf::Color(255, 255, 255, (sf::Uint8)(60 + 40 * std::sin(p * 40.f))));
    t.draw(prop);
    // runway lights
    for (int i = 0; i < 14; ++i) {
        sf::CircleShape l(5.f);
        l.setOrigin(5.f, 5.f);
        l.setPosition(40.f + (float)i * 84.f, gy + 36.f);
        l.setFillColor(std::fmod(p * 4.f - (float)i * 0.3f, 2.f) < 1.f ? sf::Color(255, 240, 150) : sf::Color(150, 120, 60));
        t.draw(l);
    }
    Pal pal = Pal::Colour();
    float k = smooth(p / 11.f);
    float bx = r.width * (0.18f + 0.10f * k);
    BobArt::sack(t, pal, fonts, sf::Vector2f(bx - 150.f, r.height + 6.f), 0.85f);
    BobArt::torso(t, pal, sf::Vector2f(bx, r.height - 215.f + 4.f * std::sin(p * 8.f)), 1.0f, 1, false, time);
    BobArt::head(t, pal, sf::Vector2f(bx + 6.f, r.height - 312.f + 4.f * std::sin(p * 8.f)), 1.0f, BobExpr::Grin, 1, 1.f, time);
    dustMotes(t, r, p, sf::Color(255, 230, 170), 24);
}

// intro 4: Bob peeks through the window blinds: searchlights sweep the roofs and a police car crawls past a roadblock
void inWindow(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    wallpaper(t, r);
    sf::FloatRect win(r.width * 0.30f, 46.f, r.width * 0.62f, r.height - 110.f);
    box(t, win.left - 16.f, win.top - 16.f, win.width + 32.f, win.height + 32.f, sf::Color(150, 150, 150), inkc(), 5.f);
    {
        ViewClip clip(t, win);
        box(t, win.left, win.top, win.width, win.height, sf::Color(70, 70, 82), sf::Color(0, 0, 0, 0));
        for (int i = 0; i < 9; ++i) {                                           // far roofs
            float bw = 70.f + 40.f * hash01(i + 900), bh = 90.f + 130.f * hash01(i + 920);
            box(t, win.left + (float)i * win.width / 8.5f - 20.f, win.top + win.height - 90.f - bh, bw, bh + 40.f, sf::Color(48 + (i % 3) * 8, 48 + (i % 3) * 8, 60), inkc(), 3.f);
            for (int w = 0; w < 4; ++w) box(t, win.left + (float)i * win.width / 8.5f - 8.f + (float)(w % 2) * 26.f, win.top + win.height - 80.f - bh + 16.f + (float)(w / 2) * 30.f, 12.f, 16.f, sf::Color(200, 200, 150), sf::Color(0, 0, 0, 0));
        }
        box(t, win.left, win.top + win.height - 90.f, win.width, 90.f, sf::Color(40, 40, 46), inkc(), 3.f);               // the street
        for (int i = 0; i < 8; ++i) box(t, win.left + (float)i * 110.f + 20.f, win.top + win.height - 48.f, 56.f, 6.f, sf::Color(220, 200, 90), sf::Color(0, 0, 0, 0));
        for (int b = 0; b < 2; ++b) {                                           // road barriers with stripes
            float bx = win.left + win.width * (0.18f + 0.55f * (float)b);
            for (int k = 0; k < 4; ++k) box(t, bx + (float)k * 22.f, win.top + win.height - 84.f, 22.f, 18.f, k % 2 ? sf::Color(240, 240, 240) : sf::Color(200, 60, 40), inkc(), 2.f);
        }
        float cx = win.left + win.width * 1.1f - std::fmod(p * 60.f, win.width * 1.0f);
        policeCarSide(t, sf::Vector2f(cx, win.top + win.height - 40.f), 0.65f, p);
        for (int i = 0; i < 2; ++i) {                                           // two searchlight beams sweep the sky
            float ox = win.left + win.width * (0.3f + 0.4f * (float)i), oy = win.top + win.height - 70.f;
            float ang = 0.55f * std::sin(p * 0.9f + (float)i * 2.1f);
            sf::ConvexShape bm(3);
            bm.setPoint(0, sf::Vector2f(ox, oy));
            bm.setPoint(1, sf::Vector2f(ox + std::sin(ang - 0.14f) * 700.f, oy - std::cos(ang - 0.14f) * 700.f));
            bm.setPoint(2, sf::Vector2f(ox + std::sin(ang + 0.14f) * 700.f, oy - std::cos(ang + 0.14f) * 700.f));
            bm.setFillColor(sf::Color(255, 255, 230, 70));
            t.draw(bm);
        }
        float pull = smooth(p / 1.2f);                                          // the blinds: raised a little, one slat bent for Bob's eyes
        for (int i = 0; i < 12; ++i) {
            float sy = win.top + (float)i * 15.f * (1.f - 0.45f * pull);
            box(t, win.left, sy, win.width, 12.f, sf::Color(214, 214, 214), inkc(), 3.f);
        }
        box(t, win.left, win.top + 12.f * 15.f * (1.f - 0.45f * pull) - 2.f, win.width, 8.f, sf::Color(170, 170, 170), inkc(), 3.f);
    }
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    float bx = r.width * 0.15f;
    float bob = 3.f * std::sin(p * 2.f);
    BobArt::torso(t, pal, sf::Vector2f(bx, r.height - 190.f + bob), 1.05f, 1, false, time);
    BobArt::head(t, pal, sf::Vector2f(bx + 10.f, r.height - 300.f + bob), 1.05f, BobExpr::Worried, 1, 1.f, time);
    BobArt::sweat(t, pal, sf::Vector2f(bx + 90.f, r.height - 370.f + bob), 1.f);
    BobArt::sack(t, pal, fonts, sf::Vector2f(r.width * 0.04f, r.height - 8.f), 0.75f);
}


// ---- the finale (five pictures, same ink grading as the intro) ---------------------------------------------------------------------------------

// a small side view of the getaway plane; `c` = middle of the fuselage, s = scale, bank = nose-up angle in degrees
void planeSide(sf::RenderTarget& t, sf::Vector2f c, float s, float bank, float p) {
    sf::Transform tr;
    tr.translate(c).rotate(-bank).scale(s, s);
    sf::RenderStates rs(tr);
    auto poly = [&](const sf::Vector2f* pts, size_t n, sf::Color fill) {
        sf::ConvexShape sh(n);
        for (size_t i = 0; i < n; ++i) sh.setPoint(i, pts[i]);
        sh.setFillColor(fill);
        sh.setOutlineThickness(4.f / s);
        sh.setOutlineColor(sf::Color(10, 8, 20));
        t.draw(sh, rs);
    };
    const sf::Vector2f tailP[4] = {sf::Vector2f(-250.f, -40.f), sf::Vector2f(-300.f, -150.f), sf::Vector2f(-210.f, -150.f), sf::Vector2f(-150.f, -40.f)};
    const sf::Vector2f noseP[3] = {sf::Vector2f(270.f, -40.f), sf::Vector2f(270.f, 50.f), sf::Vector2f(345.f, 14.f)};
    const sf::Vector2f wingP[4] = {sf::Vector2f(-30.f, 30.f), sf::Vector2f(90.f, 30.f), sf::Vector2f(30.f, 110.f), sf::Vector2f(-70.f, 110.f)};
    poly(tailP, 4, sf::Color(226, 70, 70));          // tail
    sf::RectangleShape body(sf::Vector2f(520.f, 90.f));
    body.setOrigin(250.f, 40.f);
    body.setFillColor(sf::Color(244, 244, 252));
    body.setOutlineThickness(4.f / s);
    body.setOutlineColor(sf::Color(10, 8, 20));
    t.draw(body, rs);
    poly(noseP, 3, sf::Color(244, 244, 252));
    poly(wingP, 4, sf::Color(206, 212, 232));
    for (int i = 0; i < 7; ++i) {
        sf::RectangleShape w(sf::Vector2f(24.f, 24.f));
        w.setPosition(-170.f + (float)i * 44.f, -22.f);
        w.setFillColor(i == 5 ? sf::Color(255, 224, 140) : sf::Color(120, 190, 240));
        w.setOutlineThickness(3.f / s);
        w.setOutlineColor(sf::Color(10, 8, 20));
        t.draw(w, rs);
    }
    sf::CircleShape prop(34.f, 24);
    prop.setOrigin(34.f, 34.f);
    prop.setScale(0.25f, 1.f);
    prop.setPosition(352.f, 14.f);
    prop.setFillColor(sf::Color(255, 255, 255, (sf::Uint8)(70 + 40 * std::sin(p * 40.f))));
    t.draw(prop, rs);
}

// an outlined ellipse (rotation in degrees)
void blob(sf::RenderTarget& t, sf::Vector2f c, float rx, float ry, sf::Color fill, float rot = 0.f, float edge = 3.f) {
    sf::CircleShape e(1.f, 32);
    e.setOrigin(1.f, 1.f);
    e.setScale(rx, ry);
    e.setPosition(c);
    e.setRotation(rot);
    e.setFillColor(fill);
    e.setOutlineThickness(edge / (rx < ry ? rx : ry));
    e.setOutlineColor(inkc());
    t.draw(e);
}

void quad(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, sf::Vector2f c, sf::Vector2f d, sf::Color fill) {
    sf::ConvexShape q(4);
    q.setPoint(0, a); q.setPoint(1, b); q.setPoint(2, c); q.setPoint(3, d);
    q.setFillColor(fill);
    q.setOutlineThickness(3.f);
    q.setOutlineColor(inkc());
    t.draw(q);
}

// a limb: a thick outlined segment with a round end
void limb(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color fill) {
    line(t, a, b, w + 6.f, inkc());
    line(t, a, b, w, fill);
}

// Inspector Vex, full body, running and shouting (trench coat with a belt and lapels, tie, flat hat in his raised hand, big moustache, furious brows).
// `c` = between his feet, s = scale, p = seconds (the stride), angry = furious face
void vexRun(sf::RenderTarget& t, sf::Vector2f c, float s, float p, bool angry) {
    const float sw = std::sin(p * 11.f), cw = std::cos(p * 11.f);
    auto P = [&](float dx, float dy) { return sf::Vector2f(c.x + dx * s, c.y + dy * s); };
    const sf::Color coat(168, 150, 116), coatDark(128, 112, 86), skin(238, 202, 172), trousers(52, 54, 78);
    limb(t, P(-6.f, -62.f), P(-30.f * sw - 6.f, -26.f - 8.f * cw), 15.f * s, trousers);                         // back leg
    blob(t, P(-30.f * sw + 2.f, -10.f), 19.f * s, 8.f * s, sf::Color(26, 22, 34));
    sf::Vector2f swayL = P(-34.f - 8.f * sw, -26.f), swayR = P(34.f + 8.f * sw, -26.f);                          // the coat flaps behind him
    quad(t, P(-26.f, -112.f), P(26.f, -112.f), swayR, swayL, coat);
    limb(t, P(6.f, -62.f), P(30.f * sw + 6.f, -26.f + 8.f * cw), 15.f * s, trousers);                           // front leg
    blob(t, P(30.f * sw + 14.f, -10.f), 19.f * s, 8.f * s, sf::Color(26, 22, 34));
    quad(t, P(-26.f, -112.f), P(26.f, -112.f), P(30.f, -62.f), P(-30.f, -62.f), coat);                           // the coat's upper half with a belt
    box(t, P(-30.f, -72.f).x, P(-30.f, -72.f).y, 60.f * s, 11.f * s, coatDark, inkc(), 3.f);
    box(t, P(-6.f, -73.f).x, P(-6.f, -73.f).y, 12.f * s, 13.f * s, sf::Color(240, 200, 80), inkc(), 2.f);        // the buckle
    quad(t, P(-14.f, -112.f), P(0.f, -112.f), P(0.f, -78.f), P(-22.f, -96.f), coatDark);                         // lapels
    quad(t, P(14.f, -112.f), P(0.f, -112.f), P(0.f, -78.f), P(22.f, -96.f), coatDark);
    quad(t, P(-3.f, -112.f), P(3.f, -112.f), P(5.f, -84.f), P(-5.f, -84.f), sf::Color(196, 52, 60));             // the tie
    limb(t, P(-20.f, -106.f), P(-36.f, -76.f + 14.f * sw), 14.f * s, coat);                                       // the swinging arm
    blob(t, P(-36.f, -72.f + 14.f * sw), 8.f * s, 8.f * s, skin);
    sf::Vector2f hand = P(44.f, -158.f - 8.f * sw);
    limb(t, P(20.f, -106.f), hand, 14.f * s, coat);                                                               // the raised arm with the hat
    blob(t, hand, 9.f * s, 9.f * s, skin);
    blob(t, hand + sf::Vector2f(-2.f * s, -12.f * s), 28.f * s, 6.f * s, sf::Color(96, 90, 108), -8.f);          // the flat hat: a brim ...
    blob(t, hand + sf::Vector2f(-2.f * s, -22.f * s), 17.f * s, 11.f * s, sf::Color(108, 102, 122), -8.f);       // ... and a crown
    sf::Vector2f h = P(0.f, -138.f);                                                                              // head
    blob(t, h, 21.f * s, 24.f * s, skin);
    blob(t, h + sf::Vector2f(-20.f * s, 2.f * s), 5.f * s, 8.f * s, skin);                                        // ear
    blob(t, h + sf::Vector2f(24.f * s, 4.f * s), 7.f * s, 6.f * s, sf::Color(232, 180, 150));                     // the nose
    blob(t, h + sf::Vector2f(14.f * s, 12.f * s), 13.f * s, 4.5f * s, sf::Color(54, 40, 36), 8.f);                // the moustache
    blob(t, h + sf::Vector2f(10.f * s, 19.f * s), 6.f * s, angry ? 5.f * s : 2.f * s, sf::Color(70, 24, 30));     // open mouth
    blob(t, h + sf::Vector2f(10.f * s, -4.f * s), 4.f * s, 4.5f * s, sf::Color(250, 250, 250), 0.f, 2.f);         // the eye
    blob(t, h + sf::Vector2f(12.f * s, -4.f * s), 1.8f * s, 2.2f * s, inkc(), 0.f, 1.f);
    line(t, h + sf::Vector2f(2.f * s, -14.f * s), h + sf::Vector2f(18.f * s, angry ? -9.f * s : -13.f * s), 4.f, inkc());                // eyebrow
    if (angry) for (int i = 0; i < 3; ++i) line(t, P(-4.f - 8.f * (float)i, -172.f), P(-8.f - 8.f * (float)i, -184.f - 3.f * (float)i), 3.f, sf::Color(250, 250, 250));      // steam of anger
}

// the lazy architect at his drafting table in the lamp light, sketching a brand new city of districts and streets
void architectDesk(sf::RenderTarget& t, sf::FloatRect r, float p, double time, bool colour) {
    (void)time; (void)colour;
    box(t, 0.f, 0.f, r.width, r.height, sf::Color(92, 98, 132), sf::Color(0, 0, 0, 0));
    for (int i = 0; i < 12; ++i) box(t, (float)i * 110.f, 0.f, 2.f, r.height, sf::Color(104, 110, 146), sf::Color(0, 0, 0, 0));
    for (int i = 0; i < 2; ++i) {                                                                                 // framed city sketches on the wall
        float fx = 440.f + (float)i * 150.f;
        box(t, fx, 70.f, 120.f, 90.f, sf::Color(236, 236, 244), inkc(), 5.f);
        for (int k = 0; k < 4; ++k) box(t, fx + 12.f + (float)k * 26.f, 160.f - 12.f - (14.f + 40.f * hash01(i * 7 + k)), 18.f, 14.f + 40.f * hash01(i * 7 + k), sf::Color(120, 130, 190), inkc(), 2.f);
    }
    box(t, r.width * 0.60f, 50.f, 420.f, 250.f, sf::Color(26, 28, 52), inkc(), 6.f);                              // the window with the night city
    for (int i = 0; i < 7; ++i) {
        float bh = 60.f + 120.f * hash01(i + 800);
        box(t, r.width * 0.60f + 6.f + (float)i * 58.f, 300.f - bh, 48.f, bh, sf::Color(60, 62, 92), inkc(), 2.f);
        for (int w = 0; w < 3; ++w) box(t, r.width * 0.60f + 16.f + (float)i * 58.f, 300.f - bh + 12.f + (float)w * 26.f, 10.f, 12.f, sf::Color(236, 210, 120), sf::Color(0, 0, 0, 0));
    }
    // the drafting table (tilted top, a ruler and a mug)
    quad(t, sf::Vector2f(90.f, r.height - 215.f), sf::Vector2f(r.width - 200.f, r.height - 255.f), sf::Vector2f(r.width - 140.f, r.height - 120.f), sf::Vector2f(30.f, r.height - 88.f), sf::Color(205, 210, 232));
    box(t, 60.f, r.height - 88.f, r.width - 140.f, 90.f, sf::Color(84, 70, 70), inkc(), 5.f);
    // the lamp and its cone of light on the paper
    sf::Vector2f lampBase(r.width - 280.f, r.height - 190.f), lampHead(r.width - 420.f, r.height - 400.f);
    limb(t, lampBase, lampBase + sf::Vector2f(-40.f, -120.f), 8.f, sf::Color(70, 70, 86));
    limb(t, lampBase + sf::Vector2f(-40.f, -120.f), lampHead, 8.f, sf::Color(70, 70, 86));
    sf::ConvexShape beam(3);
    beam.setPoint(0, lampHead + sf::Vector2f(0.f, 14.f)); beam.setPoint(1, sf::Vector2f(r.width - 700.f, r.height - 150.f)); beam.setPoint(2, sf::Vector2f(r.width - 330.f, r.height - 140.f));
    beam.setFillColor(sf::Color(255, 244, 190, 60));
    t.draw(beam);
    sf::ConvexShape shade(4);
    shade.setPoint(0, lampHead + sf::Vector2f(-34.f, 10.f)); shade.setPoint(1, lampHead + sf::Vector2f(34.f, 10.f)); shade.setPoint(2, lampHead + sf::Vector2f(18.f, -26.f)); shade.setPoint(3, lampHead + sf::Vector2f(-18.f, -26.f));
    shade.setFillColor(sf::Color(80, 150, 110));
    shade.setOutlineThickness(4.f);
    shade.setOutlineColor(inkc());
    t.draw(shade);
    box(t, r.width - 250.f, r.height - 235.f, 36.f, 40.f, sf::Color(240, 240, 250), inkc(), 4.f);                  // a coffee mug
    // the new city on the blueprint: districts and streets appear one after another
    const sf::Vector2f v[6] = {sf::Vector2f(250.f, r.height - 175.f), sf::Vector2f(400.f, r.height - 220.f), sf::Vector2f(540.f, r.height - 165.f),
                               sf::Vector2f(660.f, r.height - 222.f), sf::Vector2f(790.f, r.height - 175.f), sf::Vector2f(520.f, r.height - 120.f)};
    const int e[8][2] = {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {2, 5}, {0, 5}, {4, 5}, {1, 3}};
    int shown = (int)(p * 1.6f);
    for (int i = 0; i < 8; ++i) if (i < shown) line(t, v[e[i][0]], v[e[i][1]], 5.f, sf::Color(70, 90, 170));
    for (int i = 0; i < 6; ++i) if (i <= shown) blob(t, v[i], 14.f, 14.f, sf::Color(244, 244, 252), 0.f, 4.f);
    // the architect: a round bald head with a tuft, huge round glasses, a sly lopsided grin, a bow tie and rolled-up sleeves
    const float bob = 3.f * std::sin(p * 2.f);
    sf::Vector2f hd(300.f, 205.f + bob);
    quad(t, hd + sf::Vector2f(-86.f, 120.f), hd + sf::Vector2f(86.f, 120.f), hd + sf::Vector2f(140.f, 340.f), hd + sf::Vector2f(-140.f, 340.f), sf::Color(238, 238, 246));      // white shirt
    quad(t, hd + sf::Vector2f(-86.f, 120.f), hd + sf::Vector2f(-34.f, 120.f), hd + sf::Vector2f(-30.f, 340.f), hd + sf::Vector2f(-140.f, 340.f), sf::Color(110, 118, 160));     // vest
    quad(t, hd + sf::Vector2f(86.f, 120.f), hd + sf::Vector2f(34.f, 120.f), hd + sf::Vector2f(30.f, 340.f), hd + sf::Vector2f(140.f, 340.f), sf::Color(110, 118, 160));
    blob(t, hd + sf::Vector2f(0.f, 128.f), 38.f, 16.f, sf::Color(238, 238, 246));                                  // collar
    quad(t, hd + sf::Vector2f(-34.f, 122.f), hd + sf::Vector2f(0.f, 138.f), hd + sf::Vector2f(-34.f, 156.f), hd + sf::Vector2f(-34.f, 122.f), sf::Color(196, 52, 60));         // the bow tie
    quad(t, hd + sf::Vector2f(34.f, 122.f), hd + sf::Vector2f(0.f, 138.f), hd + sf::Vector2f(34.f, 156.f), hd + sf::Vector2f(34.f, 122.f), sf::Color(196, 52, 60));
    blob(t, hd, 92.f, 100.f, sf::Color(238, 204, 176));                                                            // the head
    blob(t, hd + sf::Vector2f(-92.f, 6.f), 14.f, 22.f, sf::Color(238, 204, 176));                                  // ears
    blob(t, hd + sf::Vector2f(92.f, 6.f), 14.f, 22.f, sf::Color(238, 204, 176));
    for (int i = 0; i < 3; ++i) line(t, hd + sf::Vector2f(-10.f + 10.f * (float)i, -98.f), hd + sf::Vector2f(-14.f + 14.f * (float)i, -128.f), 5.f, inkc());                    // the hair tuft
    for (int i = 0; i < 2; ++i) {                                                                                  // the glasses
        sf::Vector2f g = hd + sf::Vector2f(-38.f + 76.f * (float)i, -12.f);
        blob(t, g, 32.f, 32.f, sf::Color(252, 252, 255), 0.f, 5.f);
        blob(t, g + sf::Vector2f(7.f, 8.f), 9.f, 9.f, inkc(), 0.f, 1.f);
        blob(t, g + sf::Vector2f(-8.f, -10.f), 4.f, 4.f, sf::Color(255, 255, 255), 0.f, 1.f);
    }
    line(t, hd + sf::Vector2f(-6.f, -14.f), hd + sf::Vector2f(6.f, -14.f), 5.f, inkc());
    line(t, hd + sf::Vector2f(-72.f, -66.f), hd + sf::Vector2f(-14.f, -84.f), 6.f, inkc());                        // one brow raised, one lowered: scheming
    line(t, hd + sf::Vector2f(14.f, -72.f), hd + sf::Vector2f(72.f, -62.f), 6.f, inkc());
    blob(t, hd + sf::Vector2f(0.f, 34.f), 38.f, 10.f, sf::Color(64, 48, 44), 0.f, 3.f);                            // moustache
    line(t, hd + sf::Vector2f(-30.f, 62.f), hd + sf::Vector2f(30.f, 54.f), 5.f, inkc());                           // the lopsided smile
    line(t, hd + sf::Vector2f(30.f, 54.f), hd + sf::Vector2f(40.f, 44.f), 5.f, inkc());
    line(t, hd + sf::Vector2f(76.f, -40.f), hd + sf::Vector2f(120.f, -48.f), 7.f, sf::Color(240, 190, 60));        // a pencil behind the ear
    sf::Vector2f tip = v[minOf(shown, 5)];
    sf::Vector2f shoulder = hd + sf::Vector2f(96.f, 160.f), elbow = hd + sf::Vector2f(220.f, 260.f + 10.f * std::sin(p * 3.f));
    limb(t, shoulder, elbow, 34.f, sf::Color(238, 238, 246));                                                      // the drawing arm: sleeve rolled up, then bare forearm
    limb(t, elbow, tip + sf::Vector2f(-6.f, -34.f), 24.f, sf::Color(238, 204, 176));
    blob(t, tip + sf::Vector2f(-2.f, -30.f), 16.f, 14.f, sf::Color(238, 204, 176));
    line(t, tip + sf::Vector2f(-2.f, -34.f), tip, 7.f, sf::Color(240, 190, 60));                                   // the pencil
    line(t, tip, tip + sf::Vector2f(2.f, 6.f), 5.f, inkc());
}

void finPlaneRunway(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    (void)fonts; (void)colour;
    CityScene::draw(t, sf::Vector2f(r.width, r.height), 5, time, RobberPose::Idle, 0.f, false);
    const float gy = r.height * 0.80f;
    float k = smooth(p / 5.f);
    planeSide(t, sf::Vector2f(r.width * (0.40f + 0.50f * k), gy - 20.f - 90.f * k * k), 0.8f, 4.f + 20.f * k * k, p);
    vexRun(t, sf::Vector2f(r.width * (0.10f + 0.22f * k), gy + 40.f), 1.5f, p, true);                    // Vex is left behind
    for (int i = 0; i < 12; ++i) {                                                       // speed lines
        float y = gy - 60.f + 80.f * hash01(i + 400);
        float x = std::fmod(hash01(i + 430) * r.width - p * 700.f + r.width * 2.f, r.width);
        box(t, x, y, 90.f, 3.f, sf::Color(255, 255, 255, 70), sf::Color(0, 0, 0, 0));
    }
}

void finBobWaves(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    (void)fonts;
    box(t, 0.f, 0.f, r.width, r.height, sf::Color(150, 170, 215), sf::Color(0, 0, 0, 0));                  // sky
    wash(t, sf::FloatRect(0.f, r.height * 0.55f, r.width, r.height * 0.45f), 60);
    for (int i = 0; i < 6; ++i) {                                                                           // clouds sliding past
        float x = std::fmod(hash01(i + 500) * r.width - p * (120.f + 60.f * hash01(i)) + r.width * 2.f, r.width + 300.f) - 150.f;
        for (int c = 0; c < 3; ++c) { sf::CircleShape cl(40.f + 14.f * (float)c, 24); cl.setOrigin(cl.getRadius(), cl.getRadius()); cl.setPosition(x + (float)c * 50.f, 90.f + 330.f * hash01(i + 520)); cl.setFillColor(sf::Color(250, 250, 255, 200)); t.draw(cl); }
    }
    // the plane's side with the open door at the right; Bob leans out
    box(t, r.width * 0.50f, 0.f, r.width * 0.50f, r.height, sf::Color(236, 238, 248), inkc(), 6.f);
    box(t, r.width * 0.56f, 40.f, r.width * 0.38f, r.height - 40.f, sf::Color(30, 30, 52), inkc(), 8.f);       // the dark door opening
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    float wave = std::sin(p * 6.f);
    float bx = r.width * 0.70f;
    BobArt::sack(t, pal, fonts, sf::Vector2f(bx + 180.f, r.height - 6.f), 0.9f);
    BobArt::torso(t, pal, sf::Vector2f(bx, r.height - 140.f), 1.35f, -1, false, time);
    BobArt::head(t, pal, sf::Vector2f(bx - 10.f, r.height - 290.f), 1.35f, BobExpr::Grin, -1, -1.f, time);
    line(t, sf::Vector2f(bx - 140.f, r.height - 220.f), sf::Vector2f(bx - 280.f, 150.f + 40.f * wave), 34.f, sf::Color(60, 60, 70));          // the waving arm
    sf::CircleShape hand(30.f, 20);
    hand.setOrigin(30.f, 30.f);
    hand.setPosition(bx - 285.f, 140.f + 40.f * wave);
    hand.setFillColor(sf::Color(250, 250, 250));
    hand.setOutlineThickness(5.f);
    hand.setOutlineColor(inkc());
    t.draw(hand);
    vexRun(t, sf::Vector2f(r.width * 0.12f, r.height - 20.f), 1.9f, p, true);
}

void finGoldSorted(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    wallpaper(t, r);
    box(t, 70.f, 60.f, 300.f, 220.f, sf::Color(150, 190, 230), inkc(), 8.f);                               // the little plane window: sunrise over clouds
    sf::CircleShape sun(46.f, 32);
    sun.setOrigin(46.f, 46.f);
    sun.setPosition(280.f, 220.f);
    sun.setFillColor(sf::Color(255, 224, 150));
    {
        ViewClip clip(t, sf::FloatRect(70.f, 60.f, 300.f, 220.f));
        t.draw(sun);
        for (int c = 0; c < 4; ++c) { sf::CircleShape cl(40.f, 24); cl.setOrigin(40.f, 40.f); cl.setPosition(std::fmod(100.f + (float)c * 90.f - p * 40.f + 600.f, 380.f), 250.f); cl.setFillColor(sf::Color(252, 252, 255)); t.draw(cl); }
    }
    Pal pal = colour ? Pal::Colour() : Pal::Ink();
    BobArt::armchair(t, pal, sf::Vector2f(900.f, r.height - 20.f), 0.95f);
    float bob = 3.f * std::sin(p * 1.6f);
    BobArt::torso(t, pal, sf::Vector2f(890.f, 330.f + bob), 0.95f, -1, false, time);
    BobArt::head(t, pal, sf::Vector2f(884.f, 242.f + bob), 0.95f, BobExpr::Smirk, -1, 0.f, time);
    BobArt::armchairFront(t, pal, sf::Vector2f(900.f, r.height - 20.f), 0.95f);
    // the loot, sorted from smallest to largest (heap sort): gold bars rising like a staircase, each with its value
    const char* vals[7] = {"1", "2", "3", "5", "8", "13", "21"};
    for (int i = 0; i < 7; ++i) {
        float k = smooth((p - 0.2f * (float)i) / 0.5f);
        float h = (40.f + 34.f * (float)i) * k;
        float x = 190.f + (float)i * 86.f;
        box(t, x, r.height - 40.f - h, 70.f, h, sf::Color(246, 196, 60), inkc(), 4.f);
        box(t, x + 6.f, r.height - 40.f - h + 6.f, 58.f, 10.f * k, sf::Color(255, 236, 150), sf::Color(0, 0, 0, 0));
        if (k > 0.9f) drawText(t, fonts.hud(), vals[i], x + 35.f, r.height - 40.f - h - 36.f, 28, inkc(), true);
    }
    drawText(t, fonts.victory(), "SORTED!", 560.f, 70.f, 54, inkc(), true);
}

void finArchitect(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    (void)fonts;
    architectDesk(t, r, p, time, colour);
}

void finTheEnd(sf::RenderTarget& t, sf::FloatRect r, float p, double time, const Fonts& fonts, bool colour) {
    (void)colour;
    CityScene::draw(t, sf::Vector2f(r.width, r.height), 5, time, RobberPose::Idle, 0.f, false);
    planeSide(t, sf::Vector2f(r.width * 0.78f - p * 20.f, r.height * 0.30f), 0.35f, 8.f, p);
    sf::RectangleShape dim(sf::Vector2f(r.width, r.height));
    dim.setFillColor(sf::Color(0, 0, 0, 60));
    t.draw(dim);
    float k = easeOutBack(clamp01((p - 0.4f) / 0.6f));
    drawText(t, fonts.victory(), "THE END?", r.width / 2.f, r.height * 0.52f - 34.f * k, (unsigned)(110.f * k + 1.f), sf::Color(255, 244, 200), true);
}

}  // namespace

void ComicArt::act(int act, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts) {
    if (act == 1) sceneAct1(t, r, p, time, tiles, fonts);
    else if (act == 2) sceneAct2(t, r, p, time, fonts);
    else if (act == 3) sceneAct3(t, r, p, time, tiles, fonts);
    else if (act == 4) sceneAct4(t, r, p, time, fonts);
    else sceneAct5(t, r, p, time, fonts);
}

void ComicArt::flashback(int panel, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour) {
    switch (panel) {
        case 0: fbTraversal(t, r, p, time, tiles, fonts, colour); break;
        case 1: fbRotation(t, r, p, time, tiles, fonts, colour); break;
        default: fbAlarm(t, r, p, time, tiles, fonts, colour); break;
    }
}

void ComicArt::vex(sf::RenderTarget& t, sf::Vector2f feet, float scale, float p, bool angry) { vexRun(t, feet, scale, p, angry); }

void ComicArt::finale(int panel, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour) {
    (void)tiles;
    switch (panel) {
        case 0: finPlaneRunway(t, r, p, time, fonts, colour); break;
        case 1: finBobWaves(t, r, p, time, fonts, colour); break;
        case 2: finGoldSorted(t, r, p, time, fonts, colour); break;
        case 3: finArchitect(t, r, p, time, fonts, colour); break;
        default: finTheEnd(t, r, p, time, fonts, colour); break;
    }
}

void ComicArt::intro(int panel, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour) {
    switch (panel) {
        case 0: inTvBob(t, r, p, time, fonts, colour); break;
        case 1: inTvVex(t, r, p, time, fonts, colour); break;
        case 2: inTvLockdown(t, r, p, time, fonts, colour); break;
        case 3: inWindow(t, r, p, time, fonts, colour); break;
        default: inMap(t, r, p, time, tiles, fonts, colour); break;
    }
}
