#include "MapTiles.h"
#include <cmath>
#include "../core/Algo.h"
#include "Cartoon.h"
#include "Characters.h"
#include "Dungeon.h"
#include "Theme.h"
#include "UiKit.h"
#include "Widgets.h"

namespace {

sf::Color C(float r, float g, float b, float a = 255.f) {
    auto cl = [](float v) { return (sf::Uint8)(v < 0.f ? 0.f : v > 255.f ? 255.f : v); };
    return sf::Color(cl(r), cl(g), cl(b), cl(a));
}

// fragment shader as a function result (no global data): luminance grey, slightly dimmed
const char* grayFragment() {
    return "uniform sampler2D texture;"
           "void main() {"
           "  vec4 c = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;"
           "  float g = dot(c.rgb, vec3(0.299, 0.587, 0.114));"
           "  gl_FragColor = vec4(vec3(g * 0.9), c.a);"
           "}";
}

void rectFill(sf::RenderTarget& t, float x, float y, float w, float h, sf::Color fill, sf::Color edge = sf::Color::Transparent, float th = 0.f) {
    sf::RectangleShape s(sf::Vector2f(w, h));
    s.setPosition(x, y);
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? th : 0.f);
    s.setOutlineColor(edge);
    t.draw(s);
}

void glow(sf::RenderTarget& t, sf::Vector2f c, float r, sf::Color col) {
    for (int k = 3; k >= 1; --k) {
        sf::CircleShape s(r * k / 3.f, 36);
        s.setOrigin(r * k / 3.f, r * k / 3.f);
        s.setPosition(c);
        s.setFillColor(sf::Color(col.r, col.g, col.b, (sf::Uint8)(col.a * (4 - k) / 3.f)));
        t.draw(s);
    }
}

} // namespace

LevelTiles::LevelTiles() {
    grayOk_ = sf::Shader::isAvailable() && gray_.loadFromMemory(grayFragment(), sf::Shader::Fragment);
    if (grayOk_) gray_.setUniform("texture", sf::Shader::CurrentTexture);
}

const sf::Texture* LevelTiles::ensure(const std::string& id, int act, int w, int h) {
    if (w < 8 || h < 8) return nullptr;
    std::string key = id + "|" + std::to_string(w) + "x" + std::to_string(h);
    for (auto& e : entries_)
        if (e->key == key) return &e->tex.getTexture();
    Box<Entry> e = makeBox<Entry>();
    e->key = key;
    if (!e->tex.create((unsigned)w, (unsigned)h)) return nullptr;
    e->tex.clear(sf::Color::Black);
    paint(e->tex, w, h, id, act);
    e->tex.display();
    entries_.push_back(mv(e));
    return &entries_.back()->tex.getTexture();
}

