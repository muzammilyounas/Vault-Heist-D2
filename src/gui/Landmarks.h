#pragma once
#include <SFML/Graphics.hpp>
#include "Widgets.h"

// ---------------------------------------------------------------------------
// Landmarks: the five illustrated buildings of the campaign (1 national bank, 2 police station, 3 bridge and tunnel, 4 building site with a tower crane,
// 5 airfield with control tower and plane).  Drawn from SFML shapes with shading (gradients, brick, columns, lit windows, glows), in a night palette; the
// campaign map grades them with the ink shader.  (cx, gy) = middle of the foot of the building; each one is about 300 px wide and 280 px high at scale 1.
// ---------------------------------------------------------------------------
struct Landmarks {
    static void draw(sf::RenderTarget& t, const Fonts& fonts, int act, float cx, float gy);
};
