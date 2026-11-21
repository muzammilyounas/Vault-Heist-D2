#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/Box.h"
#include "../core/List.h"

// ---------------------------------------------------------------------------
// Level-select tiles: every level gets a small vivid scene (its act's wall, floor, props and characters), painted once into a
// cached texture. Locked levels are drawn through a greyscale shader, so a locked tile is the same picture drained of colour.
// ---------------------------------------------------------------------------
class LevelTiles {
public:
    LevelTiles();
    // Draws the tile of level `id` into `dest`. `texW` x `texH` is the pixel size the picture is painted at (use the
    // un-hovered tile size so hover growth never repaints it).
    void draw(sf::RenderTarget& t, sf::FloatRect dest, int texW, int texH, const std::string& id, int act, bool locked);

private:
    struct Entry {
        std::string key;
        sf::RenderTexture tex;
    };
    const sf::Texture* ensure(const std::string& id, int act, int w, int h);
    static void paint(sf::RenderTarget& rt, int w, int h, const std::string& id, int act);
    List<Box<Entry>> entries_;
    sf::Shader gray_;
    bool grayOk_ = false;
};
