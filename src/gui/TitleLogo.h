#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/Box.h"
#include "../core/List.h"

// ---------------------------------------------------------------------------
// The game logo: chunky, overlapping 3D letters. Every letter has its own deep extrusion and thick outline; neighbours overlap so the
// outlines cut into each other, letters are slightly tilted and bobbed, and the middle ones sit on top. The picture is painted once
// (cached per font and text), multiplied by a cream-to-orange gradient, and drawn with a shader that sweeps a shine across the gold.
// ---------------------------------------------------------------------------
class TitleLogo {
public:
    TitleLogo();
    // `c` is the centre of the lettering; `size` the font size in pixels; `arch` = height of the arch as a fraction of the size.
    void draw(sf::RenderTarget& t, const sf::Font& font, const std::string& text, sf::Vector2f c, unsigned size, double time, float arch = 0.24f, int scheme = 0);   // scheme 0 = gold, 1 = red, 2 = ice blue, 3 = violet

private:
    struct Entry {
        std::string key;
        sf::RenderTexture tex;
    };
    const sf::Texture* ensure(const sf::Font& font, const std::string& text, unsigned size, float arch, int scheme);
    List<Box<Entry>> cache_;
    sf::Shader shine_;
    bool shineOk_ = false;
};
