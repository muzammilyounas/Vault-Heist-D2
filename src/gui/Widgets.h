#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <SFML/Graphics.hpp>
#include <string>
#include "Typography.h"

// ---------------------------------------------------------------------------
// Small immediate-style widgets shared by all screens.
// ---------------------------------------------------------------------------
struct Fonts {
    sf::Font regular;          // DejaVu Sans: body text, tooltips, paragraphs
    sf::Font symbols;          // DejaVu Sans Bold: bold text that needs symbols (check marks, stars, arrows)
    Typography type;           // the bundled display fonts (loaded once) and the layered text renderer
    // the type system: one font per role (see assets/fonts/README.md)
    const sf::Font& ui() const { return type.font(TypeRole::Button); }         // Lilita One: buttons, labels, plaques
    const sf::Font& heading() const { return type.font(TypeRole::Heading); }   // Changa One: screen, act and level titles
    const sf::Font& hud() const { return type.font(TypeRole::Hud); }           // Barlow Condensed ExtraBold: numbers, counters
    const sf::Font& victory() const { return type.font(TypeRole::Victory); }   // Titan One: celebrations, achievements
    const sf::Font& logo() const { return type.font(TypeRole::Logo); }         // Bowlby One SC: the game logo
    bool load(const std::string& assetDir);
};

sf::String utf8(const std::string& s);

// Display text in a typography role (TypeRole::Heading / Button / Hud / Victory): layered with a subtle extrusion, outline and top
// rim. (x, y) is the left or centre and the top of the line, like drawText. Use `fill` to recolour (keeps the outline).
void drawRole(sf::RenderTarget& t, const Fonts& f, int role, const std::string& s, float x, float y, unsigned size, bool centered = true,
              sf::Color fill = sf::Color(0, 0, 0, 0), int strength = 1);
float roleWidth(const Fonts& f, int role, const std::string& s, unsigned size);

// Draw text; returns its width.
float drawText(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
               sf::Color c, bool centered = false);
float textWidth(const sf::Font& f, const std::string& s, unsigned size);
// Word-wrap into lines no wider than maxWidth.
List<std::string> wrapText(const sf::Font& f, const std::string& s, unsigned size, float maxWidth);
// Draws wrapped text, returns the y after the last line.
float drawWrapped(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
                  sf::Color c, float maxWidth, float lineGap = 4.f);
// Rounded, shadowed panel (the radius shrinks automatically for thin bars).
void drawPanel(sf::RenderTarget& t, sf::FloatRect r, sf::Color fill, sf::Color edge);
// Rounded rectangle without shadow.
void drawRoundRect(sf::RenderTarget& t, sf::FloatRect r, float radius, sf::Color fill, sf::Color edge,
                   float thickness = 1.5f);
// Soft halo around a rectangle (a few widening translucent outlines); strength 0..1.
void drawGlow(sf::RenderTarget& t, sf::FloatRect r, float radius, sf::Color c, float strength);
// Five-pointed star centred at c; rotation in degrees.
void drawStar(sf::RenderTarget& t, sf::Vector2f c, float outer, sf::Color fill, float rotation = 0.f,
              sf::Color edge = sf::Color::Transparent, float thickness = 0.f);
// Colour helpers
// text shortened with "..." so that it is never wider than maxW pixels
std::string ellipsize(const sf::Font& f, const std::string& s, unsigned size, float maxW);
sf::Color withAlpha(sf::Color c, float a01);
sf::Color lighten(sf::Color c, float amount01);   // mix towards white
sf::Color darken(sf::Color c, float amount01);    // mix towards black
// Easing used by the cosmetic animations (t in 0..1)
float easeOutBack(float t);
float clamp01(float t);
// Deterministic pseudo-random value in 0..1 for index i (sparkle positions etc.)
float hash01(int i);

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
float layoutButtons(List<Button>& b, float x, float y, float width, float h = 34.f, float gap = 8.f,
                    const sf::Font* font = nullptr, unsigned size = 15);

// "x1.25"-style label for the animation speed (integer arithmetic: no printf family needed)
std::string speedLabel(double speed);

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
    bool numbersOnly = false;      // accept only digits, '-', ',' and spaces (letters stay free for hotkeys such as F = Fit)
    // `time` drives the blinking caret and the glow of a focused box. A small round "x" appears on the right while there is text.
    void draw(sf::RenderTarget& t, const Fonts& f, double time = 0.0) const;
    bool clearHit(sf::Vector2f p) const;           // the little "x" was clicked (empties the box)
    void typeChar(unsigned unicode);   // handles backspace (8)
    List<int> ints() const;     // all integers in the text
};
