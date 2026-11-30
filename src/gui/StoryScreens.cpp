// The story screens of App: the city-route campaign map, the padlock popup, the new-notebook-page popup and the hint popup.
#include <cmath>
#include "App.h"
#include "BobArt.h"
#include "Characters.h"
#include "Cartoon.h"
#include "CityScene.h"
#include "Landmarks.h"
#include "Theme.h"
#include "UiKit.h"
#include "ViewClip.h"

namespace {

// ---- the city route map: sky, landmarks, road -------------------------------------------------------------------------------------------------
struct MapSky {
    sf::Color top, bottom, sil, lit;
};
MapSky skyOf(int act) {
    MapSky m;
    switch (act) {
        case 2: m.top = sf::Color(34, 16, 40); m.bottom = sf::Color(150, 56, 72); m.sil = sf::Color(48, 24, 52); m.lit = sf::Color(255, 214, 120); break;
        case 3: m.top = sf::Color(12, 22, 44); m.bottom = sf::Color(44, 84, 120); m.sil = sf::Color(22, 36, 64); m.lit = sf::Color(150, 226, 255); break;
        case 4: m.top = sf::Color(34, 22, 44); m.bottom = sf::Color(176, 104, 74); m.sil = sf::Color(54, 36, 56); m.lit = sf::Color(255, 206, 100); break;
        case 5: m.top = sf::Color(70, 64, 130); m.bottom = sf::Color(255, 176, 112); m.sil = sf::Color(70, 52, 90); m.lit = sf::Color(255, 236, 160); break;
        default: m.top = sf::Color(14, 14, 44); m.bottom = sf::Color(56, 46, 104); m.sil = sf::Color(26, 24, 58); m.lit = sf::Color(255, 224, 140); break;
    }
    return m;
}

void box(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color(8, 6, 20), float th = 3.f) {
    sf::RectangleShape r(sf::Vector2f(w, h));
    r.setPosition(x, y);
    r.setFillColor(fill);
    r.setOutlineThickness(th);
    r.setOutlineColor(edge);
    t.draw(r);
}

void windows(sf::RenderTarget& t, float x, float y, float w, float h, int cols, int rows, sf::Color lit, int seed) {
    float cw = w / (float)cols, ch = h / (float)rows;
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            bool on = hash01(seed + r * 13 + c * 7) > 0.35f;
            box(t, x + (float)c * cw + cw * 0.28f, y + (float)r * ch + ch * 0.25f, cw * 0.44f, ch * 0.5f, on ? lit : sf::Color(30, 28, 60), sf::Color::Transparent, 0.f);
        }
}

// a smooth curve through the mission nodes: Catmull-Rom between neighbours
sf::Vector2f catmull(sf::Vector2f p0, sf::Vector2f p1, sf::Vector2f p2, sf::Vector2f p3, float t) {
    float t2 = t * t, t3 = t2 * t;
    return 0.5f * ((2.f * p1) + (p2 - p0) * t + (2.f * p0 - 5.f * p1 + 4.f * p2 - p3) * t2 + (3.f * p1 - p0 - 3.f * p2 + p3) * t3);
}

void thick(sf::RenderTarget& t, sf::Vector2f a, sf::Vector2f b, float w, sf::Color c) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    if (len < 0.1f) return;
    sf::RectangleShape r(sf::Vector2f(len + 1.f, w));
    r.setOrigin(0.f, w / 2.f);
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180.f / 3.14159265f);
    r.setFillColor(c);
    t.draw(r);
    sf::CircleShape cap(w / 2.f, 16);
    cap.setOrigin(w / 2.f, w / 2.f);
    cap.setPosition(b);
    cap.setFillColor(c);
    t.draw(cap);
}

}  // namespace

// ---------------------------------------------------------------------------------------------------------------------------
// The campaign map: one road through the city from the Vault District to the Airfield, a landmark for every act, a badge for every mission.
// ---------------------------------------------------------------------------------------------------------------------------
// Where a mission badge sits: along the road of the panorama (two per act).
sf::Vector2f App::mapNode(int act, int order) const {
    float x = (float)(act - 1) * 256.f + 82.f + (float)order * 96.f;
    float y = 598.f + 34.f * std::sin(x * 0.0085f + 0.6f);
    return sf::Vector2f(x, y);
}

sf::Vector2f App::mapBobSpot(const LevelDef& d) const {
    sf::Vector2f p = mapNode(d.act, d.order);
    return sf::Vector2f(p.x + (d.order % 2 == 0 ? -62.f : 62.f), p.y);
}

int App::currentMission() const {
    const List<LevelDef>& c = levels_.campaign();
    for (size_t i = 0; i < c.size(); ++i)
        if (unlocked(c[i].id) && save_.stars(c[i].id) == 0) return (int)i;
    return (int)c.size() - 1;
}

// The still part of the map (sky, skyline, the five landmarks, pavement, road, street lamps) is drawn once into a texture and graded with the
// same ink shader as the intro comic (cel levels, hatching, grain, dark corners), so the map looks like a page of the same graphic novel.
// Everything that moves or changes (stars, lamp glow, route, badges, Bob) is drawn crisp on top every frame.
namespace {
// the natural size of every landmark on the panorama (their drawings differ in width), times `rel`; the zoomed view keeps the foot (cx, gy) in place
void landmarkAt(sf::RenderTarget& t, const Fonts& f, int act, float cx, float gy, float rel, const MapSky*) {
    const float W = 1280.f, H = 780.f;
    const float nat[5] = {0.72f, 0.62f, 0.7f, 0.6f, 0.7f};
    const float zoom = nat[act - 1] * rel;
    sf::View v(sf::Vector2f(cx + (W / 2.f - cx) / zoom, gy + (H / 2.f - gy) / zoom), sf::Vector2f(W / zoom, H / zoom));
    t.setView(v);
    Landmarks::draw(t, f, act, cx, gy);
    t.setView(t.getDefaultView());
}

}  // namespace

void App::finishBake() {
    const unsigned W = (unsigned)kW, H = (unsigned)kH;
    mapRaw_.display();
    sf::Sprite raw(mapRaw_.getTexture());
    mapBaked_.clear();
    if (sf::Shader::isAvailable() && mapInk_.loadFromMemory(ComicPlayer::inkShaderSource(), sf::Shader::Fragment)) {
        mapInk_.setUniform("texture", sf::Shader::CurrentTexture);
        mapInk_.setUniform("glow", 0.f);
        mapInk_.setUniform("size", sf::Vector2f((float)W, (float)H));
        mapInk_.setUniform("film", 0.f);
        mapInk_.setUniform("tm", 0.f);
        mapInk_.setUniform("rewind", 0.f);
        mapInk_.setUniform("spot", 1.f);                                                                               // the spot-colour grade of the intro: slate ink, saturated details keep their colour
        mapInk_.setUniform("inkDark", sf::Glsl::Vec3(0.03f, 0.04f, 0.11f));
        mapInk_.setUniform("inkMid", sf::Glsl::Vec3(0.34f, 0.36f, 0.56f));
        mapInk_.setUniform("inkLight", sf::Glsl::Vec3(0.94f, 0.93f, 0.98f));
        mapBaked_.draw(raw, &mapInk_);
    } else mapBaked_.draw(raw);
    mapBaked_.display();
    mapReady_ = true;
}

