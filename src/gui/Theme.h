#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../game/Level.h"

// ---------------------------------------------------------------------------
// Theme: fantasy-vault colours (static functions: no global variables) + the colour code from Section 6.3.
// Colour is never the only signal: every Mark also has a glyph and a word.
// ---------------------------------------------------------------------------
struct Theme {
    static sf::Color Background() { return sf::Color(18, 20, 30); }
    static sf::Color Panel() { return sf::Color(30, 33, 48); }
    static sf::Color PanelEdge() { return sf::Color(70, 64, 46); }
    static sf::Color Text() { return sf::Color(232, 226, 210); }
    static sf::Color Dim() { return sf::Color(140, 138, 130); }
    static sf::Color Gold() { return sf::Color(222, 180, 70); }
    static sf::Color Room() { return sf::Color(52, 58, 82); }
    static sf::Color Edge() { return sf::Color(120, 112, 90); }
    static sf::Color Error() { return sf::Color(230, 90, 80); }
    static sf::Color Ok() { return sf::Color(110, 200, 120); }
    static sf::Color Balanced() { return sf::Color(80, 190, 110); }
    static sf::Color Warning() { return sf::Color(230, 200, 70); }
    static sf::Color Violation() { return sf::Color(220, 70, 70); }
    static sf::Color Visit() { return sf::Color(80, 150, 240); }
    static sf::Color Skipped() { return sf::Color(95, 95, 100); }
    static sf::Color Target() { return sf::Color(222, 180, 70); }

    static sf::Color markColor(int m) {
        switch (m) {
            case Mark::Visited: return sf::Color(70, 110, 170);
            case Mark::Current: return Visit();
            case Mark::Target: return Target();
            case Mark::Skipped: return Skipped();
            case Mark::Selected: return sf::Color(170, 110, 220);
            case Mark::Done: return sf::Color(60, 140, 90);
            case Mark::Wrong: return Violation();
            case Mark::Result: return Target();
            case Mark::Balanced: return Balanced();
            case Mark::Warning: return Warning();
            case Mark::Violation: return Violation();
            case Mark::Hidden: return sf::Color(40, 42, 56);
            default: return Room();
        }
    }
    // glyph drawn at the top-right of a room (non-colour signal)
    static std::string markGlyph(int m) {
        switch (m) {
            case Mark::Visited: return "\xE2\x9C\x93";     // check mark
            case Mark::Current: return "\xE2\x96\xB6";     // play triangle
            case Mark::Target: return "\xE2\x98\x85";      // star
            case Mark::Skipped: return "\xE2\x80\x93";     // dash
            case Mark::Selected: return "\xE2\x97\x86";    // diamond
            case Mark::Done: return "\xE2\x9C\x93";
            case Mark::Wrong: return "\xE2\x9C\x97";       // cross
            case Mark::Result: return "$";
            case Mark::Balanced: return "=";
            case Mark::Warning: return "~";
            case Mark::Violation: return "!";
            case Mark::Hidden: return "?";
            default: return "";
        }
    }
    static const char* markWord(int m) {
        switch (m) {
            case Mark::Visited: return "visited";
            case Mark::Current: return "current";
            case Mark::Target: return "target";
            case Mark::Skipped: return "skipped";
            case Mark::Selected: return "selected";
            case Mark::Done: return "done";
            case Mark::Wrong: return "wrong";
            case Mark::Result: return "loot";
            case Mark::Balanced: return "balanced";
            case Mark::Warning: return "bf +/-1";
            case Mark::Violation: return "violation";
            case Mark::Hidden: return "hidden";
            default: return "";
        }
    }
};
