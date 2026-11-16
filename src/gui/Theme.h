#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../game/Level.h"

// ---------------------------------------------------------------------------
// Theme: fantasy-vault colours + the colour code from Section 6.3.
// Colour is never the only signal: every Mark also has a glyph and a word.
// ---------------------------------------------------------------------------
namespace Theme {
    const sf::Color Background(18, 20, 30);
    const sf::Color Panel(30, 33, 48);
    const sf::Color PanelEdge(70, 64, 46);
    const sf::Color Text(232, 226, 210);
    const sf::Color Dim(140, 138, 130);
    const sf::Color Gold(222, 180, 70);
    const sf::Color Room(52, 58, 82);
    const sf::Color Edge(120, 112, 90);
    const sf::Color Error(230, 90, 80);
    const sf::Color Ok(110, 200, 120);

    // Section 6.3 colour code
    const sf::Color Balanced(80, 190, 110);     // green
    const sf::Color Warning(230, 200, 70);      // yellow
    const sf::Color Violation(220, 70, 70);     // red
    const sf::Color Visit(80, 150, 240);        // blue - current visit
    const sf::Color Skipped(95, 95, 100);       // grey - pruned
    const sf::Color Target(222, 180, 70);       // gold

    inline sf::Color markColor(Mark m) {
        switch (m) {
            case Mark::Visited: return sf::Color(70, 110, 170);
            case Mark::Current: return Visit;
            case Mark::Target: return Target;
            case Mark::Skipped: return Skipped;
            case Mark::Selected: return sf::Color(170, 110, 220);
            case Mark::Done: return sf::Color(60, 140, 90);
            case Mark::Wrong: return Violation;
            case Mark::Result: return Target;
            case Mark::Balanced: return Balanced;
            case Mark::Warning: return Warning;
            case Mark::Violation: return Violation;
            case Mark::Hidden: return sf::Color(40, 42, 56);
            default: return Room;
        }
    }
    // glyph drawn at the top-right of a room (non-colour signal)
    inline std::string markGlyph(Mark m) {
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
    inline const char* markWord(Mark m) {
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
}
