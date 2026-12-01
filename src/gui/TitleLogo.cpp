#include "TitleLogo.h"
#include <cmath>
#include "../core/Algo.h"
#include "Theme.h"
#include "Widgets.h"

namespace {

// shader source returned by a function (no global data): adds a moving diagonal band, only on the bright gold pixels
const char* shineFragment() {
    return "uniform sampler2D texture;"
           "uniform float t;"
           "void main() {"
           "  vec2 uv = gl_TexCoord[0].xy;"
           "  vec4 c = texture2D(texture, uv) * gl_Color;"
           "  float gold = smoothstep(0.55, 0.72, dot(c.rgb, vec3(0.30, 0.59, 0.11))) * c.a;"
           "  float band = smoothstep(0.075, 0.0, abs(uv.x + uv.y * 0.35 - t));"
           "  c.rgb += vec3(0.5, 0.45, 0.3) * band * gold;"
           "  gl_FragColor = c;"
           "}";
}

sf::Color mixColor(sf::Color a, sf::Color b, float k) {
    return sf::Color((sf::Uint8)(a.r + (b.r - a.r) * k), (sf::Uint8)(a.g + (b.g - a.g) * k), (sf::Uint8)(a.b + (b.b - a.b) * k));
}

} // namespace

TitleLogo::TitleLogo() { shineOk_ = sf::Shader::isAvailable() && shine_.loadFromMemory(shineFragment(), sf::Shader::Fragment); }

// Arch helpers: t runs -1 (first letter) .. +1 (last letter). Height is a parabola (0 at the ends, -archH at the centre, y grows
// downward); the rotation is the tangent angle of that parabola, so the left half leans left and the right half leans right.
static float archT(const List<float>& cx, int i, float shift) {
    float half = shift > 1.f ? shift : 1.f;
    return (cx[(size_t)i] - shift) / half;
}
static float archY(const List<float>& cx, int i, float shift, float archH) {
    float t = archT(cx, i, shift);
    return archH * t * t - archH;
}
static float archRot(const List<float>& cx, int i, float shift, float archH) {
    float t = archT(cx, i, shift);
    float half = shift > 1.f ? shift : 1.f;
    float slope = 2.f * archH * t / half;                       // dy/dx of the arch
    return (float)(std::atan(slope) * 180.0 / 3.14159265358979);
}

