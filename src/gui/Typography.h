#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/Box.h"
#include "../core/List.h"

// ---------------------------------------------------------------------------
// Typography: bundled fonts (loaded once) and a layered "dimensional" text renderer.
//
// Every string is built from stacked sf::Text layers: a soft drop shadow, a column of extrusion copies, the outlined face,
// and a thin lighter rim along the top edges. SFML text cannot take a gradient fill, so big headings (logo, victory) are
// painted once into a cached texture and multiplied by a vertical gradient; small text never needs it.
// Fonts and roles are int constants (the course forbids enums). Strength: 0 flat, 1 subtle (default), 2 strong.
// ---------------------------------------------------------------------------
struct TypeFont {                      // the bundled font candidates
    static constexpr int BungeeShade = 0, Bungee = 1, BowlbyOneSC = 2, ChangaOne = 3, LilitaOne = 4, TitanOne = 5,
                         BarlowCondensed = 6, Count = 7;
};

struct TypeRole {                      // what a piece of text is for
    static constexpr int Logo = 0, Heading = 1, Button = 2, Hud = 3, Victory = 4, Count = 5;
};

// All sizes are ratios of the font size, so one style looks the same at 20 px and at 80 px.
struct TypeStyle {
    sf::Color fill = sf::Color(250, 206, 72);
    sf::Color rim = sf::Color(255, 240, 176);        // thin highlight along the top edges
    sf::Color outline = sf::Color(44, 26, 16);       // dark brown
    sf::Color extrude = sf::Color(122, 58, 26);      // the side of the letters
    sf::Color shadow = sf::Color(0, 0, 0, 90);
    float outlineRatio = 0.075f;
    float extrudeRatio = 0.06f;
    float shadowRatio = 0.06f;
    float rimRatio = 0.03f;
    float spacing = 1.f;                             // letter spacing factor (1 = the font's own)
    bool gradient = false;                           // cached gradient fill (only for big headings)
    sf::Color gradTop = sf::Color(255, 244, 196), gradMid = sf::Color(252, 212, 90), gradBot = sf::Color(238, 156, 52);
};

class Typography {
public:
    Typography();
    // Loads every bundled font once. `assetDir` holds fonts/*.ttf; `fallback` is used for any font that fails to load.
    bool load(const std::string& assetDir, const sf::Font& fallback);

    const sf::Font& candidate(int fontIndex) const;      // a bundled font by TypeFont constant (fallback if missing)
    bool candidateLoaded(int fontIndex) const { return ok_[fontIndex]; }
    static const char* candidateName(int fontIndex);
    // The recommended font of a role, and its style at a strength.
    const sf::Font& font(int role) const { return candidate(roleFont(role)); }
    static int roleFont(int role);
    static TypeStyle style(int role, int strength = 1);

    static float width(const sf::Font& f, const std::string& s, unsigned size, float spacing = 1.f);
    // Layered text. `pos` is the left edge, or the centre when `centered`; y is the top of the line (like drawText).
    static void draw(sf::RenderTarget& t, const sf::Font& f, const std::string& s, sf::Vector2f pos, unsigned size, const TypeStyle& st,
                     bool centered = true);
    // Same look with the cached gradient fill (use for logos and big headings). Centre is the middle of the text.
    void drawGradient(sf::RenderTarget& t, const sf::Font& f, const std::string& s, sf::Vector2f center, unsigned size, const TypeStyle& st,
                      float scale = 1.f) const;

private:
    struct Cached {
        std::string key;
        sf::RenderTexture tex;
    };
    sf::Font fonts_[TypeFont::Count];
    bool ok_[TypeFont::Count];
    sf::Font fallback_;
    mutable List<Box<Cached>> cache_;      // a cache: drawing stays logically const
    const sf::Texture* gradientTexture(const sf::Font& f, const std::string& s, unsigned size, const TypeStyle& st) const;
};
