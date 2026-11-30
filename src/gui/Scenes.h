#pragma once
#include <SFML/Graphics.hpp>

// ---------------------------------------------------------------------------
// Scenery pieces for the full-screen result pages (all drawn from shapes, static functions only).
// ---------------------------------------------------------------------------
struct Scenes {
    // Level cleared: a big stone doorway (lintel, jambs, a warm glow inside) standing on the floor line.
    static void doorway(sf::RenderTarget& t, float cx, float topY, float floorY, double time);
    // Caught: rotating red siren with sweeping beams (drawn first, behind the characters).
    static void siren(sf::RenderTarget& t, sf::Vector2f c, float scale, double time);
    // Caught: a pale spotlight falling on the cell.
    static void spotlight(sf::RenderTarget& t, float cx, float floorY, double time);
    // Caught: the jail cell. back = stone arch and dark interior (draw before the thief); bars = iron bars (draw after him).
    static void cellBack(sf::RenderTarget& t, float cx, float topY, float floorY);
    static void cellBars(sf::RenderTarget& t, float cx, float topY, float floorY);
};
