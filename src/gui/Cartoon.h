#pragma once
#include <SFML/Graphics.hpp>
#include <string>

// ---------------------------------------------------------------------------
// Cartoon night-robber artwork. Everything is drawn from SFML shapes at run
// time (no image files): the night city backdrop, the robber, the guard,
// comic "KA-CHING!" bursts and spinning coins. All functions are pure
// drawing helpers; any animation time is passed in by the caller.
// ---------------------------------------------------------------------------
struct Cartoon {
    // Night sky, twinkling stars, crescent moon, sweeping searchlights and a
    // city skyline along the bottom of an area of size `size`. The bank in the
    // middle of the skyline is drawn only when `bank` is true (screens whose
    // content covers the bottom of the window hide it).
    static void nightScene(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f size, double time, bool bank = true);

    // A wall-mounted security camera that swings, throwing a translucent vision cone of `coneColor`.
    static void securityCamera(sf::RenderTarget& t, sf::Vector2f p, float baseDeg, float swingDeg, double time, float phase,
                               float scale, sf::Color coneColor = sf::Color(255, 70, 70, 70));

    // A small night-watch guard strolling with a flashlight; `groundY` is where his feet are.
    static void patrolGuard(sf::RenderTarget& t, float x, float groundY, float scale, double time, int facing);

    // The masked robber with a striped shirt and a loot bag. `p` is where his
    // feet touch the ground; `walk` > 0 animates the legs; facing = +1 / -1.
    // `outfit` is a shop style: 0 classic, 1 crimson, 2 royal, 3 golden (colours only, the shape never changes).
    static void robber(sf::RenderTarget& t, sf::Vector2f p, float scale, double time, bool walking, int facing = 1, int outfit = 0);

    // A night guard's head. alert 0 = asleep (Zzz), 1 = wide awake and angry.
    static void guard(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f c, float radius, float alert, double time);

    // Spiky comic speech burst with outlined text ("CLANG!", "KA-CHING!").
    static void burst(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f c, float radius, sf::Color fill,
                      const std::string& text, unsigned size, float rotation, float alpha = 1.f);

    // A gold coin spinning around its vertical axis.
    static void coin(sf::RenderTarget& t, const sf::Font& font, sf::Vector2f c, float r, float spin, float alpha = 1.f);

    // A cartoon padlock / dial / spiky polygon, used by the screens.
    static void spiky(sf::RenderTarget& t, sf::Vector2f c, float outer, float inner, int points, sf::Color fill,
                      float rotation);
};

// Text with a thick ink outline (cartoon lettering).
float drawInkText(sf::RenderTarget& t, const sf::Font& f, const std::string& s, float x, float y, unsigned size,
                  sf::Color fill, float outline = 3.f, bool centered = false);
