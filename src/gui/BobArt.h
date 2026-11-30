#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "Widgets.h"

// ---------------------------------------------------------------------------
// BobArt: the detailed story-scene artwork of Deliverable 2: a big expressive Bob (striped beanie with pom-pom, eye mask, smirk), his armchair
// and loot sack, and a TV news presenter.  The small full-body Bob of the game screens lives in Characters; this one is for close-ups.
// Everything is drawn from SFML shapes (smooth outlined curves, cel shading), in greys for the sepia comics (Pal::Ink) or in colour (Pal::Colour).
// Expressions and the palette are int / struct constants (the course forbids enums).
// ---------------------------------------------------------------------------
struct BobExpr {
    static constexpr int Smirk = 0,      // half-closed eyes, one corner of the mouth up (smug)
                         Shocked = 1,    // wide eyes, small pupils, open mouth, a sweat drop
                         Grin = 2,       // eyes open, big smile
                         Worried = 3;    // eyes wide, brows up, wobbly mouth
};

struct Pal {
    sf::Color ink, skin, skinShade, beanie, beanieStripe, rim, mask, shirtA, shirtB, chair, chairShade, sack, sackShade, gold;
    static Pal Ink();       // greys: the sepia comic grading turns them into a printed look
    static Pal Colour();    // the real colours (red beanie, white and black stripes)
    static Pal Outfit(int style);   // Colour() in a shop outfit: 0 classic, 1 crimson, 2 royal, 3 golden
};

struct BobArt {
    // The head, `c` = centre of the face, `s` = scale (1 = about 200 px wide).  facing +1 looks right, -1 left; `look` -1..1 moves the pupils sideways.
    static void head(sf::RenderTarget& t, const Pal& pal, sf::Vector2f c, float s, int expr, int facing, float look, double time);
    // Shoulders, striped shirt and arms; `c` = the middle of the neck.  The right hand (screen side opposite to `facing`) holds a TV remote when `remote`.
    static void torso(sf::RenderTarget& t, const Pal& pal, sf::Vector2f c, float s, int facing, bool remote, double time);
    // A big armchair (back, arms and cushion) whose seat middle is `c`.
    static void armchair(sf::RenderTarget& t, const Pal& pal, sf::Vector2f c, float s);
    // The near armrests and the seat cushion: draw them AFTER Bob so he sits inside the chair.
    static void armchairFront(sf::RenderTarget& t, const Pal& pal, sf::Vector2f c, float s);
    // A bulging loot sack tied at the top, with a dollar sign.
    static void sack(sf::RenderTarget& t, const Pal& pal, const Fonts& fonts, sf::Vector2f c, float s);
    // A TV news presenter (head and shoulders, glasses, tie, paper in his hands); `c` = middle of the chest.
    static void presenter(sf::RenderTarget& t, const Pal& pal, sf::Vector2f c, float s, double time);
    // The full-body Bob for the game screens (map, result pages, shop, credits ...): a walking / idle / cheering / busted figure standing on `feet`, 1 = about
    // 75 px tall.  `pose` is a RobberPose constant (0 idle, 1 walk, 2 cheer, 3 busted), `facing` +1 right / -1 left, `outfit` a shop style (0 classic).
    static void walker(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int pose, int facing, int outfit);
    // A teardrop sweat drop
    static void sweat(sf::RenderTarget& t, const Pal& pal, sf::Vector2f c, float s);
};
