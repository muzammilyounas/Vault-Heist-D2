#include "../core/Algo.h"
#include "../core/Box.h"
#include "Widgets.h"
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

void drawPanel(sf::RenderTarget& t, sf::FloatRect r, sf::Color fill, sf::Color edge) {
    sf::RectangleShape rs(sf::Vector2f(r.width, r.height));
    rs.setPosition(r.left, r.top);
    rs.setFillColor(fill);
    rs.setOutlineColor(edge);
    rs.setOutlineThickness(1.5f);
    t.draw(rs);
}

void Button::draw(sf::RenderTarget& t, const Fonts& f, sf::Vector2f mouse) const {
    bool hot = enabled && contains(mouse);
    sf::Color fill = !enabled ? sf::Color(40, 40, 48) : highlight ? sf::Color(110, 86, 36)
                                                    : hot ? sf::Color(72, 70, 96) : sf::Color(52, 54, 74);
    drawPanel(t, rect, fill, hot || highlight ? Theme::Gold() : Theme::PanelEdge());
    std::string s = key.empty() ? label : label + " [" + key + "]";
    unsigned size = rect.height >= 40 ? 18 : 15;
    drawText(t, f.regular, s, rect.left + rect.width / 2.f, rect.top + (rect.height - size) / 2.f - 2.f, size,
             enabled ? Theme::Text() : Theme::Dim(), true);
}

float layoutButtons(List<Button>& b, float x, float y, float width, float h, float gap, const sf::Font* font,
                    unsigned size) {
    float cx = x, cy = y;
    for (auto& btn : b) {
        std::string s = btn.key.empty() ? btn.label : btn.label + " [" + btn.key + "]";
        float w = font ? textWidth(*font, s, size) + 24.f : 120.f;
        if (w < 70.f) w = 70.f;
        if (cx > x && cx + w > x + width) { cx = x; cy += h + gap; }
        btn.rect = sf::FloatRect(cx, cy, w, h);
        cx += w + gap;
    }
    return b.empty() ? y : cy + h;
}

void Slider::draw(sf::RenderTarget& t, const Fonts& f, const std::string& valueText) const {
    drawText(t, f.regular, label + " " + valueText, rect.left, rect.top - 18.f, 13, Theme::Dim());
    sf::RectangleShape bar(sf::Vector2f(rect.width, 6.f));
    bar.setPosition(rect.left, rect.top + rect.height / 2.f - 3.f);
    bar.setFillColor(sf::Color(70, 70, 90));
    t.draw(bar);
    sf::RectangleShape fillBar(sf::Vector2f(rect.width * value, 6.f));
    fillBar.setPosition(rect.left, rect.top + rect.height / 2.f - 3.f);
    fillBar.setFillColor(Theme::Gold());
    t.draw(fillBar);
    sf::CircleShape knob(8.f);
    knob.setOrigin(8.f, 8.f);
    knob.setPosition(rect.left + rect.width * value, rect.top + rect.height / 2.f);
    knob.setFillColor(Theme::Text());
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
