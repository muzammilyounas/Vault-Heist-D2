#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../game/Level.h"

// ---------------------------------------------------------------------------
// Theme: cartoon night-robber colours (static functions: no global variables) + the colour code from Section 6.3.
// Colour is never the only signal: every Mark also has a glyph and a word.
// ---------------------------------------------------------------------------
struct Theme {
    // Warm "inside the vault" look: brick, torch-light, thick dark ink outlines, flat bright fills
    static sf::Color Background() { return sf::Color(46, 26, 30); }
    static sf::Color SkyTop() { return sf::Color(34, 18, 24); }
    static sf::Color Ink() { return sf::Color(22, 13, 13); }             // cartoon outline
    static sf::Color Moon() { return sf::Color(255, 243, 176); }
    static sf::Color Panel() { return sf::Color(98, 62, 50); }
    static sf::Color PanelDeep() { return sf::Color(52, 30, 32, 240); }   // dark inset panels (canvas, array, tooltips)
    static sf::Color PanelEdge() { return sf::Color(22, 13, 13); }
    static sf::Color Text() { return sf::Color(253, 245, 226); }
    static sf::Color Dim() { return sf::Color(226, 200, 164); }
    static sf::Color Gold() { return sf::Color(255, 200, 61); }
    static sf::Color Red() { return sf::Color(255, 90, 78); }
    static sf::Color Room() { return sf::Color(142, 155, 176); }         // steel safe
    static sf::Color Edge() { return sf::Color(22, 13, 13); }
    static sf::Color Error() { return sf::Color(255, 104, 92); }
    static sf::Color Ok() { return sf::Color(120, 220, 130); }
    static sf::Color Balanced() { return sf::Color(96, 204, 116); }
    static sf::Color Warning() { return sf::Color(255, 158, 64); }
    static sf::Color Violation() { return sf::Color(255, 70, 70); }
    static sf::Color Visit() { return sf::Color(84, 176, 255); }
    static sf::Color Skipped() { return sf::Color(104, 106, 122); }
    static sf::Color Target() { return sf::Color(255, 200, 61); }
    // text colour that reads on top of a room / cell of this mark
    static sf::Color onMark(int m) { return (m == Mark::Hidden || m == Mark::Skipped) ? Text() : Ink(); }

    static sf::Color markColor(int m) {
        switch (m) {
            case Mark::Visited: return sf::Color(120, 160, 230);
            case Mark::Current: return Visit();
            case Mark::Target: return Target();
            case Mark::Skipped: return Skipped();
            case Mark::Selected: return sf::Color(196, 140, 255);
            case Mark::Done: return sf::Color(96, 204, 116);
            case Mark::Wrong: return Violation();
            case Mark::Result: return Target();
            case Mark::Balanced: return Balanced();
            case Mark::Warning: return Warning();
            case Mark::Violation: return Violation();
            case Mark::Hidden: return sf::Color(96, 66, 72);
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
