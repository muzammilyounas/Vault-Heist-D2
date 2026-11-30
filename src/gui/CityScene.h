#pragma once
#include <SFML/Graphics.hpp>
#include "Widgets.h"

// ---------------------------------------------------------------------------
// CityScene: the backdrop of every screen.  After the vault job Bob is on the road through the city; each act is one stretch of
// his escape:  1 leaving the vault district at night, 2 chased past a police car, 3 under the bridge / tunnel, 4 across the building
// site, 5 the airfield runway at dawn.  Drawn from SFML shapes only.  act 0 = the title screen (quiet downtown street).
// ---------------------------------------------------------------------------
struct CityScene {
    // `pose` is a RobberPose constant; `bobX` in 0..1 is where Bob stands across the screen (walks when pose is Walk).
    static void draw(sf::RenderTarget& t, sf::Vector2f size, int act, double time, int pose, float bobX, bool showBob = true);
    static std::string storyLine(int act);       // one sentence of the story for the act
};
