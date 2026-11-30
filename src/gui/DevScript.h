#pragma once
#ifdef VH_DEV
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/List.h"

class App;

// ---------------------------------------------------------------------------
// DevScript: DEV-ONLY test driver, compiled in only with -DVH_DEV (the normal game never contains it).
// It reads a small script and feeds synthetic input into the REAL game (the same App::handle / App::click / App::press the real mouse
// and keyboard use), one fixed 1/60 s frame at a time, and can take screenshots and print the game state as text.
//     ./tools/dev/run_script.sh tools/dev/scripts/smoke.txt
// One command per line; a line that starts with '#' is a comment.  N counts frames (60 = one second).
//   wait N                 pause the script for N frames (screens fade in for about 21 frames)
//   click X Y              left click at window pixel (X, Y)           move X Y   put the (virtual) mouse there for hover effects
//   button NAME            click the button whose id or label is NAME  (e.g. #start, 2.1, Submit, Run, Step, Restart)
//   key NAME               Escape | Space | R | F2
//   open ID                start mission ID directly (ignores the unlock rule; for testing)
//   vertex LABEL           click the district with that label (through the normal click path)
//   edge FROM TO           click the street between two districts, e.g. edge A B
//   auto [N]               the perfect player makes N correct moves (default 1)       autoall   play until the mission is over
//   award ID STARS         record stars for a mission in memory (to see completion on the map; savegame in the work folder only)
//   shot FILE              save a PNG of the window                    info   print screen / mission / heat / objective / panel as text
//   print TEXT             echo a line                                 quit   close the game
// ---------------------------------------------------------------------------
class DevScript {
public:
    bool load(const std::string& path);
    bool active() const { return active_; }
    void tick(App& app);                                      // once per frame, before the game's own update
    void afterDraw(sf::RenderWindow& win);                    // once per frame, after drawing and before display(): takes a pending screenshot
    sf::Vector2f mouse() const { return mouse_; }

private:
    struct Cmd { List<std::string> w; std::string rest; };
    List<Cmd> cmds_;
    size_t pc_ = 0;
    int wait_ = 0;
    bool active_ = false;
    sf::Vector2f mouse_{0.f, 0.f};
    std::string shotPath_;

    bool exec(App& app, const Cmd& c);                        // true when the command used up this frame (wait, shot)
    static int num(const Cmd& c, size_t i, int dflt = 0);
    static std::string word(const Cmd& c, size_t i) { return i < c.w.size() ? c.w[i] : std::string(); }
    void clickAt(App& app, sf::Vector2f p);
    void info(App& app) const;
};
#endif
