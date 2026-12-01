#include "Typography.h"
#include <cmath>
#include "../core/Algo.h"
#include "Widgets.h"

namespace {

sf::Color mixColor(sf::Color a, sf::Color b, float k) {
    return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * k), (sf::Uint8)(a.g + (b.g - a.g) * k), (sf::Uint8)(a.b + (b.b - a.b) * k),
                     (sf::Uint8)(a.a + (b.a - a.a) * k));
}

const char* fontFile(int i) {
    switch (i) {
        case TypeFont::BungeeShade: return "BungeeShade-Regular.ttf";
        case TypeFont::Bungee: return "Bungee-Regular.ttf";
        case TypeFont::BowlbyOneSC: return "BowlbyOneSC-Regular.ttf";
        case TypeFont::ChangaOne: return "ChangaOne-Regular.ttf";
        case TypeFont::LilitaOne: return "LilitaOne-Regular.ttf";
        case TypeFont::TitanOne: return "TitanOne-Regular.ttf";
        default: return "BarlowCondensed-ExtraBold.ttf";
    }
}

} // namespace

Typography::Typography() {
    for (int i = 0; i < TypeFont::Count; ++i) ok_[i] = false;
}

bool Typography::load(const std::string& assetDir, const sf::Font& fallback) {
    fallback_ = fallback;
    bool all = true;
    for (int i = 0; i < TypeFont::Count; ++i) {
        ok_[i] = fonts_[i].loadFromFile(assetDir + "/fonts/" + fontFile(i));
        all = all && ok_[i];
    }
    return all;
}

const sf::Font& Typography::candidate(int i) const {
    if (i < 0 || i >= TypeFont::Count || !ok_[i]) return fallback_;
    return fonts_[i];
}

const char* Typography::candidateName(int i) {
    switch (i) {
        case TypeFont::BungeeShade: return "Bungee Shade";
        case TypeFont::Bungee: return "Bungee";
        case TypeFont::BowlbyOneSC: return "Bowlby One SC";
        case TypeFont::ChangaOne: return "Changa One";
        case TypeFont::LilitaOne: return "Lilita One";
        case TypeFont::TitanOne: return "Titan One";
        default: return "Barlow Condensed ExtraBold";
    }
}

int Typography::roleFont(int role) {
    switch (role) {
        case TypeRole::Logo: return TypeFont::BowlbyOneSC;
        case TypeRole::Heading: return TypeFont::ChangaOne;
        case TypeRole::Button: return TypeFont::LilitaOne;
        case TypeRole::Hud: return TypeFont::BarlowCondensed;
        default: return TypeFont::TitanOne;
    }
}

// Warm golds on a deep indigo outline (the D2 look); strength scales the depth effects, not the colours.
TypeStyle Typography::style(int role, int strength) {
    TypeStyle s;
    if (role == TypeRole::Button) {                                 // cream lettering for the green pill buttons
        s.fill = sf::Color(255, 246, 222);
        s.rim = sf::Color(255, 255, 240);
        s.extrude = sf::Color(28, 22, 66);
        s.outlineRatio = 0.09f;
        s.extrudeRatio = 0.045f;
        s.rimRatio = 0.0f;
    } else if (role == TypeRole::Hud) {                             // readable counters: thin outline, no extrusion
        s.fill = sf::Color(255, 238, 170);
        s.rim = sf::Color(255, 250, 214);
        s.extrude = sf::Color(28, 22, 66);
        s.outlineRatio = 0.1f;
        s.extrudeRatio = 0.0f;
        s.shadowRatio = 0.045f;
        s.rimRatio = 0.0f;
    } else if (role == TypeRole::Heading) {                          // act and level titles: warm gold
        s.fill = sf::Color(248, 204, 76);
        s.rim = sf::Color(255, 236, 160);
        s.extrude = sf::Color(46, 30, 92);
        s.outlineRatio = 0.085f;
        s.extrudeRatio = 0.05f;
    } else if (role == TypeRole::Victory) {                          // celebrations: a little brighter
        s.fill = sf::Color(255, 214, 80);
        s.gradient = true;
        s.gradTop = sf::Color(255, 248, 206);
        s.gradMid = sf::Color(255, 218, 94);
        s.gradBot = sf::Color(244, 160, 56);
        s.extrude = sf::Color(52, 30, 96);
        s.outlineRatio = 0.075f;
        s.extrudeRatio = 0.07f;
        s.shadowRatio = 0.07f;
    } else {                                                         // logo
        s.fill = sf::Color(252, 210, 78);
        s.gradient = true;
        s.extrude = sf::Color(46, 28, 90);
        s.outlineRatio = 0.075f;
        s.extrudeRatio = 0.075f;
        s.shadowRatio = 0.08f;
        s.rimRatio = 0.03f;
    }
    if (strength <= 0) {                                             // flat: just the outline and a faint shadow
        s.extrudeRatio = 0.f;
        s.rimRatio = 0.f;
        s.shadowRatio *= 0.5f;
        s.gradient = false;
    } else if (strength >= 2) {                                      // strong: deeper extrusion, thicker outline, gradient on big text
        s.extrudeRatio *= 1.9f;
        s.outlineRatio *= 1.25f;
        s.rimRatio *= 1.6f;
        s.shadowRatio *= 1.4f;
        if (role == TypeRole::Logo || role == TypeRole::Victory || role == TypeRole::Heading) s.gradient = true;
    }
    return s;
}

