#pragma once
#include <SFML/Graphics.hpp>
#include "../game/Level.h"
#include "Widgets.h"

// ---------------------------------------------------------------------------
// PlayScene: the world behind and around the graph of a mission.  The graph is the MAP of the place: the same ground plane carries the roads, the buildings
// of the vertices and the props around them (trees, cars, containers, hangars, planes ...), all lit from the same side with the same soft shadows, and
// patrollers walk along the real roads.  Drawn in two passes: `backdrop` before the graph (sky, ground, pads under the vertices, props) and `front` after it
// (patrollers, haze).  Everything is placed from the level's own vertex and edge positions, so the picture always fits the graph; it only decorates.
// Open-air diorama in every act except act 3, which is an underground cut-away (roads = dug tunnels, vertices = chambers).  Props are kept sparse on purpose.
// ---------------------------------------------------------------------------
struct PlayScene {
    static void backdrop(sf::RenderTarget& t, const Fonts& fonts, const Level& level, sf::FloatRect area, double time);
    static void front(sf::RenderTarget& t, const Fonts& fonts, const Level& level, sf::FloatRect area, double time);
};