void App::bakeMap() {
    const unsigned W = (unsigned)kW, H = (unsigned)kH;
    const float horizon = 440.f;
    if (!mapRaw_.create(W, H) || !mapBaked_.create(W, H)) return;
    sf::RenderTarget& t = mapRaw_;
    t.clear(sf::Color(10, 8, 24));
    MapSky sky[5];
    for (int a = 0; a < 5; ++a) sky[a] = skyOf(a + 1);
    {   // sky and ground tones: every act has its own colours, blended smoothly from one act to the next
        sf::VertexArray va(sf::Quads);
        for (int i = -1; i < 5; ++i) {
            int a0 = i < 0 ? 0 : i, a1 = i + 1 > 4 ? 4 : i + 1;
            float x0 = i < 0 ? 0.f : 128.f + 256.f * (float)i, x1 = i + 1 > 4 ? (float)W : 128.f + 256.f * (float)(i + 1);
            va.append(sf::Vertex(sf::Vector2f(x0, 0.f), sky[a0].top));
            va.append(sf::Vertex(sf::Vector2f(x1, 0.f), sky[a1].top));
            va.append(sf::Vertex(sf::Vector2f(x1, horizon), sky[a1].bottom));
            va.append(sf::Vertex(sf::Vector2f(x0, horizon), sky[a0].bottom));
            va.append(sf::Vertex(sf::Vector2f(x0, horizon), darken(sky[a0].sil, 0.35f)));
            va.append(sf::Vertex(sf::Vector2f(x1, horizon), darken(sky[a1].sil, 0.35f)));
            va.append(sf::Vertex(sf::Vector2f(x1, (float)H), sf::Color(12, 10, 30)));
            va.append(sf::Vertex(sf::Vector2f(x0, (float)H), sf::Color(12, 10, 30)));
        }
        t.draw(va);
    }
    {   // the moon over the vault district
        sf::CircleShape moon(30.f, 40);
        moon.setOrigin(30.f, 30.f);
        moon.setPosition(90.f, 110.f);
        moon.setFillColor(sf::Color(240, 238, 226));
        t.draw(moon);
        sf::CircleShape bite(26.f, 40);
        bite.setOrigin(26.f, 26.f);
        bite.setPosition(104.f, 102.f);
        bite.setFillColor(skyOf(1).top);
        t.draw(bite);
    }
    for (int layer = 0; layer < 2; ++layer) {   // two layers of skyline: far (hazy, small) and near (darker, with lit windows)
        float x = -10.f;
        int n = 0;
        while (x < (float)W) {
            float bw = (layer == 0 ? 34.f : 46.f) + 40.f * hash01(n * 3 + layer * 101), bh = (layer == 0 ? 50.f : 70.f) + 110.f * hash01(n * 5 + 7 + layer * 53);
            int act = (int)(x / 256.f); if (act > 4) act = 4;
            sf::Color c = layer == 0 ? darken(sky[act].sil, 0.0f) : darken(sky[act].sil, 0.35f);
            if (layer == 0) { c.r = (sf::Uint8)((c.r + sky[act].bottom.r) / 2); c.g = (sf::Uint8)((c.g + sky[act].bottom.g) / 2); c.b = (sf::Uint8)((c.b + sky[act].bottom.b) / 2); }
            box(t, x, horizon - bh, bw, bh + 6.f, c, sf::Color(8, 6, 20), layer == 0 ? 2.f : 3.f);
            if (layer == 1) windows(t, x + 3.f, horizon - bh + 4.f, bw - 6.f, bh - 8.f, (int)(bw / 14.f) < 1 ? 1 : (int)(bw / 14.f), (int)(bh / 18.f) < 1 ? 1 : (int)(bh / 18.f), sky[act].lit, n * 17 + 5);
            x += bw + (layer == 0 ? 4.f : 10.f + 26.f * hash01(n + 200));
            ++n;
        }
    }
    for (int a = 1; a <= 5; ++a) landmarkAt(t, fonts_, a, (a == 1 ? 140.f : a == 5 ? 1120.f : 128.f + 256.f * (float)(a - 1)), horizon + 18.f, a == 1 ? 0.92f : a == 5 ? 0.9f : 1.f, sky);      // the five illustrated landmarks
    // pavement and the road through the mission badges
    box(t, 0.f, horizon + 18.f, (float)W, 70.f, sf::Color(66, 62, 96), sf::Color::Transparent, 0.f);
    for (int i = 0; i < 40; ++i) box(t, (float)i * 34.f, horizon + 18.f, 2.f, 70.f, sf::Color(52, 48, 80), sf::Color::Transparent, 0.f);
    const List<LevelDef>& camp = levels_.campaign();
    List<sf::Vector2f> pts;
    pts.push_back(sf::Vector2f(-80.f, mapNode(1, 0).y));
    for (size_t i = 0; i < camp.size(); ++i) pts.push_back(mapNode(camp[i].act, camp[i].order));
    pts.push_back(sf::Vector2f((float)W + 80.f, mapNode(5, 1).y));
    List<sf::Vector2f> path;
    for (size_t i = 0; i + 1 < pts.size(); ++i) {
        sf::Vector2f p0 = i == 0 ? pts[0] : pts[i - 1], p3 = i + 2 < pts.size() ? pts[i + 2] : pts[i + 1];
        for (int k = 0; k < 14; ++k) path.push_back(catmull(p0, pts[i], pts[i + 1], p3, (float)k / 14.f));
    }
    path.push_back(pts[pts.size() - 1]);
    for (size_t i = 0; i + 1 < path.size(); ++i) thick(t, path[i], path[i + 1], 112.f, sf::Color(8, 6, 20));          // outline
    for (size_t i = 0; i + 1 < path.size(); ++i) thick(t, path[i], path[i + 1], 102.f, sf::Color(150, 146, 176));      // kerb
    for (size_t i = 0; i + 1 < path.size(); ++i) thick(t, path[i], path[i + 1], 90.f, sf::Color(70, 68, 98));          // asphalt
    float run = 0.f;
    for (size_t i = 0; i + 1 < path.size(); ++i) {                                                                      // lane markings and street lamps
        sf::Vector2f d = path[i + 1] - path[i];
        float len = std::sqrt(d.x * d.x + d.y * d.y);
        if (std::fmod(run, 44.f) < 24.f) thick(t, path[i], path[i + 1], 4.f, sf::Color(236, 206, 96));
        run += len;
    }
    for (float x = 40.f; x < (float)W; x += 150.f) {                                                                    // lamp posts on the far pavement
        float y = pts[1].y;
        for (size_t i = 0; i + 1 < path.size(); ++i) if (path[i].x <= x && path[i + 1].x > x) { y = path[i].y; break; }
        box(t, x - 2.f, y - 92.f, 4.f, 44.f, sf::Color(30, 28, 50), sf::Color(8, 6, 20), 2.f);
        box(t, x - 9.f, y - 98.f, 18.f, 8.f, sf::Color(255, 232, 150), sf::Color(8, 6, 20), 2.f);
    }
    finishBake();
}

