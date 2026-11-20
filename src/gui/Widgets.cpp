#include "../core/Algo.h"
#include "../core/Box.h"
#include "Widgets.h"
#include <cmath>
#include "../model/Serializer.h"
#include "Theme.h"

bool Fonts::load(const std::string& dir) {
    return regular.loadFromFile(dir + "/DejaVuSans.ttf") && bold.loadFromFile(dir + "/DejaVuSans-Bold.ttf");
}

sf::String utf8(const std::string& s) { return sf::String::fromUtf8(s.begin(), s.end()); }

float drawText(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
               sf::Color c, bool centered) {
    sf::Text txt(utf8(s), f, size);
    txt.setFillColor(c);
    sf::FloatRect b = txt.getLocalBounds();
    if (centered) txt.setOrigin(b.left + b.width / 2.f, 0.f);
    txt.setPosition(x, y);
    t.draw(txt);
    return b.width;
}

float textWidth(const sf::Font& f, const std::string& s, unsigned size) {
    sf::Text txt(utf8(s), f, size);
    return txt.getLocalBounds().width;
}

List<std::string> wrapText(const sf::Font& f, const std::string& s, unsigned size, float maxWidth) {
    List<std::string> lines;
    std::string line;
    for (const std::string& word : Serializer::split(s)) {
        std::string cand = line.empty() ? word : line + " " + word;
        if (!line.empty() && textWidth(f, cand, size) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = cand;
        }
    }
    if (!line.empty()) lines.push_back(line);
    return lines;
}

float drawWrapped(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
                  sf::Color c, float maxWidth, float lineGap) {
    for (auto& l : wrapText(f, s, size, maxWidth)) {
        drawText(t, f, l, x, y, size, c);
        y += size + lineGap;
    }
    return y;
}

sf::Color withAlpha(sf::Color c, float a01) {
    c.a = (sf::Uint8)(255.f * clamp01(a01) * (c.a / 255.f));
    return c;
}
sf::Color lighten(sf::Color c, float k) {
    k = clamp01(k);
    return sf::Color((sf::Uint8)(c.r + (255 - c.r) * k), (sf::Uint8)(c.g + (255 - c.g) * k),
                     (sf::Uint8)(c.b + (255 - c.b) * k), c.a);
}
sf::Color darken(sf::Color c, float k) {
    k = 1.f - clamp01(k);
    return sf::Color((sf::Uint8)(c.r * k), (sf::Uint8)(c.g * k), (sf::Uint8)(c.b * k), c.a);
}
float clamp01(float t) { return t < 0.f ? 0.f : t > 1.f ? 1.f : t; }
float easeOutBack(float t) {
    t = clamp01(t);
    const float c1 = 1.70158f, c3 = c1 + 1.f;
    float u = t - 1.f;
    return 1.f + c3 * u * u * u + c1 * u * u;
}
float hash01(int i) {
    double v = std::sin(i * 12.9898 + 78.233) * 43758.5453;
    return (float)(v - std::floor(v));
}

void drawRoundRect(sf::RenderTarget& t, sf::FloatRect r, float radius, sf::Color fill, sf::Color edge,
                   float thickness) {
    if (r.width <= 0.f || r.height <= 0.f) return;
    float rad = minOf(radius, minOf(r.width, r.height) / 2.f);
    const int seg = 6;                                  // points per corner
    sf::ConvexShape s(4 * seg);
    const float cx[4] = {r.left + r.width - rad, r.left + r.width - rad, r.left + rad, r.left + rad};
    const float cy[4] = {r.top + rad, r.top + r.height - rad, r.top + r.height - rad, r.top + rad};
    const float start[4] = {-90.f, 0.f, 90.f, 180.f};
    int k = 0;
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i < seg; ++i) {
            float a = (start[c] + 90.f * i / (seg - 1)) * 3.14159265f / 180.f;
            s.setPoint(k++, sf::Vector2f(cx[c] + rad * std::cos(a), cy[c] + rad * std::sin(a)));
        }
    s.setFillColor(fill);
    s.setOutlineColor(edge);
    s.setOutlineThickness(edge.a ? thickness : 0.f);
    t.draw(s);
}

