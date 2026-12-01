#pragma once
#include <SFML/Graphics.hpp>

// ---------------------------------------------------------------------------
// Background patrollers (original cartoon designs, drawn from SFML shapes): a policeman with a torch, a heavy bald guard, an army soldier
// with a rifle, a scanning robot, a mad scientist, a mummy and a fedora gangster. They only decorate the level backgrounds: they never touch the game logic.
// `feet` = ground point between the feet, `scale` 1 is about 70 px tall, `facing` +1 right / -1 left, `time` drives the walk cycle.
// ---------------------------------------------------------------------------
struct Patrol {
    static constexpr int Cop = 0, Guard = 1, Soldier = 2, Robot = 3, Scientist = 4, Mummy = 5, Gangster = 6, Count = 7;
    static void draw(sf::RenderTarget& t, int kind, sf::Vector2f feet, float scale, double time, int facing);
    static void cop(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing);
    static void guard(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing);
    static void soldier(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing);
    static void robot(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing);
    static void scientist(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing);
    static void mummy(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing);
    static void gangster(sf::RenderTarget& t, sf::Vector2f feet, float scale, double time, int facing);
    static float speed(int kind) {        // walking speed in px/s at scale 1
        switch (kind) { case Robot: return 45.f; case Mummy: return 30.f; case Guard: return 38.f; case Scientist: return 42.f; default: return 52.f; }
    }
};
