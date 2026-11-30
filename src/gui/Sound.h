#pragma once
#include <string>

// ---------------------------------------------------------------------------
// Sound: small sound effects synthesised at start-up from sine waves and noise, plus the background music file
// assets/audio/bob_what_was_that_noise.mp3 (loops forever; if it cannot be opened a synthesised calm pad plays instead). Every act has its own mood: the same theme is played a little slower or faster and a quiet synthesised drone of a different pitch sits under it (setMood). Needs SFML's audio module, which is optional: build with -DVH_AUDIO and link sfml-audio to enable it.
// Without VH_AUDIO every call does nothing, so the game builds and runs everywhere (the grader's machine, the GUI test driver).
// Effect ids are int constants (the course forbids enums).
// ---------------------------------------------------------------------------
struct Sfx {
    static constexpr int Type = 0, Whoosh = 1, Click = 2, Win = 3, Lose = 4, Cheat = 5, Error = 6,
                         Tick = 7,      // a compare / visit step on the tree or heap
                         Good = 8,      // a correct move (small rising chime)
                         Bad = 9,       // a wrong move (dull bonk)
                         Beep = 10,     // the alarm rose
                         Swap = 11,     // two rooms / cells swap
                         Rotate = 12,   // an AVL rotation (creak and thud)
                         Pop = 13,      // insert / unlink / extract
                         Warn = 14,     // balance alert
                         Sting = 15,    // level start
                         Coin = 16,     // a star is awarded / small reward
                         Freeze = 17, Thaw = 18, Ghost = 19,
                         Hint = 20, Buy = 21, Locked = 22, Clunk = 23,
                         Count = 24;
};

class SoundSystem {
public:
    SoundSystem();
    ~SoundSystem();
    SoundSystem(const SoundSystem&) = delete;
    SoundSystem& operator=(const SoundSystem&) = delete;
    void start(const std::string& assetDir);   // build the sounds, start the background music (silent no-op without VH_AUDIO)
    void play(int sfx);
    // alarm siren loop (quiet): call setSiren(true) every frame while it should sound; beginFrame()/endFrame() bracket each frame
    void beginFrame() { sirenWant_ = false; }
    void setSiren(bool on) { if (on) sirenWant_ = true; }
    void endFrame();
    // music mood: 0 menu / map, 1..5 = the act being played (changes the tempo and pitch of the theme and the drone under it; glides smoothly)
    void setMood(int mood) { mood_ = mood; }
    void toggleMute();
    bool muted() const { return muted_; }
    bool musicPlaying() const;     // true when the background music file is playing
    bool available() const;        // true when built with audio and the sounds were created
private:
    struct Impl;
    Impl* impl_ = nullptr;
    bool muted_ = false, sirenWant_ = false, sirenOn_ = false;
    int mood_ = 0;
    float curPitch_ = 1.f, curPad_ = 0.f, curPadPitch_ = 1.f;
};