void drawGlow(sf::RenderTarget& t, sf::FloatRect r, float radius, sf::Color c, float strength) {
    strength = clamp01(strength);
    if (strength <= 0.01f) return;
    for (int i = 1; i <= 3; ++i) {
        float g = 2.5f * i;
        sf::FloatRect o(r.left - g, r.top - g, r.width + 2 * g, r.height + 2 * g);
        drawRoundRect(t, o, radius + g, sf::Color::Transparent, withAlpha(c, strength * (0.55f - 0.15f * i)), 2.5f);
    }
}

void drawStar(sf::RenderTarget& t, sf::Vector2f c, float outer, sf::Color fill, float rotation, sf::Color edge,
              float thickness) {
    if (outer <= 0.5f) return;
    // a star is not convex, so draw it as a fan of 5 kites around the centre
    float inner = outer * 0.45f;
    for (int arm = 0; arm < 5; ++arm) {
        sf::ConvexShape kite(4);
        float base = (rotation - 90.f + arm * 72.f) * 3.14159265f / 180.f;
        float half = 36.f * 3.14159265f / 180.f;
        kite.setPoint(0, c);
        kite.setPoint(1, sf::Vector2f(c.x + inner * std::cos(base - half), c.y + inner * std::sin(base - half)));
        kite.setPoint(2, sf::Vector2f(c.x + outer * std::cos(base), c.y + outer * std::sin(base)));
        kite.setPoint(3, sf::Vector2f(c.x + inner * std::cos(base + half), c.y + inner * std::sin(base + half)));
        kite.setFillColor(fill);
        t.draw(kite);
    }
    if (edge.a && thickness > 0.f) {                    // outline as line segments
        sf::Vertex v[11];
        for (int i = 0; i <= 10; ++i) {
            float a = (rotation - 90.f + i * 36.f) * 3.14159265f / 180.f;
            float rr = (i % 2 == 0) ? outer : inner;
            v[i] = sf::Vertex(sf::Vector2f(c.x + rr * std::cos(a), c.y + rr * std::sin(a)), edge);
        }
        t.draw(v, 11, sf::LineStrip);
    }
}

void drawPanel(sf::RenderTarget& t, sf::FloatRect r, sf::Color fill, sf::Color edge) {
    float rad = 8.f;
    if (r.height > 14.f) {                              // soft drop shadow
        sf::FloatRect sh(r.left + 2.f, r.top + 4.f, r.width, r.height);
        drawRoundRect(t, sh, rad, sf::Color(0, 0, 0, (sf::Uint8)(fill.a * 0.35f)), sf::Color::Transparent);
    }
    drawRoundRect(t, r, rad, fill, edge, 1.5f);
    if (r.height > 24.f) {                              // faint top sheen
        sf::FloatRect top(r.left + 3.f, r.top + 2.f, r.width - 6.f, minOf(18.f, r.height * 0.3f));
        drawRoundRect(t, top, rad - 2.f, sf::Color(255, 255, 255, 10), sf::Color::Transparent);
    }
}

void Button::draw(sf::RenderTarget& t, const Fonts& f, sf::Vector2f mouse) const {
    bool hot = enabled && contains(mouse);
    bool down = hot && sf::Mouse::isButtonPressed(sf::Mouse::Left);
    sf::Color fill = !enabled ? sf::Color(38, 38, 46) : highlight ? (hot ? sf::Color(140, 108, 40) : sf::Color(112, 86, 34))
                                                    : hot ? sf::Color(70, 70, 98) : sf::Color(50, 53, 74);
    sf::FloatRect r = rect;
    if (down) { r.top += 1.5f; }                        // tiny press-in
    if (hot || highlight) drawGlow(t, r, 7.f, Theme::Gold(), hot ? 0.9f : 0.45f);
    // shadow, body, lighter top half (bevel), rim
    if (!down) drawRoundRect(t, sf::FloatRect(r.left + 1.f, r.top + 3.f, r.width, r.height), 7.f, sf::Color(0, 0, 0, 90),
                             sf::Color::Transparent);
    drawRoundRect(t, r, 7.f, fill, sf::Color::Transparent);
    drawRoundRect(t, sf::FloatRect(r.left + 2.f, r.top + 2.f, r.width - 4.f, r.height * 0.45f), 5.f,
                  sf::Color(255, 255, 255, enabled ? 18 : 6), sf::Color::Transparent);
    drawRoundRect(t, r, 7.f, sf::Color::Transparent, hot || highlight ? Theme::Gold() : Theme::PanelEdge(), 1.5f);
    std::string s = key.empty() ? label : label + " [" + key + "]";
    unsigned size = r.height >= 40 ? 18 : 15;
    float ty = r.top + (r.height - size) / 2.f - 2.f;
    if (enabled) drawText(t, f.regular, s, r.left + r.width / 2.f + 1.f, ty + 1.f, size, sf::Color(0, 0, 0, 120), true);
    drawText(t, f.regular, s, r.left + r.width / 2.f, ty, size,
             !enabled ? Theme::Dim() : highlight ? sf::Color(255, 240, 200) : Theme::Text(), true);
}

