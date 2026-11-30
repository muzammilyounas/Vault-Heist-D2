#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Widgets.h"
#include "CityScene.h"

// ---------------------------------------------------------------------------
// ComicArt: the picture of every comic panel, drawn from SFML shapes in greys (a ComicPlayer then grades it to a sepia comic look, like the
// intro of Deliverable 1).  `r` is the panel rectangle (0,0,w,h) on the render target, `p` the seconds since the panel appeared, `time` the
// global animation clock.  Nothing here changes game state: it only draws.
// ---------------------------------------------------------------------------
struct ComicTiles {                    // the CC0 Kenney textures of D1 (all optional: a missing file just leaves that texture empty)
    sf::Texture brick, stone, planks;
    void load(const std::string& assetDir);
};

struct ComicArt {
    static constexpr int kIntroPanels = 5;
    // the five pictures of the intro: Bob watching the news, Vex on TV, the lockdown map on TV, Bob peeking through the blinds, Bob with his map
    // the picture of an act cutscene (act 1..5), `p` = seconds since the cutscene began (the scene runs on while the captions change)
    static void act(int act, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts);
    // the three pictures of the flashback (the heist of Deliverable 1): the vault and its tree of rooms, the balanced trees and sorted loot, the silent alarm
    static void flashback(int panel, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour = false);
    // the five pictures of the finale: the plane takes off, Bob waves from the door, the sorted loot, the architect draws a new city, THE END?
    static void finale(int panel, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour = false);
    // Inspector Vex, full body (feet at `feet`, scale 1 = about 190 px tall); p = seconds (the stride), angry = furious face
    static void vex(sf::RenderTarget& t, sf::Vector2f feet, float scale, float p, bool angry);
    static void intro(int panel, sf::RenderTarget& t, sf::FloatRect r, float p, double time, const ComicTiles& tiles, const Fonts& fonts, bool colour = false);   // colour: Bob and the people in real colour (the "spot colour" grade)
};
