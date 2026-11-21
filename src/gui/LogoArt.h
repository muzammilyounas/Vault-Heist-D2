#pragma once
#include <SFML/Graphics.hpp>
#include "TitleLogo.h"
#include "Widgets.h"

// ---------------------------------------------------------------------------
// The game logo artwork: a burglar peeking over gold "VAULT" lettering, red "HEIST" below it, both arched, in front of a brown steel
// vault door with a diamond, coins and gold bars. Everything is drawn from SFML shapes (no image files). `draw` places the artwork
// so that its middle is at `centre` on screen, uniformly scaled (1 = the 900 px wide master size).
// ---------------------------------------------------------------------------
class LogoArt {
public:
    void draw(sf::RenderTarget& t, const Fonts& fonts, sf::Vector2f centre, float scale, double time);
private:
    TitleLogo vault_, heist_;
};
