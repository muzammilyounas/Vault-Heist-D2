#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/Algo.h"

class App;

// ---------------------------------------------------------------------------
// AutoPlayer: DEV-ONLY "demo / test player". It reads a small script and feeds synthetic mouse and keyboard events into the REAL game
// (the same App::dispatch the OS events use), frame by frame, so you can watch the game play itself in the real window:
//     VaultHeist --autoplay scripts/stage1.txt
// Commands (one per line, `#` starts a comment): wait N | click X Y | rclick X Y | move X Y | drag X1 Y1 X2 Y2 | rdrag ... | key NAME |
// text WORD | typekeys WORD | wheel X Y DELTA | shot FILE | screen | info | inside | zoom | intro | live | fast | autoshots PREFIX|- | waitscreen NAME MAXFRAMES | cursor on|off | type WORD (human typing) | hover X Y | mark NAME |
// autolevel MISTAKES HINT FAIL PACE [MAXMOVES] | quit.   Coordinates are UI pixels of the 1360x805 window; N counts frames.
// It plays levels through the Screen::auto* hooks (the game's own perfect-play logic plus deliberate wrong moves).
// ---------------------------------------------------------------------------
class AutoPlayer {
public:
    bool load(const std::string& path);
    bool done() const { return pc_ >= cmds_.size() && queue_.empty() && !inLevel_ && wait_ <= 0; }
    void tick(App& app);                         // call once per frame, before the game's own frame
    // demo mode: draws a mouse cursor (at `mouse`, UI pixels) and click ripples on top of the finished frame
    void drawOverlay(sf::RenderTarget& t, sf::Vector2f mouse) const;

private:
    struct Cmd { std::string name; List<std::string> args; };
    struct Act { int kind; int a, b, c, d; float f; std::string s; int after; };
    struct Kind { static constexpr int Move = 0, Press = 1, Release = 2, Key = 3, Char = 4, Wheel = 5, Shot = 6, Print = 7, Persist = 8, Ripple = 9, Mark = 10; };

    List<Cmd> cmds_;
    size_t pc_ = 0;
    int wait_ = 0;
    List<Act> queue_;
    size_t qi_ = 0;
    // the level currently being auto-played (autolevel)
    bool inLevel_ = false, hint_ = false, hinted_ = false, fail_ = false;
    int mistakes_ = 0, made_ = 0, steps_ = 0, pace_ = 22, maxMoves_ = 3000, moves_ = 0;
    std::string shotPrefix_;
    bool cursor_ = false;                          // `cursor on`: visible cursor, smooth human-like movement, planned level moves
    int pend_ = 0;                                 // level move waiting for the cursor to arrive: 1 correct, 2 wrong
    long long frames_ = 0, rippleAt_ = -1000;
    sf::Vector2f rippleAtPos_;
    void glide(const sf::Vector2f& from, int tx, int ty);
    std::string waitName_;        // `waitscreen NAME N`: pause the script until the page with this name is showing (or N frames passed)
    int waitMax_ = 0;

    int num(const Cmd& c, size_t i) const;
    std::string word(const Cmd& c, size_t i) const { return i < c.args.size() ? c.args[i] : std::string(); }
    void push(int kind, int a, int b, int c, int d, int after, float f = 0.f, const std::string& s = "") { queue_.push_back(Act{kind, a, b, c, d, f, s, after}); }
    void expand(App& app, const Cmd& c);
    void run(App& app, const Act& a);
    void levelTick(App& app);
    static int keyCode(const std::string& name);
};
