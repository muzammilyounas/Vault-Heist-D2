#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/Box.h"
#include "../core/List.h"
#include "../game/Level.h"
#include "../game/LevelManager.h"
#include "../game/SaveManager.h"
#include "DevScript.h"
#include "LogoArt.h"
#include "Sound.h"
#include "Widgets.h"

// ---------------------------------------------------------------------------
// App (Section 4.8): the window, the screen state machine and the four required views:
//   Menu (start campaign / instructions / exit), Map (5 acts x 2 levels with completion status), Play (mission text, graph canvas,
//   heat meter, controls, state panel) and Result (success / failure, stars, reference answer, short explanation).
// All game rules live in src/game; this class only draws and forwards clicks.
// ---------------------------------------------------------------------------
class App {
public:
    App();
    int run();
#ifdef VH_DEV
    bool devStart(const std::string& scriptPath) { win_.setFramerateLimit(0); return dev_.load(scriptPath); }   // uncapped: the script uses fixed 1/60 s steps     // DEV-ONLY test driver (see DevScript.h)
#endif

private:
    struct Scr { static constexpr int Menu = 0, Instructions = 1, Map = 2, Play = 3, Result = 4; };
    static constexpr int kW = 1280, kH = 780;
    static constexpr float kHeatBarHeight = 22.f;

#ifdef VH_DEV
    friend class DevScript;
    DevScript dev_;
#endif
    sf::RenderWindow win_;
    Fonts fonts_;
    SoundSystem sound_;
    LevelManager levels_;
    SaveManager save_;
    LogoArt logo_;
    sf::Clock clock_;
    bool ok_ = false;
    std::string error_;

    int screen_ = Scr::Menu;
    double time_ = 0.0, screenAge_ = 0.0;
    Box<Level> level_;
    std::string levelId_;
    bool running_ = false;            // Run button: the game steps by itself
    double runTimer_ = 0.0, endTimer_ = -1.0;
    int seenMistakes_ = 0, seenActions_ = 0;

    // ---- flow ----
    void go(int screen);
    void startLevel(const std::string& id);
    void finishLevel();
    bool unlocked(const std::string& id) const;
    void back();

    // ---- input ----
    void handle(const sf::Event& e);
    void click(sf::Vector2f p);
    void press(const std::string& id);
    void afterAction();
    void update(double dt);

    // ---- layout (immediate style: the same list is used to draw and to hit-test) ----
    List<Button> buttons() const;
    sf::FloatRect canvasRect() const { return sf::FloatRect(20.f, 74.f, 840.f, 500.f); }
    sf::FloatRect graphRect() const { return sf::FloatRect(20.f, 74.f, 840.f, 466.f); }

    // ---- drawing ----
    void draw();
    void drawMenu(sf::Vector2f mouse);
    void drawInstructions(sf::Vector2f mouse);
    void drawMap(sf::Vector2f mouse);
    void drawPlay(sf::Vector2f mouse);
    void drawResult(sf::Vector2f mouse);
    void drawButtons(sf::Vector2f mouse);
    void drawHeat(float x, float y, float w);
    void drawStars(sf::Vector2f centre, int stars, float size);
};
