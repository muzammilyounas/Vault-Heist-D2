#pragma once
#include <SFML/Graphics.hpp>
#include <string>

// ---------------------------------------------------------------------------
// Underground-dungeon scenery (hand-drawn cartoon look, thick dark outlines, torch-lit stone).
// Everything is drawn from SFML shapes at run time. Static scenery is baked once into a cached
// sf::RenderTexture (DungeonBackground); torches, portals, lasers and sparkles animate on top.
// No enums and no global state: styles are named int constants.
// ---------------------------------------------------------------------------
struct DungeonStyle {
    static constexpr int Ordinary = 0;   // red-brown brick chamber, crates, vines
    static constexpr int Treasure = 1;   // gold, chests, statues, extra warm light
    static constexpr int Trap = 2;       // darker walls, lasers, spikes, warning signs
    static constexpr int Portal = 3;     // stone-framed purple portal, magical sparks
    static constexpr int Vault = 4;      // reinforced stone, massive chest, many torches
};

struct Dungeon {
    // which style a level uses (act 1..4; level 4.5 is the final vault) and a stable seed per level id
    static int styleForLevel(int act, const std::string& id);
    static unsigned seedFromId(const std::string& id);

    // --- reusable scenery components (draw into any render target) -----------------------------
    static void stoneWall(sf::RenderTarget& t, sf::FloatRect r, unsigned seed, int style);
    static void woodenBeam(sf::RenderTarget& t, sf::FloatRect r, bool vertical, unsigned seed);
    // animated; tint = shop flame colour: 0 classic orange, 1 blue, 2 emerald, 3 violet, 4 rose
    static void torch(sf::RenderTarget& t, sf::Vector2f p, float s, double time, float phase, int tint = 0);
    static void vines(sf::RenderTarget& t, sf::Vector2f top, float length, unsigned seed);
    static void cobweb(sf::RenderTarget& t, sf::Vector2f corner, float dx, float dy);
    static void treasureChest(sf::RenderTarget& t, sf::Vector2f base, float s);
    static void goldPile(sf::RenderTarget& t, sf::Vector2f base, float s, unsigned seed);
    static void statue(sf::RenderTarget& t, sf::Vector2f base, float s);
    // kind: 0 crate, 1 barrel, 2 rubble, 3 hanging chain, 4 rope and hook
    static void prop(sf::RenderTarget& t, sf::Vector2f base, float s, int kind, unsigned seed);
    // kind: 0 wooden door, 1 stone doorway with stairs, 2 iron gate, 3 empty stone portal frame
    static void dungeonDoor(sf::RenderTarget& t, sf::Vector2f base, float s, int kind);
    static void portal(sf::RenderTarget& t, sf::Vector2f centre, float s, double time);          // animated swirl
    // kind: 0 spikes, 1 pressure plate, 2 warning sign, 3 switch box, 4 hazard stripes
    static void trapDecoration(sf::RenderTarget& t, sf::Vector2f base, float s, int kind, unsigned seed);
};

// A whole chamber background for a rectangle of the screen (the tree / heap canvas).
// Rebuilds its cached texture only when the size, style or seed change.
class DungeonBackground {
public:
    void draw(sf::RenderTarget& t, sf::FloatRect r, int style, unsigned seed, double time, int torchTint = 0);

private:
    void build(int w, int h, int style, unsigned seed);
    sf::RenderTexture tex_;
    int w_ = 0, h_ = 0, style_ = -1;
    unsigned seed_ = 0;
};

// One chamber of the cutaway (a rectangle in screen space plus its DungeonStyle).
struct DungeonRoom {
    float x, y, w, h;
    int style;
};

// The whole-screen backdrop of the menu, map and result screens: a cross-section of the dungeon with
// four floors of rooms (brick, treasure, trap, portal, final vault) joined by doors. Static scenery is
// cached in a texture; torches, portals, lasers, cameras, a guard and the thief animate on top.
class DungeonCutaway {
public:
    // outfit / torchTint are the player's equipped shop styles (0 = classic)
    void draw(sf::RenderTarget& t, sf::Vector2f size, double time, int outfit = 0, int torchTint = 0);
    static int rooms(float w, float h, DungeonRoom* out) { return layout(w, h, out); }          // the chambers (for patrollers drawn on top)
    static float floorY(const DungeonRoom& r) { return r.y + r.h - 20.f; }

private:
    static int layout(float w, float h, DungeonRoom* out);   // returns the room count (at most 12)
    void build(int w, int h);
    sf::RenderTexture tex_;
    int w_ = 0, h_ = 0;
};
