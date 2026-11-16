#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include <string>
#include "../game/LevelManager.h"
#include "../game/SaveManager.h"
#include "../game/ScoreSystem.h"
#include "AnimationController.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "Widgets.h"

class App;

// ---------------------------------------------------------------------------
// Screen - one state of the UIManager state machine
//   Main Menu -> Campaign Map -> (Briefing) -> Level -> Result -> Next Level
//   Main Menu -> Endless -> Result/Leaderboard,  Main Menu -> Sandbox, ...
// ---------------------------------------------------------------------------
class Screen {
public:
    explicit Screen(App& app) : app(app) {}
    virtual ~Screen() = default;
    virtual void handle(const sf::Event& e) = 0;
    virtual void update(double dt) { (void)dt; }
    virtual void draw(sf::RenderWindow& w) = 0;

protected:
    App& app;
};

// ---------------------------------------------------------------------------
// Canvas - the zoomable / pannable tree area (shared by Level and Sandbox).
// ---------------------------------------------------------------------------
class Canvas {
public:
    sf::FloatRect area;           // screen rectangle
    sf::View view;
    float zoom = 1.f;
    bool panning = false;
    sf::Vector2i panLast;

    void setArea(sf::FloatRect a, sf::Vector2u windowSize);
    void fit(const std::vector<NodePos>& pos, float margin = 70.f);
    sf::Vector2f toWorld(sf::RenderWindow& w, sf::Vector2i pixel) const { return w.mapPixelToCoords(pixel, view); }
    bool contains(sf::Vector2f screen) const { return area.contains(screen); }
    void zoomAt(sf::RenderWindow& w, sf::Vector2i pixel, float factor);
    void startPan(sf::Vector2i p) { panning = true; panLast = p; }
    void panTo(sf::RenderWindow& w, sf::Vector2i p);
    void endPan() { panning = false; }
};

// Event log panel: lines of the current batch + history
void drawEventLog(sf::RenderTarget& t, const Fonts& f, sf::FloatRect r, const std::vector<std::string>& history,
                  const AnimationController& anim);

class App {
public:
    App();
    int run();

    sf::RenderWindow window;
    Fonts fonts;
    LevelManager levels;
    SaveManager save{"savegame.txt"};
    Leaderboard leaderboard{"leaderboard.txt"};
    LayoutEngine layout;
    Renderer renderer{fonts, layout};
    bool debugValidate = true;
    std::string loadError;
    sf::Vector2f mouse;            // UI coordinates

    void switchTo(std::unique_ptr<Screen> s) { next_ = std::move(s); }
    void quit() { quit_ = true; }
    void persist() { save.save(); }
    sf::Vector2f size() const { return sf::Vector2f((float)window.getSize().x, (float)window.getSize().y); }
    void useUiView() { window.setView(uiView_); }

    // screen factories (defined in Screens.cpp / LevelScreen.cpp / SandboxScreen.cpp)
    std::unique_ptr<Screen> makeMenu();
    std::unique_ptr<Screen> makeMap();
    std::unique_ptr<Screen> makeLevel(const std::string& id, bool resumeEndless = false);
    std::unique_ptr<Screen> makeResult(std::unique_ptr<Level> finished);
    std::unique_ptr<Screen> makeSandbox();
    std::unique_ptr<Screen> makeLeaderboard();
    std::unique_ptr<Screen> makeSettings();
    bool unlocked(const std::string& id) const;

private:
    std::unique_ptr<Screen> screen_, next_;
    bool quit_ = false;
    sf::View uiView_;
};
