#pragma once
#include <SFML/Graphics.hpp>

// ---------------------------------------------------------------------------
// Full-body cartoon characters, drawn from SFML shapes at run time (no image files). Original designs: a masked burglar
// with a striped beanie and a loot sack, and a night-watch guard. Poses are int constants (the course forbids enums).
// `feet` is the point on the ground between the feet; `scale` 1 is roughly 80 px tall.
// ---------------------------------------------------------------------------
struct RobberPose {
    static constexpr int Idle = 0;      // standing, breathing, sly smirk
    static constexpr int Walk = 1;      // legs and arms swing
    static constexpr int Cheer = 2;     // thumbs up, big grin, little bounce (level cleared)
    static constexpr int Busted = 3;    // hands up, wide eyes, open mouth, sweat drops (caught)
};

struct GuardPose {
    static constexpr int Stand = 0;     // arms down, baton in hand
    static constexpr int Angry = 1;     // arms crossed, furious brows, trembling
};

struct Characters {
    // outfit: 0 classic, 1 crimson, 2 royal, 3 golden (colours only; shop styles). facing: +1 right, -1 left.
    static void robber(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int pose, int facing = 1, int outfit = 0);
    static void guard(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int pose, int facing = 1);
};