float Typography::width(const sf::Font& f, const std::string& s, unsigned size, float spacing) {
    sf::Text txt(utf8(s), f, size);
    txt.setLetterSpacing(spacing);
    return txt.getLocalBounds().width;
}

void Typography::draw(sf::RenderTarget& t, const sf::Font& f, const std::string& s, sf::Vector2f pos, unsigned size, const TypeStyle& st,
                      bool centered) {
    sf::Text txt(utf8(s), f, size);
    txt.setLetterSpacing(st.spacing);
    sf::FloatRect b = txt.getLocalBounds();
    float ox = centered ? pos.x - (b.left + b.width / 2.f) : pos.x - b.left;
    float oy = pos.y;
    float ow = maxOf(1.5f, st.outlineRatio * (float)size);
    int ex = (int)std::floor(st.extrudeRatio * (float)size + 0.5f);
    float sd = st.shadowRatio * (float)size, rim = st.rimRatio * (float)size;
    txt.setOutlineThickness(ow);
    // 1. soft drop shadow (the silhouette, offset down and a little to the right)
    if (st.shadow.a > 0) {
        txt.setFillColor(st.shadow);
        txt.setOutlineColor(st.shadow);
        txt.setPosition(ox + sd * 0.6f, oy + (float)ex + sd);
        t.draw(txt);
    }
    // 2. extrusion: copies stepping down, each with the dark outline so the side keeps a clean edge
    for (int d = ex; d >= 1; --d) {
        txt.setFillColor(mixColor(st.extrude, mixColor(st.extrude, st.outline, 0.45f), (float)d / (float)ex));
        txt.setOutlineColor(st.outline);
        txt.setPosition(ox, oy + (float)d);
        t.draw(txt);
    }
    // 3. the outlined face
    txt.setFillColor(st.fill);
    txt.setOutlineColor(st.outline);
    txt.setPosition(ox, oy);
    t.draw(txt);
    // 4. rim highlight: a lighter copy nudged up (outline-free), then the face again on top, leaving only the top-edge sliver
    if (rim >= 0.6f) {
        txt.setOutlineThickness(0.f);
        txt.setFillColor(st.rim);
        txt.setPosition(ox, oy - rim);
        t.draw(txt);
        txt.setFillColor(st.fill);
        txt.setPosition(ox, oy);
        t.draw(txt);
    }
}