// The escape scene behind the graph of a mission (840 x 500): the sky and skyline of the act with its landmark standing big in front, graded like the intro.
const sf::Texture* App::actBackdrop(int act) {
    if (act < 1 || act > 5) return nullptr;
    const unsigned W = 840, H = 500;
    if (!actReady_[act - 1]) {
        if (!actRaw_.create(W, H) || !actBack_[act - 1].create(W, H)) return nullptr;
        sf::RenderTarget& t = actRaw_;
        MapSky m = skyOf(act);
        t.clear(m.top);
        sf::VertexArray sky(sf::Quads);
        sky.append(sf::Vertex(sf::Vector2f(0.f, 0.f), m.top));
        sky.append(sf::Vertex(sf::Vector2f((float)W, 0.f), m.top));
        sky.append(sf::Vertex(sf::Vector2f((float)W, 330.f), m.bottom));
        sky.append(sf::Vertex(sf::Vector2f(0.f, 330.f), m.bottom));
        t.draw(sky);
        const float horizon = 360.f;
        for (int layer = 0; layer < 2; ++layer) {
            float x = -10.f; int n = 0;
            while (x < (float)W) {
                float bw = (layer == 0 ? 34.f : 48.f) + 40.f * hash01(n * 3 + layer * 101 + act * 17), bh = (layer == 0 ? 60.f : 80.f) + 120.f * hash01(n * 5 + 7 + layer * 53 + act * 29);
                sf::Color c = layer == 0 ? sf::Color((sf::Uint8)((m.sil.r + m.bottom.r) / 2), (sf::Uint8)((m.sil.g + m.bottom.g) / 2), (sf::Uint8)((m.sil.b + m.bottom.b) / 2)) : darken(m.sil, 0.35f);
                box(t, x, horizon - bh, bw, bh + 6.f, c, sf::Color(8, 6, 20), 2.f);
                if (layer == 1) windows(t, x + 3.f, horizon - bh + 4.f, bw - 6.f, bh - 8.f, (int)(bw / 14.f) < 1 ? 1 : (int)(bw / 14.f), (int)(bh / 18.f) < 1 ? 1 : (int)(bh / 18.f), m.lit, n * 17 + act);
                x += bw + (layer == 0 ? 4.f : 10.f + 26.f * hash01(n + 200));
                ++n;
            }
        }
        landmarkAt(t, fonts_, act, 420.f, horizon + 20.f, 1.25f, nullptr);                         // the act's landmark big, in front of the skyline
        box(t, 0.f, horizon + 20.f, (float)W, (float)H, sf::Color(44, 42, 68), sf::Color(8, 6, 20), 3.f);                 // the street in front
        for (int i = 0; i < 14; ++i) box(t, (float)i * 66.f + 10.f, horizon + 74.f, 34.f, 4.f, sf::Color(236, 206, 96), sf::Color::Transparent, 0.f);
        actRaw_.display();
        sf::Sprite raw(actRaw_.getTexture());
        actBack_[act - 1].clear();
        if (mapReady_ || sf::Shader::isAvailable()) {
            if (!mapReady_) bakeMap();
        }
        if (mapReady_) {
            mapInk_.setUniform("texture", sf::Shader::CurrentTexture);
            mapInk_.setUniform("size", sf::Vector2f((float)W, (float)H));
            actBack_[act - 1].draw(raw, &mapInk_);
            mapInk_.setUniform("size", sf::Vector2f((float)kW, (float)kH));
        } else actBack_[act - 1].draw(raw);
        actBack_[act - 1].display();
        actReady_[act - 1] = true;
    }
    return &actBack_[act - 1].getTexture();
}