float layoutButtons(List<Button>& b, float x, float y, float width, float h, float gap, const sf::Font* font,
                    unsigned size) {
    float cx = x, cy = y;
    for (auto& btn : b) {
        std::string s = btn.key.empty() ? btn.label : btn.label + " [" + btn.key + "]";
        float w = font ? textWidth(*font, s, size) + 24.f : 120.f;
        if (w < 44.f) w = 44.f;          // narrow buttons such as "<" and ">"
        if (cx > x && cx + w > x + width) { cx = x; cy += h + gap; }
        btn.rect = sf::FloatRect(cx, cy, w, h);
        cx += w + gap;
    }
    return b.empty() ? y : cy + h;
}

void Slider::draw(sf::RenderTarget& t, const Fonts& f, const std::string& valueText) const {
    drawText(t, f.regular, label + " " + valueText, rect.left, rect.top - 18.f, 13, Theme::Dim());
    drawRoundRect(t, sf::FloatRect(rect.left, rect.top + rect.height / 2.f - 3.f, rect.width, 6.f), 3.f,
                  sf::Color(60, 60, 82), sf::Color::Transparent);
    drawRoundRect(t, sf::FloatRect(rect.left, rect.top + rect.height / 2.f - 3.f, rect.width * value, 6.f), 3.f,
                  Theme::Gold(), sf::Color::Transparent);
    sf::CircleShape knob(8.f);
    knob.setOrigin(8.f, 8.f);
    knob.setPosition(rect.left + rect.width * value, rect.top + rect.height / 2.f);
    knob.setFillColor(Theme::Text());
    knob.setOutlineThickness(2.f);
    knob.setOutlineColor(Theme::Gold());
    t.draw(knob);
}

bool Slider::press(sf::Vector2f p) {
    sf::FloatRect grab(rect.left - 8.f, rect.top - 4.f, rect.width + 16.f, rect.height + 8.f);
    if (!grab.contains(p)) return false;
    dragging = true;
    drag(p);
    return true;
}

void Slider::drag(sf::Vector2f p) {
    if (!dragging) return;
    float v = (p.x - rect.left) / rect.width;
    value = v < 0 ? 0 : v > 1 ? 1 : v;
}

void TextBox::draw(sf::RenderTarget& t, const Fonts& f) const {
    drawPanel(t, rect, sf::Color(24, 26, 38), focused ? Theme::Gold() : Theme::PanelEdge());
    bool empty = text.empty();
    std::string s = empty ? placeholder : text;
    if (focused) s = text + "|";
    drawText(t, f.regular, s, rect.left + 8.f, rect.top + (rect.height - 16.f) / 2.f - 2.f, 16,
             empty && !focused ? Theme::Dim() : Theme::Text());
}

void TextBox::typeChar(unsigned u) {
    if (u == 8) {
        if (!text.empty()) text.pop_back();
        return;
    }
    if (text.size() >= maxLen) return;
    if ((u >= '0' && u <= '9') || u == '-' || u == ' ' || u == ',' || (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') ||
        u == '_')
        text += (char)u;
}

List<int> TextBox::ints() const {
    List<int> v;
    std::string cur;
    auto flush = [&]() {
        if (!cur.empty() && cur != "-") {
            long long x = std::stoll(cur);              // at most 10 chars: cannot overflow
            if (x > 1000000000LL) x = 1000000000LL;
            if (x < -1000000000LL) x = -1000000000LL;
            v.push_back((int)x);
        }
        cur.clear();
    };
    for (char c : text) {
        if ((c >= '0' && c <= '9') || (c == '-' && cur.empty())) {
            cur += c;
            if (cur.size() > 9) flush();
        } else flush();
    }
    flush();
    return v;
}
