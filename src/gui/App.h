#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/Box.h"
#include "../core/List.h"
#include "../game/Level.h"
#include "../game/LevelManager.h"
#include "../game/SaveManager.h"
#include "../game/StoryManager.h"
#include "ComicPlayer.h"
#include "Dungeon.h"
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
    struct Scr { static constexpr int Menu = 0, Instructions = 1, Map = 2, Play = 3, Result = 4, Comic = 5, Preview = 6, Shop = 8, Cheats = 9, Notebook = 10, Credits = 11; };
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
    StoryManager story_;              // the story text (levels/story.json); optional: without it every story screen is skipped
    int introGrade_ = IntroGrade::MidnightSpot;                // colour grade of the flashback / intro comics (IntroGrade); C cycles it, Story Preview shows it
    bool previewMode_ = false;        // a story scene is being previewed from the Story Preview list: return there afterwards
    bool chainIntro_ = false;         // after the flashback comes the intro
    float mapBobX_ = -1.f, mapBobY_ = 0.f;   // Bob on the campaign map (walks from mission to mission)
    DungeonCutaway menuCutaway_;          // the brick vault cut-away behind the main menu
    void drawHeatBar(float x, float y, float w);
    void drawStateNotebook(sf::FloatRect pr);
    DungeonBackground chamber_;       // the brick chamber behind the result pages
    bool newPageOpen_ = false;        // result page: the "new notebook page" popup (first clear of a mission)
    double pageFly_ = -1.0;           // seconds of the page-flies-to-the-notebook animation (-1 = not running)
    double lockAge_ = 0.0;            // seconds since the padlock popup opened (its animations)
    bool hintOpen_ = false;           // play screen: the hint popup
    std::string lockedId_;            // a locked mission the player clicked: the padlock popup is open
    std::string afterComicLevel_;     // the mission to start when an act cutscene ends
    // cheat codes (game/Cheats.h) and the gem shop
    bool sirenNow_ = false;           // the quiet alarm siren is wanted (act 2 chase, heat nearly full)
    bool cheatOpenAll_ = false;       // OPENALL: every mission open until the game closes
    std::string cheatBuf_;            // letters typed so far
    int bannerCheat_ = -1;            // the cheat banner at the top of the screen (-1 none)
    double bannerAge_ = 99.0;
    std::string bannerText_, bannerSub_;
    std::string shopToast_;
    bool shopToastOk_ = true;
    double shopToastAge_ = 99.0, coinAge_ = 99.0;
    int coinCard_ = 0;
    float shopHover_[ShopItem::Count] = {0.f, 0.f, 0.f};
    bool cheatKey(sf::Keyboard::Key key);                         // typed letters: true when the key was part of a cheat code (the hotkey must not fire)
    void runCheat(int code);
    void showBanner(const std::string& title, const std::string& sub, int cheat);
    void drawBanner();
    void drawShop(sf::Vector2f mouse);
    // the ending and Bob's Notebook
    Box<Level> nbLevel_;                                          // the selected mission played to its solution: the doodle on the page
    std::string nbLevelId_;
    double nbTurn_ = 1.0;                                         // page-turn animation (seconds since the selection changed)
    void drawHowPanel(int i, sf::FloatRect dst, bool hot);
    sf::FloatRect storyPoster(int i) const { return sf::FloatRect(46.f + (float)(i % 3) * 400.f, 118.f + (float)(i / 3) * 196.f, 380.f, 184.f); }   // the story list posters
    void drawStoryThumb(int id, sf::FloatRect dst);
    void drawStoryList(sf::Vector2f mouse);
    int nbSel_ = 0, nbFrom_ = 0;                                  // selected mission of the notebook, the screen to return to
    double creditsAge_ = 0.0;
    void startFinale();                                           // the finale comic, then the credits, then the map
    void startCredits();
    void finishCredits();
    void drawNotebook(sf::Vector2f mouse);
    void drawCredits(sf::Vector2f mouse);
    void drawCheatList(sf::Vector2f mouse);
    void shopSay(const std::string& s, bool ok) { shopToast_ = s; shopToastOk_ = ok; shopToastAge_ = 0.0; }
    sf::FloatRect shopCard(int i) const { return sf::FloatRect(40.f + 410.f * (float)i, 138.f, 380.f, 536.f); }
    sf::Vector2f shopSwatch(int item, int k) const;
    ComicPlayer comic_;               // plays the intro comic (and later the finale)
    sf::Clock clock_;
    bool ok_ = false;
    bool fullscreen_ = false;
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
    void startComic(int kind);
    void startStory();                                            // "Previously ..." flashback, then the intro, then the map
    void previewScene(int key);                                   // F1 flashback, F2 intro, F3..F7 act cutscenes 1..5 (from the menu / preview list)
    void drawPreview(sf::Vector2f mouse);
    void startActScene(int act, const std::string& thenLevel);   // the cutscene of an act; afterwards the mission `thenLevel` starts (or the map when empty)
    void enterLevel(const std::string& id);
    void openMission(const std::string& id) { startLevel(id); }   // (the per-mission briefing card was dropped: one intro slide per act only)
    void drawNewPagePopup(sf::Vector2f mouse);
    void drawLockPopup(sf::Vector2f mouse);
    void drawNotePage(const sf::Transform& tr, const MissionStory& ms, float type01, float stamp01);
    void drawHintPopup(sf::Vector2f mouse);
    sf::Vector2f mapNode(int act, int order) const;
    sf::Vector2f mapBobSpot(const LevelDef& d) const;            // where Bob stands beside the badge of a mission              // where a mission sits on the city route of the campaign map
    int currentMission() const;                                   // index of the mission Bob stands at on the map (first open, not yet cleared)                       // plays the act cutscene first when this is the first visit to the act
    // ---- window: resizable (green button works), letterboxed 1280x780 view, F11 / Cmd+F = full screen ----
    void createWindow(bool fullscreen);
    void applyView();
    void toggleFullscreen();
    sf::Vector2f logical(int px, int py) const { return win_.mapPixelToCoords(sf::Vector2i(px, py)); }   // window pixel -> game coordinates
    void comicFinished();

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
    void bakeMap();
    void finishBake();                                            // grade the drawn map with the ink shader                                               // draws the still part of the campaign map once and grades it with the ink shader
    sf::RenderTexture mapRaw_, mapBaked_;
    sf::Shader mapInk_;
    bool mapReady_ = false;
    sf::RenderTexture actRaw_, actBack_[5];                         // the escape scene of every act, baked once for the play canvas (ink graded)
    bool actReady_[5] = {false, false, false, false, false};
    const sf::Texture* actBackdrop(int act);
    void drawPlay(sf::Vector2f mouse);
    void drawResult(sf::Vector2f mouse);
    void drawWellDone(sf::Vector2f mouse);
    void drawBusted(sf::Vector2f mouse);
    void drawButtons(sf::Vector2f mouse);
    void drawPursuit(sf::FloatRect strip);                        // the police car that closes in on Bob as the heat rises
    void drawStars(sf::Vector2f centre, int stars, float size);
};