void App::drawMap(sf::Vector2f mouse) {
    const float W = (float)kW, H = (float)kH;
    if (!mapReady_) bakeMap();
    if (mapReady_) win_.draw(sf::Sprite(mapBaked_.getTexture()));
    else { sf::RectangleShape bg(sf::Vector2f(W, H)); bg.setFillColor(sf::Color(14, 12, 40)); win_.draw(bg); }
    for (int i = 0; i < 60; ++i) {                                                   // a few twinkling stars (the baked sky has none)
        float x = hash01(i) * W, y = 14.f + hash01(i + 90) * 250.f;
        float fade = 1.f - clamp01((x - 700.f) / 520.f);
        float tw = 0.4f + 0.6f * (0.5f + 0.5f * (float)std::sin(time_ * (1.0 + hash01(i + 300)) + (float)i));
        sf::CircleShape st(1.4f);
        st.setPosition(x, y);
        st.setFillColor(sf::Color(255, 250, 220, (sf::Uint8)(210.f * tw * fade)));
        win_.draw(st);
    }
    const List<LevelDef>& camp = levels_.campaign();
    const int here = currentMission();
    // the lamp posts glow softly (one warm halo per post)
    for (float x = 40.f; x < W; x += 150.f) {
        float y = mapNode(1, 0).y;
        for (size_t i = 0; i < camp.size(); ++i) { sf::Vector2f p = mapNode(camp[i].act, camp[i].order); if (p.x <= x) y = p.y; }
        sf::CircleShape halo(26.f, 24);
        halo.setOrigin(26.f, 26.f);
        halo.setPosition(x, y - 94.f);
        halo.setFillColor(sf::Color(255, 226, 140, 16));
        win_.draw(halo);
    }
    // the route Bob has already run: a gold dashed line from the first badge to the one he stands at
    for (int i = 0; i < here; ++i) {
        sf::Vector2f a = mapNode(camp[(size_t)i].act, camp[(size_t)i].order), b = mapNode(camp[(size_t)i + 1].act, camp[(size_t)i + 1].order);
        for (int k = 0; k < 10; ++k) thick(win_, a + (b - a) * ((float)k / 10.f), a + (b - a) * (((float)k + 0.55f) / 10.f), 6.f, sf::Color(255, 206, 70));
    }
    // title, stars, the act signs
    {
        drawRoundRect(win_, sf::FloatRect(470.f, 10.f, 340.f, 50.f), 14.f, sf::Color(12, 10, 36, 215), Theme::Gold(), 2.f);
        drawRole(win_, fonts_, TypeRole::Heading, "THE ESCAPE ROUTE", 640.f, 12.f, 34);
        sf::FloatRect chip(22.f, 14.f, 168.f, 36.f);
        drawRoundRect(win_, chip, 12.f, sf::Color(12, 10, 36, 215), Theme::Ink(), 3.f);
        drawStar(win_, sf::Vector2f(chip.left + 24.f, chip.top + 18.f), 13.f, Theme::Ink());
        drawStar(win_, sf::Vector2f(chip.left + 24.f, chip.top + 18.f), 10.f, Theme::Gold());
        drawInkText(win_, fonts_.ui(), std::to_string(save_.totalStars()) + " / " + std::to_string(3 * (int)camp.size()), chip.left + 46.f, chip.top + 5.f, 20, Theme::Gold(), 2.f);
        for (int a = 1; a <= 5; ++a) {
            float cx = 128.f + 256.f * (float)(a - 1), sy = 150.f;
            sf::FloatRect sign(cx - 100.f, sy, 200.f, 46.f);
            {   sf::ConvexShape ptr(3); ptr.setPoint(0, sf::Vector2f(cx - 9.f, sy + 46.f)); ptr.setPoint(1, sf::Vector2f(cx + 9.f, sy + 46.f)); ptr.setPoint(2, sf::Vector2f(cx, sy + 58.f)); ptr.setFillColor(withAlpha(Theme::Gold(), 0.9f)); win_.draw(ptr); }    // a small pointer down to its landmark
            drawRoundRect(win_, sf::FloatRect(sign.left + 3.f, sign.top + 4.f, sign.width, sign.height), 10.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
            drawRoundRect(win_, sign, 10.f, sf::Color(14, 12, 40, 225), withAlpha(Theme::Gold(), 0.9f), 2.f);
            drawText(win_, fonts_.ui(), "ACT " + std::to_string(a), cx, sign.top + 2.f, 15, Theme::Gold(), true);
            drawText(win_, fonts_.ui(), levels_.actTitle(a), cx, sign.top + 20.f, 19, Theme::Text(), true);
        }
    }
    // the mission badges
    List<Button> bs = buttons();
    const LevelDef* hoverDef = nullptr;
    for (size_t i = 0; i < camp.size(); ++i) {
        const LevelDef& d = camp[i];
        sf::Vector2f p = mapNode(d.act, d.order);
        int stars = save_.stars(d.id);
        bool locked = !unlocked(d.id), cleared = stars > 0, current = (int)i == here;
        bool hover = !locked && sf::FloatRect(p.x - 42.f, p.y - 42.f, 84.f, 84.f).contains(mouse);
        if (hover) hoverDef = &d;
        sf::CircleShape shadow(38.f, 36);
        shadow.setOrigin(38.f, 38.f);
        shadow.setPosition(p.x + 3.f, p.y + 6.f);
        shadow.setFillColor(sf::Color(0, 0, 0, 120));
        win_.draw(shadow);
        sf::Color rim = locked ? sf::Color(110, 108, 140) : cleared ? sf::Color(120, 226, 150) : Theme::Gold();
        sf::CircleShape ring((36.f + (hover ? 3.f : 0.f)), 40);                                                      // metal medal: outer ring, dark face, inner ring
        ring.setOrigin(ring.getRadius(), ring.getRadius());
        ring.setPosition(p);
        ring.setFillColor(sf::Color(18, 16, 44));
        ring.setOutlineThickness(5.f);
        ring.setOutlineColor(rim);
        win_.draw(ring);
        sf::CircleShape face(27.f, 36);
        face.setOrigin(27.f, 27.f);
        face.setPosition(p);
        face.setFillColor(locked ? sf::Color(40, 38, 66) : cleared ? sf::Color(40, 120, 84) : sf::Color(62, 54, 130));
        face.setOutlineThickness(2.f);
        face.setOutlineColor(sf::Color(8, 6, 20));
        win_.draw(face);
        if (current && !locked) {                                                                                  // a slow halo (no flashing)
            float pulse = 0.5f + 0.5f * (float)std::sin(time_ * 2.0);
            sf::CircleShape halo((44.f + 4.f * pulse), 40);
            halo.setOrigin(halo.getRadius(), halo.getRadius());
            halo.setPosition(p);
            halo.setFillColor(sf::Color::Transparent);
            halo.setOutlineThickness(3.f);
            halo.setOutlineColor(sf::Color(255, 206, 70, (sf::Uint8)(90.f + 90.f * pulse)));
            win_.draw(halo);
        }
        drawInkText(win_, fonts_.ui(), d.id, p.x, p.y - 17.f, (unsigned)(25.f), locked ? Theme::Dim() : Theme::Text(), 2.f, true);
        if (locked) Ui::padlock(win_, sf::Vector2f(p.x + 27.f, p.y - 29.f), 0.40f, 0.f, true);
        if (cleared) {                                                                                             // three stars in an arc under the medal
            for (int k = 0; k < 3; ++k) {
                sf::Vector2f c(p.x + (float)(k - 1) * 20.f, p.y + (49.f + (k == 1 ? 3.f : 0.f)));
                drawStar(win_, c, 9.f, Theme::Ink());
                drawStar(win_, c, 7.f, k < stars ? Theme::Gold() : sf::Color(70, 66, 100));
            }
        }
        if (!(!locked && (current || hover)))                                                      // a small name under every medal (two rows so neighbours never collide)
            drawInkText(win_, fonts_.ui(), ellipsize(fonts_.ui(), d.title, 12, 100.f), p.x, p.y + 64.f + (d.order % 2 == 1 ? 18.f : 0.f), 12, locked ? sf::Color(150, 146, 190) : Theme::Text(), 2.f, true);
        if (!locked && (current || hover)) {                                                                        // the name tag only for the mission Bob is heading to or under the mouse
            float tw = textWidth(fonts_.ui(), d.title, 16) + 20.f;
            sf::FloatRect tag(p.x - tw / 2.f, p.y - 56.f - 40.f, tw, 24.f);
            drawRoundRect(win_, tag, 8.f, sf::Color(12, 10, 36, 230), Theme::Gold(), 2.f);
            drawText(win_, fonts_.ui(), d.title, p.x, tag.top + 2.f, 16, Theme::Text(), true);
        }
    }
    // Bob, standing at the next mission
    {
        bool moving = false;
        sf::Vector2f target = mapBobSpot(camp[(size_t)here]);
        if (std::fabs(target.x - mapBobX_) > 2.f || std::fabs(target.y - mapBobY_) > 2.f) moving = true;
        if (mapBobX_ < 0.f) { mapBobX_ = target.x; mapBobY_ = target.y; }
        Characters::robber(win_, sf::Vector2f(mapBobX_, mapBobY_ + 30.f), 1.35f, time_, moving ? RobberPose::Walk : RobberPose::Idle, 1, save_.outfit());
    }
    // a plaque about the mission under the mouse
    if (hoverDef) {
        drawPanel(win_, sf::FloatRect(190.f, 700.f, 900.f, 62.f), Theme::PanelDeep(), Theme::Gold());
        drawText(win_, fonts_.ui(), hoverDef->id + "   " + hoverDef->title, 210.f, 704.f, 22, Theme::Gold());
        drawText(win_, fonts_.regular, ellipsize(fonts_.regular, hoverDef->concept_, 16, 860.f), 210.f, 734.f, 16, Theme::Text());
    } else {
        drawText(win_, fonts_.regular, "Click a mission. Bob waits at the next one.", 640.f, 748.f, 16, Theme::Dim(), true);
    }
    drawButtons(mouse);
    if (!lockedId_.empty()) drawLockPopup(mouse);                                         // a locked mission was clicked: the padlock popup
}

// ---------------------------------------------------------------------------------------------------------------------------
// "NEW PAGE!" - the first time a mission is cleared Bob's notebook gets a page about its algorithm (the "new gadget" popup of the references).
// ---------------------------------------------------------------------------------------------------------------------------
// ---- the new notebook page --------------------------------------------------------------------------------------------------------------------
// The first clear of a mission writes a page in Bob's notebook.  The page pops in with a little flip, its text types itself, sparkles circle it and a red
// NEW! stamp lands on it; ten page icons show how many pages are written; "Continue" sends the page flying into the notebook in the corner.
static void miniBook(sf::RenderTarget& w, sf::Vector2f c, float s, sf::Color cover) {
    sf::RectangleShape b(sf::Vector2f(46.f * s, 58.f * s));
    b.setOrigin(23.f * s, 29.f * s);
    b.setPosition(c);
    b.setFillColor(cover);
    b.setOutlineThickness(3.f * s);
    b.setOutlineColor(Theme::Ink());
    w.draw(b);
    sf::RectangleShape pg(sf::Vector2f(36.f * s, 4.f * s));
    pg.setPosition(c.x - 18.f * s, c.y + 22.f * s);
    pg.setFillColor(sf::Color(250, 244, 222));
    w.draw(pg);
    sf::RectangleShape bd(sf::Vector2f(8.f * s, 58.f * s));
    bd.setOrigin(0.f, 29.f * s);
    bd.setPosition(c.x - 23.f * s, c.y);
    bd.setFillColor(darken(cover, 0.3f));
    w.draw(bd);
    drawStar(w, sf::Vector2f(c.x + 4.f * s, c.y - 6.f * s), 9.f * s, sf::Color(255, 200, 61));
}

// the page itself, drawn through `tr` (its middle is the origin); type01 = how much of the text is typed; stamp01 = the NEW! stamp (0 not yet, 1 landed)
void App::drawNotePage(const sf::Transform& tr, const MissionStory& ms, float type01, float stamp01) {
    sf::RenderStates rs(tr);
    sf::RectangleShape sh(sf::Vector2f(640.f, 410.f));
    sh.setOrigin(320.f, 205.f);
    sh.setPosition(10.f, 12.f);
    sh.setFillColor(sf::Color(0, 0, 0, 120));
    win_.draw(sh, rs);
    sf::RectangleShape paper(sf::Vector2f(640.f, 410.f));
    paper.setOrigin(320.f, 205.f);
    paper.setFillColor(sf::Color(250, 244, 222));
    paper.setOutlineThickness(5.f);
    paper.setOutlineColor(Theme::Ink());
    win_.draw(paper, rs);
    sf::VertexArray fold(sf::Quads, 4);                                              // a soft shading at the bottom: the paper is not flat
    fold[0] = sf::Vertex(sf::Vector2f(-320.f, 120.f), sf::Color(0, 0, 0, 0)); fold[1] = sf::Vertex(sf::Vector2f(320.f, 120.f), sf::Color(0, 0, 0, 0));
    fold[2] = sf::Vertex(sf::Vector2f(320.f, 205.f), sf::Color(120, 100, 60, 46)); fold[3] = sf::Vertex(sf::Vector2f(-320.f, 205.f), sf::Color(120, 100, 60, 46));
    win_.draw(fold, rs);
    for (int i = 0; i < 12; ++i) { sf::RectangleShape ln(sf::Vector2f(580.f, 1.5f)); ln.setPosition(-290.f, -100.f + (float)i * 28.f); ln.setFillColor(sf::Color(150, 170, 220, 150)); win_.draw(ln, rs); }
    sf::RectangleShape margin(sf::Vector2f(3.f, 410.f));
    margin.setPosition(-258.f, -205.f);
    margin.setFillColor(sf::Color(220, 90, 100, 180));
    win_.draw(margin, rs);
    for (int i = 0; i < 6; ++i) { sf::CircleShape ring(10.f, 16); ring.setOrigin(10.f, 10.f); ring.setPosition(-290.f + (float)i * 116.f, -205.f); ring.setFillColor(sf::Color(70, 66, 100)); ring.setOutlineThickness(3.f); ring.setOutlineColor(Theme::Ink()); win_.draw(ring, rs); }
    auto put = [&](const std::string& text, float x, float y, unsigned size, sf::Color c, const sf::Font& f) {
        sf::Text tx;
        tx.setFont(f);
        tx.setString(utf8(text));
        tx.setCharacterSize(size);
        tx.setFillColor(c);
        tx.setPosition(x, y);
        win_.draw(tx, rs);
    };
    int idx = levels_.indexOf(levelId_) + 1;
    put("BOB'S NOTEBOOK", -236.f, -182.f, 18, sf::Color(190, 60, 80), fonts_.ui());
    put("PAGE " + std::to_string(idx) + " / " + std::to_string((int)levels_.campaign().size()), 190.f, -182.f, 18, sf::Color(130, 120, 140), fonts_.ui());
    put(ms.page.algorithm, -236.f, -150.f, 36, sf::Color(40, 30, 90), fonts_.heading());
    // the rule types itself letter by letter on the ruled lines
    List<std::string> lines = wrapText(fonts_.symbols, ms.page.rule, 20, 500.f);
    size_t total = 0;
    for (size_t i = 0; i < lines.size(); ++i) total += lines[i].size();
    size_t shown = (size_t)((float)total * type01 + 0.5f), used = 0;
    for (size_t i = 0; i < lines.size() && i < 5; ++i) {
        size_t take = shown > used ? (shown - used < lines[i].size() ? shown - used : lines[i].size()) : 0;
        used += lines[i].size();
        if (take > 0) put(lines[i].substr(0, take), -236.f, -84.f + (float)i * 28.f, 20, sf::Color(40, 44, 110), fonts_.symbols);
    }
    List<std::string> tl = wrapText(fonts_.ui(), "TIME  " + ms.page.complexity, 19, 330.f);
    if (type01 >= 1.f) for (size_t i = 0; i < tl.size() && i < 2; ++i) put(tl[i], -236.f, 126.f + (float)i * 26.f, 19, sf::Color(30, 120, 70), fonts_.ui());
    if (stamp01 > 0.f) {                                                              // the NEW! stamp slams down: starts big, lands with a tiny bounce
        float sc = 1.f + 1.6f * (1.f - easeOutBack(stamp01)) ;
        sf::Transform st;
        st.translate(220.f, 140.f).rotate(-12.f).scale(sc, sc);
        sf::RenderStates rs3(tr * st);
        sf::RectangleShape sb(sf::Vector2f(110.f, 50.f));
        sb.setOrigin(55.f, 25.f);
        sb.setFillColor(sf::Color::Transparent);
        sb.setOutlineThickness(4.f);
        sb.setOutlineColor(sf::Color(190, 52, 60, (sf::Uint8)(210.f * stamp01)));
        win_.draw(sb, rs3);
        sf::Text nt;
        nt.setFont(fonts_.victory());
        nt.setString("NEW!");
        nt.setCharacterSize(30);
        nt.setFillColor(sf::Color(190, 52, 60, (sf::Uint8)(210.f * stamp01)));
        sf::FloatRect nb = nt.getLocalBounds();
        nt.setOrigin(nb.left + nb.width / 2.f, nb.top + nb.height / 2.f);
        win_.draw(nt, rs3);
    }
}

void App::drawNewPagePopup(sf::Vector2f mouse) {
    const MissionStory* ms = story_.mission(levelId_);
    if (!ms) return;
    const float W = (float)kW, H = (float)kH;
    const double age = screenAge_ - 1.8;
    const float k = easeOutBack(clamp01((float)(age / 0.6)));
    sf::RectangleShape dim(sf::Vector2f(W, H));
    dim.setFillColor(sf::Color(4, 4, 24, (sf::Uint8)(190.f * clamp01((float)(age / 0.3)))));
    win_.draw(dim);
    for (int i = 0; i < 4; ++i) {                                                  // a pool of light on the street under the page
        sf::CircleShape sp(250.f - (float)i * 34.f, 48);
        sp.setOrigin(sp.getRadius(), sp.getRadius());
        sp.setScale(1.f, 0.24f);
        sp.setPosition(640.f, 650.f);
        sp.setFillColor(sf::Color(255, 220, 90, (sf::Uint8)(24 + i * 14)));
        win_.draw(sp);
    }
    float nbPulse = 1.f + 0.08f * (float)std::sin(time_ * 4.0);                    // the notebook waits in the corner and breathes
    miniBook(win_, sf::Vector2f(70.f, 690.f), nbPulse, sf::Color(74, 46, 140));
    drawInkText(win_, fonts_.ui(), "Bob's Notebook", 70.f, 726.f, 14, Theme::Gold(), 2.f, true);
    // the page: pops in with a flip (it turns around its vertical axis), then rocks gently
    float flip = clamp01((float)(age / 0.5));
    sf::Transform tr;
    tr.translate(640.f, 390.f + 30.f * (1.f - k)).rotate(-2.f + 4.f * (1.f - k) + 0.6f * (float)std::sin(time_ * 1.6)).scale(k * (0.15f + 0.85f * std::sin(flip * 1.5708f)), k);
    float type01 = clamp01((float)((age - 0.6) / 1.4));
    float stamp01 = clamp01((float)((age - 2.0) / 0.35));
    drawNotePage(tr, *ms, type01, stamp01);
    if (stamp01 > 0.f && stamp01 < 1.f) for (int i = 0; i < 8; ++i) {              // a puff of sparkles where the stamp lands
        float a = (float)i * 0.785f, d = 40.f + 90.f * stamp01;
        drawStar(win_, sf::Vector2f(860.f + d * std::cos(a), 530.f + d * std::sin(a) * 0.6f), 7.f * (1.f - stamp01), sf::Color(255, 230, 140), (float)(i * 40));
    }
    for (int i = 0; i < 10; ++i) {                                                 // sparkles circle the page
        float a = (float)(time_ * 0.8 + i * 0.628), rx = 360.f, ry = 240.f;
        drawStar(win_, sf::Vector2f(640.f + rx * std::cos(a), 390.f + ry * std::sin(a)), 4.f + 3.f * (float)std::sin(time_ * 4.0 + i), withAlpha(Theme::Gold(), 0.5f * k), (float)(time_ * 60.0 + i * 20));
    }
    Ui::burstTitle(win_, fonts_, sf::Vector2f(640.f, 110.f), "NEW PAGE!", 50, Theme::Gold(), sf::Color(74, 46, 140), age, time_);
    BobArt::head(win_, Pal::Colour(), sf::Vector2f(330.f, 146.f + 6.f * (float)std::sin(time_ * 3.0)), 0.55f, BobExpr::Grin, 1, 0.5f, time_);
    // ten page icons: the written ones are lit, this one pulses
    {
        const List<LevelDef>& camp = levels_.campaign();
        for (int i = 0; i < (int)camp.size(); ++i) {
            bool written = save_.stars(camp[(size_t)i].id) > 0, me = camp[(size_t)i].id == levelId_;
            float px = 640.f - 4.5f * 34.f + (float)i * 34.f;
            float pul = me ? 0.85f + 0.15f * (float)std::sin(time_ * 5.0) : 1.f;
            sf::RectangleShape pg(sf::Vector2f(20.f * pul, 26.f * pul));
            pg.setOrigin(10.f * pul, 13.f * pul);
            pg.setPosition(px, 626.f);
            pg.setFillColor(written ? sf::Color(250, 244, 222) : sf::Color(50, 48, 80));
            pg.setOutlineThickness(2.f);
            pg.setOutlineColor(me ? Theme::Gold() : Theme::Ink());
            win_.draw(pg);
        }
    }
    sf::FloatRect cb(540.f, 664.f, 200.f, 56.f);          // (the same rectangle as the Continue button of the result page)
    { float pulse = 0.5f + 0.5f * (float)std::sin(time_ * 3.0); drawGlow(win_, cb, 14.f, Theme::Gold(), 0.18f + 0.22f * pulse); }
    Ui::plank(win_, fonts_, cb, "Continue", cb.contains(mouse), true, 22);
}

// The hint: Bob explains the idea in a speech bubble (algorithm, rule, his own line), the goal and the time bound sit on navy-and-gold plates.
// A hint only explains; it never makes the move, so the stars are not affected.
void App::drawHintPopup(sf::Vector2f mouse) {
    if (!level_) return;
    const MissionStory* ms = story_.loaded() ? story_.mission(levelId_) : nullptr;
    const float W = (float)kW, H = (float)kH;
    sf::RectangleShape dim(sf::Vector2f(W, H));
    dim.setFillColor(sf::Color(4, 4, 20, 190));
    win_.draw(dim);
    // Bob, bottom left, with his sack
    const Pal pal = Pal::Colour();
    BobArt::sack(win_, pal, fonts_, sf::Vector2f(86.f, H - 4.f), 0.7f);
    BobArt::torso(win_, pal, sf::Vector2f(236.f, H - 26.f), 0.9f, 1, false, time_);
    BobArt::head(win_, pal, sf::Vector2f(240.f, H - 130.f), 0.9f, BobExpr::Grin, 1, 0.9f, time_);
    // the bubble: sized to its text
    const std::string rule = ms ? ms->page.rule : level_->def.concept_;
    const float bx = 380.f, bw = 740.f, tw = bw - 64.f;
    List<std::string> ruleLines = wrapText(fonts_.ui(), rule, 24, tw);
    List<std::string> bobLines = ms && !ms->bob.empty() ? wrapText(fonts_.regular, "\"" + ms->bob + "\"", 17, tw) : List<std::string>();
    float th = 24.f + (ms ? 50.f : 0.f) + 14.f + (float)ruleLines.size() * 32.f + (bobLines.size() ? 14.f + (float)bobLines.size() * 24.f : 0.f) + 26.f;
    sf::FloatRect bub(bx, 96.f, bw, th < 230.f ? 230.f : th);
    // tail first (so the bubble outline covers its root), then shadow, bubble
    sf::Vector2f tip(318.f, H - 190.f);
    sf::ConvexShape tail(3);
    tail.setPoint(0, sf::Vector2f(bub.left + 40.f, bub.top + bub.height - 6.f));
    tail.setPoint(1, sf::Vector2f(bub.left + 110.f, bub.top + bub.height - 6.f));
    tail.setPoint(2, tip);
    tail.setFillColor(sf::Color(252, 248, 236));
    tail.setOutlineThickness(5.f);
    tail.setOutlineColor(Theme::Ink());
    win_.draw(tail);
    drawRoundRect(win_, sf::FloatRect(bub.left + 6.f, bub.top + 8.f, bub.width, bub.height), 26.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
    drawRoundRect(win_, bub, 26.f, sf::Color(252, 248, 236), Theme::Ink(), 5.f);
    sf::ConvexShape root(3);
    root.setPoint(0, sf::Vector2f(bub.left + 46.f, bub.top + bub.height - 8.f));
    root.setPoint(1, sf::Vector2f(bub.left + 104.f, bub.top + bub.height - 8.f));
    root.setPoint(2, sf::Vector2f(bub.left + 76.f, bub.top + bub.height + 22.f));
    root.setFillColor(sf::Color(252, 248, 236));
    win_.draw(root);
    float y = bub.top + 18.f;
    drawText(win_, fonts_.ui(), "BOB'S HINT", bub.left + 32.f, y, 18, sf::Color(190, 52, 60));
    y += 26.f;
    if (ms) {
        drawText(win_, fonts_.ui(), ms->page.algorithm, bub.left + 32.f, y, 32, sf::Color(46, 40, 92));
        sf::RectangleShape ul(sf::Vector2f(textWidth(fonts_.ui(), ms->page.algorithm, 32), 3.f));
        ul.setPosition(bub.left + 32.f, y + 40.f);
        ul.setFillColor(Theme::Gold());
        win_.draw(ul);
        y += 54.f;
    }
    for (size_t i = 0; i < ruleLines.size(); ++i) drawText(win_, fonts_.ui(), ruleLines[i], bub.left + 32.f, y + (float)i * 32.f, 24, sf::Color(40, 30, 56));
    y += (float)ruleLines.size() * 32.f + 10.f;
    for (size_t i = 0; i < bobLines.size(); ++i) drawText(win_, fonts_.regular, bobLines[i], bub.left + 32.f, y + (float)i * 24.f, 17, sf::Color(120, 110, 140));
    // the goal and the time bound on plates under the bubble
    float py = bub.top + bub.height + 36.f;
    List<std::string> goal = wrapText(fonts_.regular, level_->objective(), 16, bw - 40.f);
    float gh = 40.f + (float)(goal.size() < 3 ? goal.size() : 3) * 22.f;
    sf::FloatRect gp(bx + 60.f, py, bw - 60.f, gh);
    drawRoundRect(win_, sf::FloatRect(gp.left + 4.f, gp.top + 5.f, gp.width, gp.height), 14.f, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
    drawRoundRect(win_, gp, 14.f, sf::Color(14, 14, 40, 245), sf::Color(200, 160, 60), 3.f);
    drawText(win_, fonts_.ui(), "THE GOAL", gp.left + 20.f, gp.top + 6.f, 16, Theme::Gold());
    for (size_t i = 0; i < goal.size() && i < 3; ++i) drawText(win_, fonts_.regular, goal[i], gp.left + 20.f, gp.top + 30.f + (float)i * 22.f, 16, Theme::Text());
    float ty = gp.top + gp.height + 14.f;
    if (ms) {
        const std::string tstr = "TIME   " + ms->page.complexity;
        float tcw = textWidth(fonts_.ui(), tstr, 17) + 36.f;
        if (tcw > bw - 260.f) tcw = bw - 260.f;
        sf::FloatRect chip(gp.left, ty, tcw, 38.f);
        drawRoundRect(win_, chip, 12.f, sf::Color(14, 14, 40, 245), sf::Color(200, 160, 60), 2.f);
        drawText(win_, fonts_.ui(), ellipsize(fonts_.ui(), tstr, 17, tcw - 30.f), chip.left + 16.f, chip.top + 8.f, 17, Theme::Text());
    }
    Ui::plank(win_, fonts_, sf::FloatRect(bx + bw - 190.f, ty, 190.f, 40.f), "Got it", sf::FloatRect(bx + bw - 190.f, ty, 190.f, 40.f).contains(mouse), true, 20);
    drawText(win_, fonts_.regular, "A hint explains the idea. It does not make the move for you, so your stars are not affected.", bx + bw / 2.f + 20.f, ty + 56.f, 14, Theme::Dim(), true);
}


// ---------------------------------------------------------------------------------------------------------------------------------------------
// The padlock popup: a mission you cannot start yet.  The card pops in, a chained padlock rattles every couple of seconds (the shackle tries to open and fails,
// the chains swing, a glint sweeps over the gold), the route strip fills in dot by dot with Bob's head over the mission he is up to, and the gold button takes
// you there.  Any click outside, Esc or Close dismisses it.
// ---------------------------------------------------------------------------------------------------------------------------------------------
namespace {
sf::Color mixColors(sf::Color a, sf::Color b, float k) { return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * k), (sf::Uint8)(a.g + (b.g - a.g) * k), (sf::Uint8)(a.b + (b.b - a.b) * k)); }

void chainLinks(sf::RenderTarget& w, sf::Vector2f a, sf::Vector2f b, float sway, float phase) {
    sf::Vector2f d = b - a;
    float len = std::sqrt(d.x * d.x + d.y * d.y);
    float ang = std::atan2(d.y, d.x) * 180.f / 3.14159265f;
    int n = (int)(len / 17.f);
    for (int i = 0; i <= n; ++i) {
        float u = (float)i / (float)n;
        sf::Vector2f p = a + d * u + sf::Vector2f(-d.y, d.x) / len * (sway * (float)std::sin(u * 3.14159265f + phase));
        sf::CircleShape link(1.f, 20);
        link.setOrigin(1.f, 1.f);
        link.setScale((i % 2 == 0) ? 11.f : 6.f, (i % 2 == 0) ? 6.f : 11.f);
        link.setRotation(ang);
        link.setPosition(p);
        link.setFillColor(sf::Color(0, 0, 0, 0));
        link.setOutlineThickness(0.38f);
        link.setOutlineColor(sf::Color(176, 180, 206));
        w.draw(link);
        sf::CircleShape dark(1.f, 20);
        dark.setOrigin(1.f, 1.f);
        dark.setScale((i % 2 == 0) ? 12.5f : 7.5f, (i % 2 == 0) ? 7.5f : 12.5f);
        dark.setRotation(ang);
        dark.setPosition(p);
        dark.setFillColor(sf::Color(0, 0, 0, 0));
        dark.setOutlineThickness(0.15f);
        dark.setOutlineColor(sf::Color(8, 6, 20));
        w.draw(dark);
    }
}

// a big gold padlock: steel shackle, shaded body, engraved ring, a keyhole that glows red, a glint that sweeps over it now and then
void fancyPadlock(sf::RenderTarget& w, sf::Vector2f c, float s, double time, float rattle) {
    const sf::Color ink(8, 6, 20);
    float lift = 9.f * rattle * (float)std::fabs(std::sin(time * 26.0));                  // the shackle tries to pop open
    // shackle
    sf::VertexArray ring(sf::TriangleStrip);
    for (int i = 0; i <= 24; ++i) {
        float a = 3.14159265f * (float)i / 24.f;
        sf::Vector2f outer(c.x - std::cos(a) * 50.f * s, c.y - 6.f * s - lift * s - std::sin(a) * 58.f * s);
        sf::Vector2f inner(c.x - std::cos(a) * 32.f * s, c.y - 6.f * s - lift * s - std::sin(a) * 40.f * s);
        float k = 0.5f + 0.5f * std::cos(a * 1.6f);
        sf::Color col((sf::Uint8)(150 + 70 * k), (sf::Uint8)(156 + 70 * k), (sf::Uint8)(186 + 60 * k));
        ring.append(sf::Vertex(outer, col));
        ring.append(sf::Vertex(inner, col));
    }
    sf::VertexArray edge(sf::LineStrip);
    for (int i = 0; i <= 24; ++i) { float a = 3.14159265f * (float)i / 24.f; edge.append(sf::Vertex(sf::Vector2f(c.x - std::cos(a) * 51.f * s, c.y - 6.f * s - lift * s - std::sin(a) * 59.f * s), ink)); }
    w.draw(ring);
    w.draw(edge);
    for (int sd = -1; sd <= 1; sd += 2) {                                                // the two legs of the shackle going into the body
        sf::RectangleShape leg(sf::Vector2f(18.f * s, (14.f + lift) * s));
        leg.setOrigin(9.f * s, 0.f);
        leg.setPosition(c.x + (float)sd * 41.f * s, c.y - 8.f * s - lift * s);
        leg.setFillColor(sf::Color(190, 196, 220));
        leg.setOutlineThickness(2.f * s);
        leg.setOutlineColor(ink);
        w.draw(leg);
    }
    // body: a vertical gold gradient with a lighter top and darker bottom, a bevel and rivets
    sf::FloatRect body(c.x - 66.f * s, c.y - 6.f * s, 132.f * s, 104.f * s);
    sf::RectangleShape out(sf::Vector2f(body.width + 8.f * s, body.height + 8.f * s));
    out.setPosition(body.left - 4.f * s, body.top - 4.f * s);
    out.setFillColor(ink);
    w.draw(out);
    sf::VertexArray g(sf::Quads, 4);
    g[0] = sf::Vertex(sf::Vector2f(body.left, body.top), sf::Color(255, 226, 120));
    g[1] = sf::Vertex(sf::Vector2f(body.left + body.width, body.top), sf::Color(255, 214, 90));
    g[2] = sf::Vertex(sf::Vector2f(body.left + body.width, body.top + body.height), sf::Color(176, 118, 24));
    g[3] = sf::Vertex(sf::Vector2f(body.left, body.top + body.height), sf::Color(196, 134, 30));
    w.draw(g);
    sf::RectangleShape bevel(sf::Vector2f(body.width - 12.f * s, 12.f * s));
    bevel.setPosition(body.left + 6.f * s, body.top + 6.f * s);
    bevel.setFillColor(sf::Color(255, 246, 190, 140));
    w.draw(bevel);
    sf::RectangleShape shade(sf::Vector2f(body.width * 0.22f, body.height));
    shade.setPosition(body.left + body.width * 0.78f, body.top);
    shade.setFillColor(sf::Color(90, 50, 0, 60));
    w.draw(shade);
    for (int i = 0; i < 4; ++i) {                                                        // rivets
        sf::CircleShape rv(4.f * s, 12);
        rv.setOrigin(4.f * s, 4.f * s);
        rv.setPosition(body.left + (i % 2 ? body.width - 12.f * s : 12.f * s), body.top + (i / 2 ? body.height - 12.f * s : 22.f * s));
        rv.setFillColor(sf::Color(150, 100, 20));
        rv.setOutlineThickness(1.5f * s);
        rv.setOutlineColor(ink);
        w.draw(rv);
    }
    // the keyhole plate and the red glow inside it
    sf::Vector2f kc(c.x, body.top + body.height * 0.52f);
    sf::CircleShape plate(26.f * s, 28);
    plate.setOrigin(26.f * s, 26.f * s);
    plate.setPosition(kc);
    plate.setFillColor(sf::Color(150, 96, 18));
    plate.setOutlineThickness(3.f * s);
    plate.setOutlineColor(ink);
    w.draw(plate);
    float glowK = 0.5f + 0.5f * (float)std::sin(time * 3.0);
    sf::CircleShape gl(30.f * s, 28);
    gl.setOrigin(30.f * s, 30.f * s);
    gl.setPosition(kc);
    gl.setFillColor(sf::Color(255, 60, 50, (sf::Uint8)(30.f + 40.f * glowK)));
    w.draw(gl);
    sf::CircleShape hole(10.f * s, 20);
    hole.setOrigin(10.f * s, 10.f * s);
    hole.setPosition(kc.x, kc.y - 5.f * s);
    hole.setFillColor(ink);
    w.draw(hole);
    sf::ConvexShape slot(4);
    slot.setPoint(0, sf::Vector2f(kc.x - 5.f * s, kc.y - 2.f * s)); slot.setPoint(1, sf::Vector2f(kc.x + 5.f * s, kc.y - 2.f * s));
    slot.setPoint(2, sf::Vector2f(kc.x + 8.f * s, kc.y + 18.f * s)); slot.setPoint(3, sf::Vector2f(kc.x - 8.f * s, kc.y + 18.f * s));
    slot.setFillColor(ink);
    w.draw(slot);
    sf::CircleShape eye(3.f * s, 10);
    eye.setOrigin(3.f * s, 3.f * s);
    eye.setPosition(kc.x, kc.y - 5.f * s);
    eye.setFillColor(sf::Color(255, 90, 70, (sf::Uint8)(120.f + 120.f * glowK)));
    w.draw(eye);
    // a glint that sweeps across the body every few seconds
    float gp = (float)std::fmod(time, 3.2) / 0.9f;
    if (gp < 1.f) {
        sf::View keep = w.getView();
        sf::Vector2f vs = keep.getSize(), vc = keep.getCenter();
        sf::FloatRect vp = keep.getViewport();
        sf::View clip(body);
        clip.setViewport(sf::FloatRect(vp.left + vp.width * (body.left - (vc.x - vs.x / 2.f)) / vs.x, vp.top + vp.height * (body.top - (vc.y - vs.y / 2.f)) / vs.y, vp.width * body.width / vs.x, vp.height * body.height / vs.y));
        w.setView(clip);
        sf::RectangleShape band(sf::Vector2f(26.f * s, body.height * 1.6f));
        band.setOrigin(13.f * s, body.height * 0.8f);
        band.setRotation(20.f);
        band.setPosition(body.left - 40.f * s + gp * (body.width + 80.f * s), body.top + body.height / 2.f);
        band.setFillColor(sf::Color(255, 255, 255, 120));
        w.draw(band);
        w.setView(keep);
    }
}
}  // namespace

void App::drawLockPopup(sf::Vector2f mouse) {
    const List<LevelDef>& camp = levels_.campaign();
    const int here = currentMission();
    const LevelDef* d = levels_.find(lockedId_);
    const float W = (float)kW, H = (float)kH, cx = W / 2.f;
    const double age = lockAge_;
    const float k = easeOutBack(clamp01((float)(age / 0.45)));
    sf::RectangleShape dim(sf::Vector2f(W, H));
    dim.setFillColor(sf::Color(4, 4, 18, (sf::Uint8)(190.f * clamp01((float)(age / 0.25)))));
    win_.draw(dim);
    sf::FloatRect card(360.f, 110.f, 560.f, 520.f);
    drawRoundRect(win_, sf::FloatRect(card.left + 7.f, card.top + 9.f, card.width, card.height), 22.f, sf::Color(0, 0, 0, 120), sf::Color::Transparent);
    drawRoundRect(win_, card, 22.f, sf::Color(14, 14, 40, 248), Theme::Gold(), 4.f);
    if (k < 0.97f) {                                                                        // while popping in, mask the card by its growing size
        sf::RectangleShape veil(sf::Vector2f(W, H));
        veil.setFillColor(sf::Color(4, 4, 18, (sf::Uint8)(160.f * (1.f - k))));
        win_.draw(veil);
    }
    // a rattle every 2.6 s: the lock shakes, the chains swing
    double ph = std::fmod(age + 0.3, 2.6);
    float rattle = ph < 0.5 ? (float)(1.0 - ph / 0.5) : 0.f;
    float shake = 6.f * rattle * (float)std::sin(age * 50.0);
    sf::Vector2f lc(cx + shake, 196.f);
    drawGlow(win_, sf::FloatRect(cx - 120.f, 110.f, 240.f, 200.f), 100.f, sf::Color(255, 180, 60), 0.10f + 0.04f * (float)std::sin(age * 2.0));
    // two chains cross behind the lock, bolted to the card corners
    float sway = 5.f + 9.f * rattle;
    chainLinks(win_, sf::Vector2f(card.left + 26.f, 134.f), sf::Vector2f(card.left + card.width - 26.f, 300.f), sway, (float)age * 3.f);
    chainLinks(win_, sf::Vector2f(card.left + card.width - 26.f, 134.f), sf::Vector2f(card.left + 26.f, 300.f), sway, (float)age * 3.f + 1.5f);
    for (int i = 0; i < 4; ++i) { sf::CircleShape bolt(7.f, 12); bolt.setOrigin(7.f, 7.f); bolt.setPosition(card.left + 26.f + (i % 2) * (card.width - 52.f), (i / 2 ? 300.f : 134.f)); bolt.setFillColor(sf::Color(120, 124, 150)); bolt.setOutlineThickness(2.f); bolt.setOutlineColor(Theme::Ink()); win_.draw(bolt); }
    fancyPadlock(win_, lc, 1.25f, age, rattle);
    // the title slams in a little after the card
    float tk = easeOutBack(clamp01((float)((age - 0.25) / 0.4)));
    drawRole(win_, fonts_, TypeRole::Heading, "MISSION " + (d ? d->id : lockedId_) + " IS LOCKED", cx, 336.f + 14.f * (1.f - tk), (unsigned)(34.f * (0.6f + 0.4f * tk)));
    const std::string need = camp[(size_t)here].id;
    List<std::string> lines = wrapText(fonts_.ui(), "Clear mission " + need + " first. Earn at least one star on each mission, in order.", 21, 480.f);
    float fa = clamp01((float)((age - 0.5) / 0.4));
    for (size_t i = 0; i < lines.size(); ++i) drawText(win_, fonts_.ui(), lines[i], cx, 384.f + (float)i * 28.f, 21, withAlpha(Theme::Text(), fa), true);
    // the route strip: the dots appear one after another, Bob's head bobs over the mission he is up to, the clicked mission carries a tiny padlock
    for (int i = 0; i < (int)camp.size(); ++i) {
        float x = cx - 4.5f * 42.f + (float)i * 42.f;
        float dk = easeOutBack(clamp01((float)((age - 0.6 - 0.05 * (double)i) / 0.3)));
        if (dk <= 0.f) continue;
        bool cleared = save_.stars(camp[(size_t)i].id) > 0, cur = i == here, target = camp[(size_t)i].id == lockedId_;
        sf::CircleShape m((cur ? 14.f : 11.f) * dk, 20);
        m.setOrigin(m.getRadius(), m.getRadius());
        m.setPosition(x, 486.f);
        float pulse = cur ? 0.5f + 0.5f * (float)std::sin(age * 4.0) : 0.f;
        m.setFillColor(cleared ? sf::Color(60, 160, 110) : cur ? mixColors(Theme::Gold(), sf::Color(255, 244, 190), pulse) : target ? sf::Color(200, 70, 70) : sf::Color(60, 58, 96));
        m.setOutlineThickness(3.f);
        m.setOutlineColor(target ? sf::Color(255, 140, 130) : Theme::Ink());
        win_.draw(m);
        if (i + 1 < (int)camp.size()) { sf::RectangleShape l(sf::Vector2f(14.f, 3.f)); l.setPosition(x + 14.f, 484.5f); l.setFillColor(sf::Color(110, 108, 150)); win_.draw(l); }
        if (cur) BobArt::head(win_, Pal::Colour(), sf::Vector2f(x, 454.f + 3.f * (float)std::sin(age * 4.0)), 0.13f, BobExpr::Smirk, 1, 0.5f, time_);
        if (target) Ui::padlock(win_, sf::Vector2f(x, 460.f), 0.34f, 0.f, false);
    }
    drawText(win_, fonts_.regular, "Bob is up to " + need + " (gold).   You clicked " + lockedId_ + " (red).", cx, 512.f, 14, withAlpha(Theme::Dim(), fa), true);
    // the buttons rise in, the gold one pulses
    List<Button> bs = buttons();
    for (size_t i = 0; i < bs.size(); ++i) {
        Button b = bs[i];
        b.rect.top += (1.f - easeOutBack(clamp01((float)((age - 0.8 - 0.1 * (double)i) / 0.4)))) * 60.f;
        if (b.highlight) { float pulse = 0.5f + 0.5f * (float)std::sin(age * 3.0); drawGlow(win_, b.rect, 14.f, Theme::Gold(), 0.18f + 0.22f * pulse); }
        Ui::plank(win_, fonts_, b.rect, b.label, b.contains(mouse), b.highlight, 20);
    }
}
