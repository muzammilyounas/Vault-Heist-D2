#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include "../model/Marks.h"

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
    // text colour that reads on top of a vertex of this mark
    static sf::Color onMark(int m) { return (m == Mark::Rejected || m == Mark::Selected) ? Text() : Ink(); }

    // Section 6.3 colour code: grey unused, gold current, blue frontier, teal visited, green accepted, red rejected.
    // Selected (purple) and the two colour groups (orange / sky) are extra roles for the player-driven missions.
    static sf::Color markColor(int m) {
        switch (m) {
            case Mark::Current: return Gold();
            case Mark::Frontier: return sf::Color(84, 164, 255);
            case Mark::Visited: return sf::Color(64, 176, 168);
            case Mark::Accepted: return sf::Color(96, 204, 116);
            case Mark::Rejected: return sf::Color(236, 76, 70);
            case Mark::Selected: return sf::Color(184, 132, 244);
            case Mark::GroupA: return sf::Color(255, 150, 60);
            case Mark::GroupB: return sf::Color(120, 210, 250);
            default: return sf::Color(150, 154, 168);
        }
    }
    // second, non-colour cue: a glyph chip next to the vertex / edge label (the symbols font has all of these)
    static std::string markGlyph(int m) {
        switch (m) {
            case Mark::Current: return "\xE2\x96\xB6";    // play triangle
            case Mark::Frontier: return "\xE2\x97\x8B";   // hollow circle
            case Mark::Visited: return "\xE2\x97\x8F";    // filled circle
            case Mark::Accepted: return "\xE2\x9C\x93";   // check mark
            case Mark::Rejected: return "\xE2\x9C\x97";   // cross
            case Mark::Selected: return "\xE2\x97\x86";   // diamond
            case Mark::GroupA: return "A";
            case Mark::GroupB: return "B";
            default: return "";
        }
    }
    static const char* markWord(int m) {
        switch (m) {
            case Mark::None: return "unused";
            case Mark::Current: return "current";
            case Mark::Frontier: return "frontier";
            case Mark::Visited: return "visited";
            case Mark::Accepted: return "accepted";
            case Mark::Rejected: return "rejected";
            case Mark::Selected: return "selected";
            case Mark::GroupA: return "group A";
            case Mark::GroupB: return "group B";
            default: return "";
        }
    }
};
