#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../core/Algo.h"
#include "ComicArt.h"
#include "LogoArt.h"
#include "Widgets.h"

// ---------------------------------------------------------------------------
// ComicPlayer: plays a comic (a list of captions, one panel each) in the look of the intro of Deliverable 1: a black caption bar on top
// with the text typed letter by letter, a sepia hatched picture below, progress dots and a big SKIP in the corner.  Click / Space /
// Right = next (the first press completes the typing), Esc or SKIP = leave.  The App owns one player, feeds it input and time and asks
// it for sound cues; the game rules know nothing about it.
// ---------------------------------------------------------------------------
struct ComicKind { static constexpr int Intro = 0, Act = 1, Flashback = 2, Finale = 3; };   // Intro: sepia ink comic.  Act: dark spotlight cutscene.  Flashback: "Previously ..." in old-film look.

// The colour grade of the sepia-style comics (flashback and intro).  Each grade maps the grey picture to three colours (shadow, middle, light).
struct IntroGrade {
    static constexpr int Split = 0,        // brown sepia for the past (flashback), midnight blue for now (intro)
                         Sepia = 1, Midnight = 2, NoirGreen = 3, SirenRed = 4,
                         SpotColour = 5,   // grey ink, but Bob and the people keep their real colours
                         MidnightSpot = 6, // midnight blue, but Bob and the people (and the red alarm) keep their real colours
                         Count = 7;
    static const char* name(int g) {
        switch (g) {
            case Split: return "Past brown + now blue";
            case Sepia: return "Sepia";
            case Midnight: return "Midnight blue";
            case NoirGreen: return "Noir green";
            case SirenRed: return "Siren red";
            case MidnightSpot: return "Midnight blue + colour spots";
            default: return "Spot colour (slate ink)";
        }
    }
};

class ComicPlayer {
public:
    static const char* inkShaderSource();         // the ink-and-hatching grade shader (also used to bake the campaign map)
    void load(const std::string& assetDir) { tiles_.load(assetDir); }
    void start(int kind, const List<std::string>& captions, int act = 0);
    void setGrade(int g) { grade_ = g; }
    // the progress dots of the whole story: the flashback (3) and the intro (5) share one row of 8; `pos` = where the moving dot is when this comic starts
    void setDots(int offset, int total, float pos) { dotOffset_ = offset; dotTotal_ = total; dotPos_ = pos; }
    float dotPos() const { return dotPos_; }
    const ComicTiles& tiles() const { return tiles_; }       // (the story list draws small thumbnails of the real pictures)
    int grade() const { return grade_; }
    int kind() const { return kind_; }
    int act() const { return act_; }
    bool running() const { return running_; }
    int panel() const { return panel_; }
    int panelCount() const { return (int)captions_.size(); }
    void advance();                              // click / Space / Right
    void skip();                                 // Esc or the SKIP button
    bool skipHit(sf::Vector2f p) const { return skipRect().contains(p); }
    bool update(double dt);                      // true exactly once: the comic is over
    int takeSfx();                               // the next sound cue wanted (an Sfx id) or -1
    void draw(sf::RenderTarget& w, const Fonts& fonts, LogoArt& logo, sf::Vector2f mouse, double time);

private:
    struct Timing { static constexpr double kFadeIn = 0.6, kFadeOut = 0.6, kTypeStart = 0.5, kCharsPerSec = 32.0, kHoldAfter = 1.3, kLeave = 0.35; };
    static constexpr float kW = 1280.f, kH = 780.f, kBar = 104.f, kFoot = 72.f;

    int dotOffset_ = 0, dotTotal_ = 0;
    float dotPos_ = 0.f;
    ComicTiles tiles_;
    sf::RenderTexture rt_;                       // the picture is drawn here, then graded to sepia by a shader
    sf::Shader sepia_, vignette_;
    bool shaderTried_ = false, shaderOk_ = false, vigOk_ = false;
    int kind_ = 0, act_ = 0, grade_ = IntroGrade::SpotColour;
    List<std::string> captions_;
    bool running_ = false, leaving_ = false, finishedReported_ = false;
    int panel_ = 0, lastTyped_ = 0;
    double age_ = 0.0, total_ = 0.0, leaveAge_ = 0.0;
    List<int> sfx_;
    bool alarmCued_ = false, titleCued_ = false;

    sf::FloatRect skipRect() const { return sf::FloatRect(kW - 200.f, kH - 70.f, 170.f, 64.f); }
    const std::string& full() const { return captions_[(size_t)panel_]; }
    int typedChars() const;
    double typingTime() const { return Timing::kTypeStart + (double)full().size() / Timing::kCharsPerSec; }
    double fadeInLen() const { return (kind_ == ComicKind::Intro || kind_ == ComicKind::Finale || panel_ == 0) ? Timing::kFadeIn : 0.0; }       // an act cutscene fades only at its start and end
    double fadeOutLen() const { return (kind_ == ComicKind::Intro || kind_ == ComicKind::Finale || panel_ + 1 >= panelCount()) ? Timing::kFadeOut : 0.0; }
    double panelLength() const { return typingTime() + Timing::kHoldAfter + fadeOutLen(); }
    void next();
    void drawCaption(sf::RenderTarget& w, const Fonts& fonts);
    void drawPicture(sf::RenderTarget& w, const Fonts& fonts, double time);
    void drawActScene(sf::RenderTarget& w, const Fonts& fonts, sf::Vector2f mouse, double time);
    void drawTitleCard(sf::RenderTarget& w, const Fonts& fonts, LogoArt& logo, double time);
    static float titleStart() { return 2.8f; }                // seconds into the last intro panel when the title slams in
};
