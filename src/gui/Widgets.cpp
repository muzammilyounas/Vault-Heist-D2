#include "../core/Algo.h"
#include "../core/Box.h"
#include "Widgets.h"
#include <cmath>
#include "Theme.h"

bool Fonts::load(const std::string& dir) {
    if (!(regular.loadFromFile(dir + "/DejaVuSans.ttf") && symbols.loadFromFile(dir + "/DejaVuSans-Bold.ttf"))) return false;
    type.load(dir, symbols);       // display fonts are optional: any missing one falls back to DejaVu Bold
    return true;
}

void drawRole(sf::RenderTarget& t, const Fonts& f, int role, const std::string& s, float x, float y, unsigned size, bool centered,
              sf::Color fill, int strength) {
    TypeStyle st = Typography::style(role, strength);
    if (fill.a > 0) st.fill = fill;
    Typography::draw(t, f.type.font(role), s, sf::Vector2f(x, y), size, st, centered);
}

float roleWidth(const Fonts& f, int role, const std::string& s, unsigned size) {
    return Typography::width(f.type.font(role), s, size, Typography::style(role).spacing);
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

// split on spaces, tabs and newlines (hand-written tokenizer)
static List<std::string> splitWords(const std::string& s) {
    List<std::string> out;
    std::string cur;
    for (char c : s) {
        if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
            if (!cur.empty()) { out.push_back(cur); cur.clear(); }
        } else cur += c;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}

List<std::string> wrapText(const sf::Font& f, const std::string& s, unsigned size, float maxWidth) {
    List<std::string> lines;
    std::string line;
    for (const std::string& word : splitWords(s)) {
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
    // cartoon panel: hard offset shadow, flat fill, thick ink outline
    float rad = 10.f;
    bool thin = r.height <= 14.f;
    if (!thin)
        drawRoundRect(t, sf::FloatRect(r.left + 4.f, r.top + 5.f, r.width, r.height), rad, sf::Color(0, 0, 0, (sf::Uint8)(fill.a * 0.55f)),
                      sf::Color::Transparent);
    drawRoundRect(t, r, rad, fill, edge, thin ? 2.f : 3.f);
    if (r.height > 24.f)                                // light rim along the top edge
        drawRoundRect(t, sf::FloatRect(r.left + 5.f, r.top + 4.f, r.width - 10.f, 4.f), 2.f, sf::Color(255, 255, 255, 22),
                      sf::Color::Transparent);
}

void Button::draw(sf::RenderTarget& t, const Fonts& f, sf::Vector2f mouse) const {
    bool hot = enabled && contains(mouse);
    bool down = hot && sf::Mouse::isButtonPressed(sf::Mouse::Left);
    // pill buttons: jungle green by default, sunny yellow on hover, robber-red for the main action
    sf::Color fill = !enabled ? sf::Color(84, 82, 112) : highlight ? (hot ? sf::Color(255, 120, 104) : Theme::Red())
                                                    : hot ? Theme::Gold() : sf::Color(78, 160, 84);
    sf::Color ink = Theme::Ink();
    float rad = minOf(rect.height / 2.f, 16.f);
    float lift = down ? 3.f : 0.f;
    sf::FloatRect r(rect.left, rect.top + lift, rect.width, rect.height);
    drawRoundRect(t, sf::FloatRect(rect.left, rect.top + 4.f, rect.width, rect.height), rad, ink, sf::Color::Transparent);  // hard shadow
    drawRoundRect(t, r, rad, fill, ink, 3.f);
    drawRoundRect(t, sf::FloatRect(r.left + rad * 0.6f, r.top + 4.f, r.width - rad * 1.2f, r.height * 0.22f), r.height * 0.11f,
                  sf::Color(255, 255, 255, enabled ? 60 : 15), sf::Color::Transparent);   // shine
    std::string s = key.empty() ? label : label + " [" + key + "]";
    unsigned size = rect.height >= 40 ? 20 : (rect.height < 30 ? 14 : 16);     // compact toolbar buttons use smaller labels
    TypeStyle st = Typography::style(TypeRole::Button, 1);
    if (!enabled) { st.fill = Theme::Dim(); st.extrudeRatio = 0.f; st.shadow.a = 0; }
    else if (hot && !highlight) {                                              // dark lettering on the golden hover colour
        st.fill = sf::Color(74, 42, 16);
        st.outline = sf::Color(255, 236, 160);
        st.extrudeRatio = 0.f;
        st.shadow.a = 0;
    }
    Typography::draw(t, f.ui(), s, sf::Vector2f(r.left + r.width / 2.f, r.top + r.height / 2.f - (float)size * 0.66f), size, st, true);
}

float layoutButtons(List<Button>& b, float x, float y, float width, float h, float gap, const sf::Font* font,
                    unsigned size) {
    float cx = x, cy = y;
    for (auto& btn : b) {
        std::string s = btn.key.empty() ? btn.label : btn.label + " [" + btn.key + "]";
        float w = font ? textWidth(*font, s, size) * 1.12f + 30.f : 120.f;   // labels are drawn bold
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
                  sf::Color(30, 28, 68), Theme::Ink(), 2.f);
    drawRoundRect(t, sf::FloatRect(rect.left, rect.top + rect.height / 2.f - 3.f, rect.width * value, 6.f), 3.f,
                  Theme::Gold(), sf::Color::Transparent);
    sf::CircleShape knob(8.f);
    knob.setOrigin(8.f, 8.f);
    knob.setPosition(rect.left + rect.width * value, rect.top + rect.height / 2.f);
    knob.setFillColor(Theme::Text());
    knob.setFillColor(Theme::Gold());
    knob.setOutlineThickness(3.f);
    knob.setOutlineColor(Theme::Ink());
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

std::string ellipsize(const sf::Font& f, const std::string& s, unsigned size, float maxW) {
    if (textWidth(f, s, size) <= maxW) return s;
    std::string cut = s;
    while (!cut.empty() && textWidth(f, cut + "...", size) > maxW) cut.pop_back();
    return cut + "...";
}

static sf::Vector2f clearCentre(const sf::FloatRect& r) { return sf::Vector2f(r.left + r.width - 18.f, r.top + r.height / 2.f); }

bool TextBox::clearHit(sf::Vector2f p) const {
    if (text.empty()) return false;
    sf::Vector2f c = clearCentre(rect), d(p.x - c.x, p.y - c.y);
    return d.x * d.x + d.y * d.y <= 13.f * 13.f;
}

void TextBox::draw(sf::RenderTarget& t, const Fonts& f, double time) const {
    // dark inset field with a gold frame (and a soft pulsing glow) while it is the active input
    if (focused) drawGlow(t, rect, 10.f, Theme::Gold(), 0.30f + 0.12f * (float)std::sin(time * 4.0));
    drawRoundRect(t, rect, 10.f, sf::Color(20, 18, 48, 250), focused ? Theme::Gold() : Theme::PanelEdge(), 3.f);
    sf::RectangleShape shade(sf::Vector2f(rect.width - 10.f, 2.f));              // light edge along the top of the inset
    shade.setPosition(rect.left + 5.f, rect.top + 4.f);
    shade.setFillColor(sf::Color(0, 0, 0, 90));
    t.draw(shade);
    const unsigned size = 22;
    float pad = 12.f, avail = rect.width - 2.f * pad - (text.empty() ? 0.f : 26.f);
    float ty = rect.top + (rect.height - (float)size) / 2.f - 4.f;
    if (text.empty()) {
        drawText(t, f.regular, ellipsize(f.regular, placeholder, 15, rect.width - 2.f * pad - 14.f), rect.left + pad + 12.f, rect.top + (rect.height - 15.f) / 2.f - 2.f, 15, sf::Color(160, 138, 124));
    } else {
        std::string shown = text;                                                // long input scrolls: the end stays visible
        while (shown.size() > 1 && textWidth(f.hud(), shown, size) > avail) shown.erase(0, 1);
        drawText(t, f.hud(), shown, rect.left + pad, ty, size, Theme::Text());
        if (focused && (int)(time * 2.0) % 2 == 0) {
            sf::RectangleShape caret(sf::Vector2f(2.f, (float)size));
            caret.setPosition(rect.left + pad + textWidth(f.hud(), shown, size) + 2.f, ty + 3.f);
            caret.setFillColor(Theme::Gold());
            t.draw(caret);
        }
        sf::Vector2f c = clearCentre(rect);                                      // round "x" button that empties the box
        sf::CircleShape bt(10.f, 20);
        bt.setOrigin(10.f, 10.f);
        bt.setPosition(c);
        bt.setFillColor(sf::Color(84, 80, 128));
        bt.setOutlineThickness(2.f);
        bt.setOutlineColor(Theme::Ink());
        t.draw(bt);
        for (int k = -1; k <= 1; k += 2) {
            sf::RectangleShape bar(sf::Vector2f(11.f, 2.4f));
            bar.setOrigin(5.5f, 1.2f);
            bar.setPosition(c);
            bar.setRotation(45.f * (float)k);
            bar.setFillColor(Theme::Text());
            t.draw(bar);
        }
    }
    if (text.empty() && focused && (int)(time * 2.0) % 2 == 0) {                 // caret in front of the placeholder
        sf::RectangleShape caret(sf::Vector2f(2.f, (float)size - 4.f));
        caret.setPosition(rect.left + pad, ty + 5.f);
        caret.setFillColor(Theme::Gold());
        t.draw(caret);
    }
}

void TextBox::typeChar(unsigned u) {
    if (u == 8) {
        if (!text.empty()) text.pop_back();
        return;
    }
    if (text.size() >= maxLen) return;
    bool letter = (u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || u == '_';
    if ((u >= '0' && u <= '9') || u == '-' || u == ' ' || u == ',' || (letter && !numbersOnly))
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

std::string speedLabel(double speed) {
    int hundredths = (int)(speed * 100.0 + 0.5);
    int frac = hundredths % 100;
    return "x" + std::to_string(hundredths / 100) + "." + (frac < 10 ? "0" : "") + std::to_string(frac);
}
