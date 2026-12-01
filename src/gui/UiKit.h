#pragma once
#include <SFML/Graphics.hpp>
#include <string>

// ---------------------------------------------------------------------------
// Themed UI pieces shared by several screens (all drawn from SFML shapes, no image files):
// green plaques with round icon badges, spiky "burst" titles, round icon buttons, a golden padlock,
// a green hint board and the vault-door iris transition. Static functions only (no global state).
// Icons are int constants (the course forbids enums). Colour is never the only signal: round
// buttons also carry a text label.
// ---------------------------------------------------------------------------
struct Fonts;

struct UiIcon {
    static constexpr int Clock = 0, Coin = 1, Star = 2, Lock = 3, Play = 4, Retry = 5, Exit = 6, Bulb = 7, Cross = 8, Siren = 9, Ghost = 10, Eye = 11, Key = 12;
};

struct Ui {
    // round green badge with a glyph inside
    static void badge(sf::RenderTarget& t, sf::Vector2f c, float r, int icon, double time, bool hot = false);
    // green rounded bar with a round icon badge on its left and bold text (HUD style)
    static void plaque(sf::RenderTarget& t, const Fonts& fonts, sf::FloatRect r, const std::string& text, int icon, double time);
    // spiky comic burst with chunky lettering; `age` = seconds since the screen appeared (pop-in animation)
    // (the lettering is always the gold Titan One gradient; pick a burst colour that contrasts with gold)
    static void burstTitle(sf::RenderTarget& t, const Fonts& fonts, sf::Vector2f c, const std::string& text, unsigned size,
                           sf::Color textColor, sf::Color burstColor, double age, double time);
    // big round button with an icon and a label underneath
    static void roundButton(sf::RenderTarget& t, const Fonts& fonts, sf::Vector2f c, float radius, int icon, const std::string& label,
                            bool hot, double time);
    // golden padlock; open01 lifts the shackle (0 closed .. 1 open); gray = a locked, dimmed look
    static void padlock(sf::RenderTarget& t, sf::Vector2f c, float scale, float open01, bool gray);
    // green instruction / hint board with a lightbulb badge
    static void hintBoard(sf::RenderTarget& t, const Fonts& fonts, sf::FloatRect r, const std::string& text, double time);
    // navy plate with a gold rim (the buttons of the main menu and the map); primary = gold plate
    static void plank(sf::RenderTarget& t, const Fonts& fonts, sf::FloatRect r, const std::string& label, bool hot, bool primary, unsigned size, bool enabled = true);
    // a glowing gem floating above a small stone altar; `base` is the bottom centre of the altar
    static void gemAltar(sf::RenderTarget& t, sf::Vector2f base, float scale, double time);
    // vault-door iris: open01 = 0 everything dark, 1 fully open
    static void iris(sf::RenderTarget& t, sf::Vector2f size, float open01);
};
