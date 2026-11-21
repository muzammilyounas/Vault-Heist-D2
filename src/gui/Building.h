#pragma once
#include <SFML/Graphics.hpp>

// ---------------------------------------------------------------------------
// BuildingBackground: the animated cut-away building behind the tree / heap on a level page. Several floors, each with rooms, doors,
// stairs, lifts and furniture, and a different kind of patroller walking up and down every floor (policeman, guard, soldier, robot,
// scientist, mummy, gangster), plus swinging camera beams and lasers. Every act has its own look; level 5 of each act is a spectacular
// finale (sirens, searchlights, a giant set piece). Decoration only: it never touches the game logic.
//
// The static scenery is painted once into a texture (per size / act / level); patrollers and beams animate on top.
// Themes are int constants (the course forbids enums).
// ---------------------------------------------------------------------------
struct BuildingTheme {
    static constexpr int Office = 0, Mansion = 1, Lab = 2, Fortress = 3;
};

// What the game is doing right now; the background mirrors it so both stay in step.
struct BuildingState {
    float alert = 0.f;      // 0..1 = alarm / capacity: calm when low, livelier and redder as it fills
    bool bump = false;      // the alarm just rose this frame (the background keeps the reaction going for ~1.5 s)
    bool frozen = false;    // TIMEFREEZE: patrollers, cameras, torches and sirens all stop, everything turns icy
    bool ghost = false;     // GHOSTMODE: cameras and lasers switch off (nobody can see the thief)
    int outcome = 0;        // 0 playing, 1 won (everyone calms down), 2 lost (alarm full: red and frantic)
};

class BuildingBackground {
public:
    // act 1..4 (anything else = Office), level 1..5 inside the act; `seed` varies furniture and patrol order.
    // The picture is deliberately calm and dark by default so the puzzle stays the focus; it only gets livelier as the alarm fills.
    void draw(sf::RenderTarget& t, sf::FloatRect r, int act, int levelNo, unsigned seed, double time, const BuildingState& st = BuildingState());

private:
    void build(int w, int h, int act, int levelNo, unsigned seed);
    sf::RenderTexture tex_;
    int w_ = 0, h_ = 0, act_ = -1, level_ = -1;
    unsigned seed_ = 0;
    double last_ = -1, clock_ = 0, anim_ = 0, bumpLeft_ = 0;   // patrol clock (calm pace, faster with alarm, stops when frozen / won) and animation clock (stops when frozen)
};