const sf::Texture* TitleLogo::ensure(const sf::Font& font, const std::string& text, unsigned size, float arch, int scheme) {
    std::string key = std::to_string((unsigned long long)(size_t)&font) + "|" + text + "|" + std::to_string(size) + "|" + std::to_string((int)(arch * 100.f)) + "|" + std::to_string(scheme);
    for (auto& e : cache_)
        if (e->key == key) return &e->tex.getTexture();
    if (cache_.size() > 8) cache_.erase(cache_.begin());

    const float ow = 0.095f * (float)size;                       // thick outline
    const int ex = (int)(0.125f * (float)size);                  // deep extrusion
    const float rim = 0.035f * (float)size;
    // 1. layout: advances tightened to 86 % so neighbours overlap, plus kerning
    int n = (int)text.size();
    List<float> cx;                                              // letter centres
    float x = 0.f, prevAdv = 0.f;
    unsigned prev = 0;
    for (int i = 0; i < n; ++i) {
        unsigned ch = (unsigned char)text[(size_t)i];
        float adv = font.getGlyph(ch, size, false).advance;
        float overlap = ch == ' ' ? 0.55f : 0.86f;
        x += (i == 0 ? 0.f : prevAdv * 0.5f + adv * 0.5f * overlap + font.getKerning(prev, ch, size) * 0.5f);
        cx.push_back(x);
        prev = ch;
        prevAdv = adv;
        (void)prevAdv;
    }
    sf::Text ref("H", font, size);
    sf::FloatRect hb = ref.getLocalBounds();
    float total = (n > 0 ? cx[(size_t)(n - 1)] : 0.f) + (float)size * 0.9f;
    float M = ow + 14.f;
    // upward convex arch: far-left / far-right letters sit lowest, the centre letter highest (parabola), and every letter is tilted
    // along the curve's tangent (outer letters lean outward). Letters are placed one by one; the word itself is never rotated.
    const float archH = arch * (float)size;
    unsigned W = (unsigned)(total + 2.f * M + 24.f), H = (unsigned)(hb.height + 2.f * M + (float)ex + archH + 18.f);
    Box<Entry> e = makeBox<Entry>();
    e->key = key;
    if (!e->tex.create(W, H)) return nullptr;
    e->tex.clear(sf::Color::Transparent);
    sf::Color ink = Theme::Ink();
    float mid = (float)W / 2.f, baseY = M + 6.f + archH + hb.height / 2.f;
    float shift = n > 0 ? cx[(size_t)(n - 1)] / 2.f : 0.f;
    // 2. paint order: outer letters first, the middle ones last so they overlap their neighbours
    List<int> order;
    for (int i = 0; i < n; ++i) order.push_back(i);
    for (int a = 0; a < n; ++a)
        for (int b = a + 1; b < n; ++b)
            if (std::fabs((float)order[(size_t)b] - (float)(n - 1) / 2.f) > std::fabs((float)order[(size_t)a] - (float)(n - 1) / 2.f)) {
                int tmp = order[(size_t)a]; order[(size_t)a] = order[(size_t)b]; order[(size_t)b] = tmp;
            }
    for (int oi = 0; oi < n; ++oi) {
        int i = order[(size_t)oi];
        char chs[2] = {text[(size_t)i], 0};
        if (chs[0] == ' ') continue;
        sf::Text txt(std::string(chs), font, size);
        sf::FloatRect b = txt.getLocalBounds();
        txt.setOrigin(b.left + b.width / 2.f, b.top + b.height / 2.f);
        float rot = archRot(cx, i, shift, archH);
        float bob = archY(cx, i, shift, archH);
        float sc = 1.f + 0.03f * (float)std::sin(i * 1.7);
        txt.setRotation(rot);
        txt.setScale(sc, sc);
        txt.setOutlineThickness(ow);
        float px = mid + (cx[(size_t)i] - shift), py = baseY + bob;
        // soft shadow under the whole letter
        txt.setFillColor(sf::Color(0, 0, 0, 90));
        txt.setOutlineColor(sf::Color(0, 0, 0, 90));
        txt.setPosition(px + 4.f, py + (float)ex + 5.f);
        e->tex.draw(txt);
        // extrusion: a column of copies, each with the dark outline, shading from deep red to warm brown
        for (int d = ex; d >= 1; --d) {
            sf::Color e0(150, 40, 26), e1(84, 16, 14);                       // the colour of the extrusion follows the scheme
            if (scheme == 1) { e0 = sf::Color(150, 28, 24); e1 = sf::Color(80, 12, 14); }
            else if (scheme == 2) { e0 = sf::Color(30, 70, 150); e1 = sf::Color(14, 26, 80); }
            else if (scheme == 3) { e0 = sf::Color(84, 50, 150); e1 = sf::Color(36, 20, 80); }
            txt.setFillColor(mixColor(e0, e1, (float)d / (float)ex));
            txt.setOutlineColor(ink);
            txt.setPosition(px, py + (float)d);
            e->tex.draw(txt);
        }
        // face with the thick outline, then a thin lighter rim along the top edges
        txt.setFillColor(sf::Color(255, 248, 204));
        txt.setOutlineColor(ink);
        txt.setPosition(px, py);
        e->tex.draw(txt);
        txt.setOutlineThickness(0.f);
        txt.setFillColor(sf::Color(255, 255, 238));
        txt.setPosition(px, py - rim);
        e->tex.draw(txt);
        txt.setFillColor(sf::Color(255, 248, 204));
        txt.setPosition(px, py);
        e->tex.draw(txt);
    }
    // 3. gradient across each letter's face height (multiply RGB, alpha untouched): white, warm gold, orange.
    // Done per letter (split halfway between neighbours) so the colours follow the arch.
    sf::BlendMode multiplyRgb(sf::BlendMode::DstColor, sf::BlendMode::Zero, sf::BlendMode::Add, sf::BlendMode::Zero, sf::BlendMode::One, sf::BlendMode::Add);
    sf::Color white(255, 255, 255), c1(255, 226, 110), c2(255, 150, 40);
    if (scheme == 1) { white = sf::Color(255, 200, 180); c1 = sf::Color(255, 112, 92); c2 = sf::Color(214, 44, 38); }   // red scheme (HEIST)
    else if (scheme == 2) { white = sf::Color(238, 246, 255); c1 = sf::Color(150, 210, 255); c2 = sf::Color(70, 130, 235); }   // ice blue
    else if (scheme == 3) { white = sf::Color(248, 238, 255); c1 = sf::Color(208, 172, 255); c2 = sf::Color(140, 96, 230); }   // violet
    float Hf = (float)H;
    for (int i = 0; i < n; ++i) {
        float px = mid + (cx[(size_t)i] - shift);
        float xl = i == 0 ? 0.f : mid + ((cx[(size_t)(i - 1)] + cx[(size_t)i]) / 2.f - shift);
        float xr = i == n - 1 ? (float)W : mid + ((cx[(size_t)i] + cx[(size_t)(i + 1)]) / 2.f - shift);
        (void)px;
        float y0 = M + 6.f + archH + archY(cx, i, shift, archH), y1 = y0 + hb.height * 0.5f, y2 = y0 + hb.height;
        sf::Vertex v[24] = {
            sf::Vertex(sf::Vector2f(xl, 0), white), sf::Vertex(sf::Vector2f(xr, 0), white), sf::Vertex(sf::Vector2f(xl, y0), white),
            sf::Vertex(sf::Vector2f(xr, 0), white), sf::Vertex(sf::Vector2f(xr, y0), white), sf::Vertex(sf::Vector2f(xl, y0), white),
            sf::Vertex(sf::Vector2f(xl, y0), white), sf::Vertex(sf::Vector2f(xr, y0), white), sf::Vertex(sf::Vector2f(xl, y1), c1),
            sf::Vertex(sf::Vector2f(xr, y0), white), sf::Vertex(sf::Vector2f(xr, y1), c1), sf::Vertex(sf::Vector2f(xl, y1), c1),
            sf::Vertex(sf::Vector2f(xl, y1), c1), sf::Vertex(sf::Vector2f(xr, y1), c1), sf::Vertex(sf::Vector2f(xl, y2), c2),
            sf::Vertex(sf::Vector2f(xr, y1), c1), sf::Vertex(sf::Vector2f(xr, y2), c2), sf::Vertex(sf::Vector2f(xl, y2), c2),
            sf::Vertex(sf::Vector2f(xl, y2), c2), sf::Vertex(sf::Vector2f(xr, y2), c2), sf::Vertex(sf::Vector2f(xl, Hf), c2),
            sf::Vertex(sf::Vector2f(xr, y2), c2), sf::Vertex(sf::Vector2f(xr, Hf), c2), sf::Vertex(sf::Vector2f(xl, Hf), c2)};
        e->tex.draw(v, 24, sf::Triangles, sf::RenderStates(multiplyRgb));
    }
    e->tex.display();
    cache_.push_back(mv(e));
    return &cache_.back()->tex.getTexture();
}

void TitleLogo::draw(sf::RenderTarget& t, const sf::Font& font, const std::string& text, sf::Vector2f c, unsigned size, double time, float arch, int scheme) {
    const sf::Texture* tex = ensure(font, text, size, arch, scheme);
    if (!tex) return;
    sf::Vector2u ts = tex->getSize();
    float bob = 2.5f * (float)std::sin(time * 1.8);
    sf::Sprite sp(*tex);
    sp.setPosition(c.x - (float)ts.x / 2.f, c.y - (float)ts.y / 2.f + bob);
    sf::RenderStates st;
    if (shineOk_) {
        float ph = (float)std::fmod(time / 3.8, 1.0) * 1.9f - 0.45f;      // sweeps across, then rests off the right edge
        shine_.setUniform("texture", sf::Shader::CurrentTexture);
        shine_.setUniform("t", ph);
        st.shader = &shine_;
    }
    t.draw(sp, st);
}
