#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <SFML/Graphics.hpp>
#include <string>
#include "../game/Cheats.h"
#include "../game/LevelManager.h"
#include "../game/SaveManager.h"
#include "../game/ScoreSystem.h"
#include "AnimationController.h"
#include "AutoPlayer.h"
#include "Dungeon.h"
#include "LayoutEngine.h"
#include "Renderer.h"
#include "Sound.h"
#include "Typography.h"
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
    // true on pages where typing a cheat code is accepted (menu, campaign map and a level that is still being played)
    // short page name (used by the GUI test driver and for debugging; avoids RTTI)
    virtual const char* pageName() const { return "Screen"; }
    // test hook: true when the whole graph is inside the visible canvas (pages without a graph return true)
    virtual bool graphInsideView() const { return true; }
    virtual float canvasZoom() const { return -1.f; }
    // ---- dev autoplay hooks (used only by tools/gui_driver to play the real GUI; they do nothing in normal play) --------------------
    virtual bool autoIdle() const { return true; }              // no animation running: the next action may start
    virtual int autoStatus() const { return -1; }               // LevelStatus of the level page (0 playing, 1 won, 2 lost), -1 elsewhere
    virtual bool autoCorrect() { return false; }                // one correct move (the same logic as the Auto button / unit tests)
    virtual bool autoMistake() { return false; }                // one deliberately wrong move; true if it cost the player something
    virtual void autoHint() {}
    // where the NEXT correct (or deliberately wrong) move will click, in UI pixels, so the demo cursor can travel there first; false = no visible target
    virtual bool autoPrepare(bool mistake, sf::Vector2f& ui) { (void)mistake; (void)ui; return false; }                                  // press the hint button
    virtual std::string autoInfo() const { return ""; }         // one-line state for the driver's log          // test hook: current canvas zoom factor (view size / canvas size)
    virtual bool allowsCheatTyping() const { return false; }
    // true when this page plays its own sound for a click at the mouse position (so the generic button click stays silent)
    virtual bool ownsClickSound() const { return false; }
    // apply an in-level cheat (CheatCode::Ghost/Master/Eye/Freeze); return false when this page cannot (menu, map, ...)
    virtual bool applyCheat(int code) { (void)code; return false; }
    // where the "CHEAT USED" plaque sits on this page (default: bottom-right corner; the level page moves it off its buttons)
    virtual sf::FloatRect cheatBadgeRect(sf::Vector2f window) const { return sf::FloatRect(window.x - 214.f, window.y - 52.f, 200.f, 38.f); }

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
    bool manual = false;                       // the player zoomed / panned by hand (auto-fit pauses until the graph changes)
    int sigN = -1;                             // signature of the last graph seen by follow(): node count and extent
    float sigW = 0.f, sigH = 0.f;
    static constexpr float kMinZoom = 0.12f, kMaxZoom = 400.f;     // 0.12 = 8x magnified, 400 = 400x zoomed out

    void setArea(sf::FloatRect a, sf::Vector2u windowSize);
    void fit(const List<NodePos>& pos, float margin = 70.f);
    sf::Vector2f toWorld(sf::RenderWindow& w, sf::Vector2i pixel) const { return w.mapPixelToCoords(pixel, view); }
    bool contains(sf::Vector2f screen) const { return area.contains(screen); }
    void zoomAt(sf::RenderWindow& w, sf::Vector2i pixel, float factor);
    // mouse wheel / trackpad: delta > 0 zooms in, < 0 zooms out, proportional to |delta| (tiny or zero deltas are ignored)
    void wheel(sf::RenderWindow& w, sf::Vector2i pixel, float delta);
    // Called every frame with the node positions that were just drawn. Unless the player is in manual mode the view follows the graph:
    // it zooms out at once if the graph would leave the picture, and eases back in when the graph shrinks, so the whole graph is always
    // visible. In manual mode the view may only drift so far that the graph stays reachable. A change of the graph ends manual mode.
    void follow(const List<NodePos>& pos, double dt);
    // true when every node (plus its labels) lies inside the visible area
    bool graphInside(const List<NodePos>& pos, float labelPad = 46.f) const;
    void startPan(sf::Vector2i p) { panning = true; manual = true; panLast = p; }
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
    // DEV-ONLY demo player: plays a script of synthetic events in the real window (see AutoPlayer.h)
    bool startAutoplay(const std::string& scriptPath) { introSeen = true; return autoplayer_.load(scriptPath) && (autoplaying_ = true); }
    // demo mode: a fixed-size window (no maximise / full screen), because the script's click coordinates belong to the 1360x805 layout
    void lockWindowForDemo();
    void useFixedStep(bool on) { fixedStep_ = on; }   // fixed 1/60 s per frame (used by the `fast` command so timers behave as in real time)
    Screen* screen() const { return screen_.get(); }

    sf::RenderWindow window;
    Fonts fonts;
    LevelManager levels;
    SaveManager save{"savegame.txt"};
    Leaderboard leaderboard{"leaderboard.txt"};
    LayoutEngine layout;
    Renderer renderer{fonts, layout};
    SoundSystem sound;             // procedural sounds (silent unless built with VH_AUDIO)
    std::string assetDir;          // folder with fonts / kenney textures
    bool introSeen = false;        // the story intro plays once per launch, before the first mode starts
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
    void dispatch(const sf::Event& e);           // one input event: global keys (Cmd+Q cheat list), mouse position, typing, the page
    void sfx(int id) { sound.play(id); }
    void sfxEvent(int eventType);                // soft sound for one tree / heap animation step (rate-limited)
    void animSound(const AnimationController& a, size_t& lastIdx);   // plays sfxEvent once whenever the animation moves to a new step
    void enter(Box<Screen> target);              // start a mode: the first time this launch the story intro plays before it
    Box<Screen> makeIntro(Box<Screen> target);
    void toggleCheatList();                      // the animated cheat-code list (Cmd+Q or F1)
    bool cheatListOpen() const { return cheatList_; }
    bool cheatOpenAll() const { return cheatOpenAll_; }
    bool cheatsUsed() const { return cheatUsed_; }                         // any cheat was used this session
    // true when `key` is the next letter of a cheat code being typed: pages ignore their own hotkey (Z / H / F) for it
    bool cheatSwallowsKey(sf::Keyboard::Key key) const;
    void showToast(int kind, const std::string& title, const std::string& sub, bool warning = false);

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
    Box<Screen> makeReport();         // optional Report view: live benchmark charts (Settings button, F3 on the menu)
    Box<Screen> makePatrolPreview();  // draft patroller preview (F10 on the main menu)
    Box<Screen> makeLogoPreview();   // draft logo preview (F10 on the main menu)
    Box<Screen> makeTypography();    // temporary typography showcase (F9 on the main menu)
    bool campaignComplete() const;     // every campaign level won at least once
    bool unlocked(const std::string& id) const;

private:
    Box<Screen> screen_, next_;
    AutoPlayer autoplayer_;
    bool autoplaying_ = false, fixedStep_ = false;
    bool quit_ = false;
    std::string cheatBuf_;                       // last typed letters (cheat codes)
    bool cheatOpenAll_ = false;                  // OPENALL: every level unlocked this session
    bool cheatUsed_ = false;                     // any cheat was used this session (drives the CHEAT USED plaque)
    double cheatCool_[CheatCode::Count] = {0, 0, 0, 0, 0};   // seconds until a temporary cheat can be used again
    int toastKind_ = 0;                          // activation banner: which cheat, texts, time left, warning style
    std::string toastTitle_, toastSub_;
    bool toastWarn_ = false;
    double toastLeft_ = 0, toastLen_ = 3.0;
    void runCheat(int code);
    void drawCheatList(double dt);
    bool cheatList_ = false;                     // cheat-code list open: the page below is paused
    double cheatListAge_ = 0;
    double lastEventSfx_ = -1;
    sf::View uiView_;
    double fade_ = 0;
    double time_ = 0;              // seconds since start (drives the backdrop animation)              // seconds since the current screen appeared (fade-in)
};
