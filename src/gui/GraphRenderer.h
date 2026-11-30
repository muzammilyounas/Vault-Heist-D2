#pragma once
#include <SFML/Graphics.hpp>
#include "../game/Level.h"
#include "Widgets.h"

// ---------------------------------------------------------------------------
// GraphRenderer (Section 4.8): draws a level's graph at its FIXED coordinates (1000 x 600 logical units, scaled uniformly into the
// canvas rectangle; no zoom or pan).  Colour code of Section 6.3 plus a second cue for every state: a glyph chip, and line style
// Edges are drawn as ROADS (asphalt, centre line, weight on a road sign) and vertices as landmark BUILDINGS; the second cue per state:
// accepted = green glow + solid line, rejected = broken road + roadblock cones, frontier / selected = double line + inner outline,
// visited = footprints, current = pulsing halo.  Directed edges get arrowheads; parallel / antiparallel edges are drawn side by side.
// ---------------------------------------------------------------------------
struct GraphRenderer {
    static constexpr float kRadius = 22.f;

    static sf::Vector2f vertexPos(const Graph& g, int v, sf::FloatRect area);
    // both ends of an edge on screen (already shifted sideways when several edges join the same two vertices)
    static void edgeEnds(const Graph& g, int e, sf::FloatRect area, sf::Vector2f& a, sf::Vector2f& b);
    static int hitVertex(const Graph& g, sf::FloatRect area, sf::Vector2f p);    // -1 if none
    static int hitEdge(const Graph& g, sf::FloatRect area, sf::Vector2f p);      // -1 if none
    static void draw(sf::RenderTarget& t, const Fonts& f, const Level& level, sf::FloatRect area, sf::Vector2f mouse, double time);
    // small legend: colour + glyph + word for every mark
    static void drawLegend(sf::RenderTarget& t, const Fonts& f, float x, float y);
};