const sf::Texture* Typography::gradientTexture(const sf::Font& f, const std::string& s, unsigned size, const TypeStyle& st) const {
    std::string key = std::to_string((unsigned long long)(size_t)&f) + "|" + s + "|" + std::to_string(size) + "|" +
                      std::to_string((int)(st.extrudeRatio * 1000)) + std::to_string((int)(st.outlineRatio * 1000)) +
                      std::to_string(st.gradTop.r) + std::to_string(st.gradBot.g) + std::to_string(st.fill.r);
    for (auto& e : cache_)
        if (e->key == key) return &e->tex.getTexture();
    if (cache_.size() > 24) cache_.erase(cache_.begin());              // bound the memory: dynamic headings come and go
    sf::Text probe(utf8(s), f, size);
    probe.setLetterSpacing(st.spacing);
    sf::FloatRect b = probe.getLocalBounds();
    float ow = maxOf(1.5f, st.outlineRatio * (float)size);
    int ex = (int)std::floor(st.extrudeRatio * (float)size + 0.5f);
    float sd = st.shadowRatio * (float)size;
    float M = ow + sd + 10.f;
    unsigned w = (unsigned)(b.width + 2.f * M), h = (unsigned)(b.height + 2.f * M + (float)ex + sd);
    Box<Cached> c = makeBox<Cached>();
    c->key = key;
    if (!c->tex.create(w, h)) return nullptr;
    c->tex.clear(sf::Color::Transparent);
    // paint the layered text without the face colour first (shadow, extrusion, outline), then the face in cream and multiply
    TypeStyle flat = st;
    flat.fill = sf::Color(255, 255, 255);
    flat.rim = sf::Color(255, 255, 255);
    flat.rimRatio = 0.f;
    draw(c->tex, f, s, sf::Vector2f(M + b.width / 2.f, M - b.top), size, flat, true);   // glyph box starts at (M, M)
    // multiply gradient (RGB only, alpha untouched): top cream, middle gold, bottom orange across the face height
    float y0 = M, y1 = M + b.height * 0.5f, y2 = M + b.height, W = (float)w, H = (float)h;
    sf::Color c0 = st.gradTop, c1 = st.gradMid, c2 = st.gradBot;
    sf::Color white(255, 255, 255);
    sf::Vertex v[24] = {
        sf::Vertex(sf::Vector2f(0, 0), white), sf::Vertex(sf::Vector2f(W, 0), white), sf::Vertex(sf::Vector2f(0, y0), c0),
        sf::Vertex(sf::Vector2f(W, 0), white), sf::Vertex(sf::Vector2f(W, y0), c0), sf::Vertex(sf::Vector2f(0, y0), c0),
        sf::Vertex(sf::Vector2f(0, y0), c0), sf::Vertex(sf::Vector2f(W, y0), c0), sf::Vertex(sf::Vector2f(0, y1), c1),
        sf::Vertex(sf::Vector2f(W, y0), c0), sf::Vertex(sf::Vector2f(W, y1), c1), sf::Vertex(sf::Vector2f(0, y1), c1),
        sf::Vertex(sf::Vector2f(0, y1), c1), sf::Vertex(sf::Vector2f(W, y1), c1), sf::Vertex(sf::Vector2f(0, y2), c2),
        sf::Vertex(sf::Vector2f(W, y1), c1), sf::Vertex(sf::Vector2f(W, y2), c2), sf::Vertex(sf::Vector2f(0, y2), c2),
        sf::Vertex(sf::Vector2f(0, y2), c2), sf::Vertex(sf::Vector2f(W, y2), c2), sf::Vertex(sf::Vector2f(0, H), c2),
        sf::Vertex(sf::Vector2f(W, y2), c2), sf::Vertex(sf::Vector2f(W, H), c2), sf::Vertex(sf::Vector2f(0, H), c2)};
    sf::BlendMode multiplyRgb(sf::BlendMode::DstColor, sf::BlendMode::Zero, sf::BlendMode::Add, sf::BlendMode::Zero, sf::BlendMode::One,
                              sf::BlendMode::Add);
    c->tex.draw(v, 24, sf::Triangles, sf::RenderStates(multiplyRgb));
    // (the multiply also warms the dark extrusion and outline slightly, which suits the palette)
    c->tex.display();
    cache_.push_back(mv(c));
    return &cache_.back()->tex.getTexture();
}

void Typography::drawGradient(sf::RenderTarget& t, const sf::Font& f, const std::string& s, sf::Vector2f center, unsigned size,
                              const TypeStyle& st, float scale) const {
    const sf::Texture* tex = gradientTexture(f, s, size, st);
    if (!tex) { draw(t, f, s, sf::Vector2f(center.x, center.y - (float)size * 0.62f), size, st, true); return; }
    sf::Vector2u ts = tex->getSize();
    sf::Sprite sp(*tex);
    sp.setOrigin((float)ts.x / 2.f, (float)ts.y / 2.f);
    sp.setScale(scale, scale);
    sp.setPosition(center.x, center.y);
    t.draw(sp);
}
