#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// Small immediate-style widgets shared by all screens.
// ---------------------------------------------------------------------------
struct Fonts {
    sf::Font regular, bold;
    bool load(const std::string& assetDir);
};

sf::String utf8(const std::string& s);

// Draw text; returns its width.
float drawText(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
               sf::Color c, bool centered = false);
float textWidth(const sf::Font& f, const std::string& s, unsigned size);
// Word-wrap into lines no wider than maxWidth.
std::vector<std::string> wrapText(const sf::Font& f, const std::string& s, unsigned size, float maxWidth);
// Draws wrapped text, returns the y after the last line.
float drawWrapped(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
                  sf::Color c, float maxWidth, float lineGap = 4.f);
void drawPanel(sf::RenderTarget& t, sf::FloatRect r, sf::Color fill, sf::Color edge);

struct Button {
    sf::FloatRect rect;
    std::string label;
    std::string id;          // action id (defaults to label)
    bool enabled = true;
    bool highlight = false;
    std::string key;         // keyboard shortcut shown on the button (optional)

    bool contains(sf::Vector2f p) const { return rect.contains(p); }
    void draw(sf::RenderTarget& t, const Fonts& f, sf::Vector2f mouse) const;
};

// Lays buttons out left-to-right, wrapping inside width. Returns the bottom y.
float layoutButtons(std::vector<Button>& b, float x, float y, float width, float h = 34.f, float gap = 8.f,
                    const sf::Font* font = nullptr, unsigned size = 15);

struct Slider {
    sf::FloatRect rect;
    float value = 0.5f;      // 0..1
    bool dragging = false;
    std::string label;
    void draw(sf::RenderTarget& t, const Fonts& f, const std::string& valueText) const;
    bool press(sf::Vector2f p);        // true if it grabbed the mouse
    void drag(sf::Vector2f p);
    void release() { dragging = false; }
};

// Single-line text box (digits, minus sign, spaces, letters).
struct TextBox {
    sf::FloatRect rect;
    std::string text;
    bool focused = false;
    std::string placeholder;
    size_t maxLen = 40;
    void draw(sf::RenderTarget& t, const Fonts& f) const;
    void typeChar(unsigned unicode);   // handles backspace (8)
    std::vector<int> ints() const;     // all integers in the text
};
