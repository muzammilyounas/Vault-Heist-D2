#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <SFML/Graphics.hpp>
#include <string>
#include "../game/LevelManager.h"
#include "../game/SaveManager.h"
#include "../game/ScoreSystem.h"
#include "AnimationController.h"
#include "Dungeon.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "Widgets.h"

class App;

// ---------------------------------------------------------------------------
// Screen - one state of the UIManager state machine
//   Main Menu -> Campaign Map -> (Briefing) -> Level -> Result -> Next Level
//   Result of the last missing level -> Finale (campaign complete); Map -> Finale (replay)
//   Main Menu -> Endless -> Result/Leaderboard,  Main Menu -> Sandbox, ...
// ---------------------------------------------------------------------------
class Screen {
public:
    explicit Screen(App& app) : app(app) {}
    virtual ~Screen() = default;
    virtual void handle(const sf::Event& e) = 0;
    virtual void update(double dt) { (void)dt; }
    virtual void draw(sf::RenderWindow& w) = 0;
    // whether the bank in the backdrop skyline should be visible behind this screen
    virtual bool showBank() const { return true; }
    // 0..1: how much the dungeon backdrop is darkened behind this page (gameplay pages dim it so small text stays readable)
    virtual float backdropDim() const { return 0.f; }
    // true on pages where typing a cheat code is accepted (menu and campaign map only, so letters never trigger gameplay keys)
    virtual bool allowsCheatTyping() const { return false; }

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
    void fit(const List<NodePos>& pos, float margin = 70.f);
    sf::Vector2f toWorld(sf::RenderWindow& w, sf::Vector2i pixel) const { return w.mapPixelToCoords(pixel, view); }
    bool contains(sf::Vector2f screen) const { return area.contains(screen); }
    void zoomAt(sf::RenderWindow& w, sf::Vector2i pixel, float factor);
    void startPan(sf::Vector2i p) { panning = true; panLast = p; }
    void panTo(sf::RenderWindow& w, sf::Vector2i p);
    void endPan() { panning = false; }
};

// Event log panel: lines of the current batch + history
void drawEventLog(sf::RenderTarget& t, const Fonts& f, sf::FloatRect r, const List<std::string>& history,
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
    DungeonCutaway cutaway;        // animated dungeon cross-section behind every full-screen page
    bool debugValidate = true;
    std::string loadError;
    sf::Vector2f mouse;            // UI coordinates

    void switchTo(Box<Screen> s) { next_ = mv(s); }
    void quit() { quit_ = true; }
    void persist() { save.save(); }
    sf::Vector2f size() const { return sf::Vector2f((float)window.getSize().x, (float)window.getSize().y); }
    void useUiView() { window.setView(uiView_); }
    double time() const { return time_; }
    void frame(double dt);                       // one update + draw + display (run() and the GUI test driver use it)
    void onTextEntered(sf::Uint32 unicode);      // cheat-code typing
    bool cheatOpenAll() const { return cheatOpenAll_; }

    // screen factories (defined in Screens.cpp / LevelScreen.cpp / SandboxScreen.cpp)
    Box<Screen> makeMenu();
    Box<Screen> makeMap();
    Box<Screen> makeLevel(const std::string& id, bool resumeEndless = false);
    Box<Screen> makeResult(Box<Level> finished);
    Box<Screen> makeSandbox();
    Box<Screen> makeLeaderboard();
    Box<Screen> makeSettings();
    Box<Screen> makeShop();
    Box<Screen> makeFinale();
    bool campaignComplete() const;     // every campaign level won at least once
    bool unlocked(const std::string& id) const;

private:
    Box<Screen> screen_, next_;
    bool quit_ = false;
    std::string cheatBuf_;                       // last typed letters (cheat codes)
    bool cheatOpenAll_ = false;                  // OPENALL: every level unlocked this session
    double cheatToast_ = 0;                      // seconds left on the activation banner
    sf::View uiView_;
    double fade_ = 0;
    double time_ = 0;              // seconds since start (drives the backdrop animation)              // seconds since the current screen appeared (fade-in)
};