// The picture of one level: the act's wall and floor, a torch or camera, and the act's characters and loot.
void LevelTiles::paint(sf::RenderTarget& rt, int iw, int ih, const std::string& id, int act) {
    const float w = (float)iw, h = (float)ih;
    unsigned seed = Dungeon::seedFromId(id);
    int style = Dungeon::styleForLevel(act, id);
    int variant = (int)(seed % 3u);
    bool flip = (seed / 7u) % 2u == 1u;                       // mirror the composition on some levels
    auto X = [&](float f) { return flip ? w * (1.f - f) : w * f; };
    int dir = flip ? -1 : 1;
    float s = h / 100.f;                                      // overall scale of the tile's contents
    float fy = h - 20.f;                                      // floor line
    Dungeon::stoneWall(rt, sf::FloatRect(0, 0, w, h), seed, style);
    // warm light pool and a plank floor
    glow(rt, sf::Vector2f(X(0.5f), h * 0.45f), w * 0.5f, C(255, 190, 90, 70));
    rectFill(rt, 0, fy, w, h - fy, C(142, 100, 66), Theme::Ink(), 2.f);
    for (float px = 10.f; px < w; px += 34.f) rectFill(rt, px, fy + 3.f, 2.f, h - fy - 4.f, C(96, 64, 40));
    rectFill(rt, 0, fy - 1.f, w, 3.f, C(255, 220, 160, 90));
    if (id == "4.5") {                                         // the final vault: a huge chest and an angry guard
        Dungeon::treasureChest(rt, sf::Vector2f(X(0.72f), fy), 1.15f * s);
        Dungeon::goldPile(rt, sf::Vector2f(X(0.50f), fy), 1.0f * s, seed);
        Characters::guard(rt, sf::Vector2f(X(0.24f), fy + 3.f), 0.82f * s, 0.7, GuardPose::Angry, dir);
        Dungeon::torch(rt, sf::Vector2f(X(0.46f), h * 0.36f), 0.7f * s, 0.4, 0.f);
    } else if (act == 1) {                                     // blueprint wing: crates, a torch and the thief
        Dungeon::prop(rt, sf::Vector2f(X(0.14f), fy), 0.95f * s, variant == 1 ? 1 : 0, seed);
        if (variant == 2) Dungeon::prop(rt, sf::Vector2f(X(0.14f) + dir * 34.f * s, fy), 0.9f * s, 2, seed);
        Dungeon::torch(rt, sf::Vector2f(X(0.40f), h * 0.36f), 0.7f * s, 0.4, 1.f);
        Characters::robber(rt, sf::Vector2f(X(0.66f), fy + 3.f), 0.82f * s, 0.8, RobberPose::Idle, -dir, 0);
        Dungeon::vines(rt, sf::Vector2f(X(0.86f), 4.f), h * 0.45f, seed);
    } else if (act == 2) {                                     // sorted wing: treasure
        Dungeon::treasureChest(rt, sf::Vector2f(X(0.76f), fy), 0.95f * s);
        Dungeon::goldPile(rt, sf::Vector2f(X(0.54f), fy), 0.9f * s, seed);
        Dungeon::statue(rt, sf::Vector2f(X(0.12f), fy), 0.7f * s);
        Characters::robber(rt, sf::Vector2f(X(0.34f), fy + 3.f), 0.82f * s, 1.1, RobberPose::Idle, dir, 0);
        Dungeon::torch(rt, sf::Vector2f(X(0.5f), h * 0.3f), 0.6f * s, 0.7, 2.f);
    } else if (act == 3) {                                     // architect's wing: cameras, lasers and a guard
        Cartoon::securityCamera(rt, sf::Vector2f(X(0.5f), 6.f), 90.f + 32.f * dir, 0.f, 0.0, 0.f, 0.9f * s, C(255, 70, 70, 80));
        float ly = fy - 26.f * s;
        rectFill(rt, w * 0.05f, ly - 3.f, w * 0.9f, 6.f, C(255, 60, 60, 46));
        rectFill(rt, w * 0.05f, ly - 0.8f, w * 0.9f, 1.6f, C(255, 150, 150));
        Characters::guard(rt, sf::Vector2f(X(0.78f), fy + 3.f), 0.78f * s, 0.9, GuardPose::Stand, -dir);
        Characters::robber(rt, sf::Vector2f(X(0.26f), fy + 3.f), 0.78f * s, 0.4, RobberPose::Idle, dir, 0);
        Dungeon::trapDecoration(rt, sf::Vector2f(X(0.5f), fy), 0.8f * s, variant == 0 ? 2 : variant == 1 ? 1 : 0, seed);
    } else {                                                   // heap fortress: portals and magic
        Dungeon::dungeonDoor(rt, sf::Vector2f(X(0.74f), fy), 0.95f * s, 3);
        Dungeon::portal(rt, sf::Vector2f(X(0.74f), fy - 44.f * 0.95f * s), 0.95f * s, 0.9);
        Characters::robber(rt, sf::Vector2f(X(0.34f), fy + 3.f), 0.82f * s, 0.3, RobberPose::Idle, dir, 0);
        Ui::gemAltar(rt, sf::Vector2f(X(0.52f), fy + 1.f), 0.34f * s, 0.6);
        Dungeon::torch(rt, sf::Vector2f(X(0.12f), h * 0.36f), 0.6f * s, 0.2, 3.f);
    }
    // soft vignette so the picture sits inside its frame
    {
        sf::Color d(8, 3, 4, 130), z(8, 3, 4, 0);
        float e = minOf(46.f, w * 0.14f);
        sf::Vertex v[24];
        int n = 0;
        auto strip = [&](sf::Vector2f a0, sf::Vector2f a1, sf::Vector2f b0, sf::Vector2f b1) {
            v[n++] = sf::Vertex(a0, d); v[n++] = sf::Vertex(a1, d); v[n++] = sf::Vertex(b0, z);
            v[n++] = sf::Vertex(a1, d); v[n++] = sf::Vertex(b1, z); v[n++] = sf::Vertex(b0, z);
        };
        strip(sf::Vector2f(0, 0), sf::Vector2f(0, h), sf::Vector2f(e, 0), sf::Vector2f(e, h));
        strip(sf::Vector2f(w, 0), sf::Vector2f(w, h), sf::Vector2f(w - e, 0), sf::Vector2f(w - e, h));
        strip(sf::Vector2f(0, 0), sf::Vector2f(w, 0), sf::Vector2f(0, e * 0.7f), sf::Vector2f(w, e * 0.7f));
        rt.draw(v, (std::size_t)n, sf::Triangles);
    }
}

void LevelTiles::draw(sf::RenderTarget& t, sf::FloatRect dest, int texW, int texH, const std::string& id, int act, bool locked) {
    const sf::Texture* tex = ensure(id, act, texW, texH);
    if (!tex) return;
    sf::Sprite sp(*tex);
    sp.setPosition(dest.left, dest.top);
    sp.setScale(dest.width / (float)texW, dest.height / (float)texH);
    sf::RenderStates st;
    if (locked && grayOk_) st.shader = &gray_;
    t.draw(sp, st);
    if (locked) {                                              // dull veil (also the fallback when shaders are unavailable)
        sf::RectangleShape veil(sf::Vector2f(dest.width, dest.height));
        veil.setPosition(dest.left, dest.top);
        veil.setFillColor(grayOk_ ? sf::Color(20, 20, 26, 70) : sf::Color(90, 90, 98, 170));
        t.draw(veil);
    }
}
