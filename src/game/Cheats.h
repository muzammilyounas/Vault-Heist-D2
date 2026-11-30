#pragma once
#include <string>

// ---------------------------------------------------------------------------
// Cheat codes: a testing / fun aid, typed (any case) on the main menu, the campaign map or during a mission.  Named int constants (the course
// forbids enums); the strings live in functions (no global tables).
//
//   OPENALL    every mission is open until the game closes (never wins a mission for you, never edits the save)      [menu / map / mission]
//   GHOSTMODE  the heat meter does not rise for 30 seconds                                                          [mission]
//   SMOKEBOMB  the heat meter drops back to zero (once per mission)                                                [mission]
//   ENDING     plays the finale comic and the credits right away (to see the ending without finishing the campaign)   [anywhere]
//
// Using GHOSTMODE or SMOKEBOMB marks the mission as "cheated": the Validator still has to accept the answer, but the mission earns at most 1 star.
// OPENALL only opens the doors; the stars still have to be earned.
// ---------------------------------------------------------------------------
struct CheatCode {
    static constexpr int OpenAll = 0, Ghost = 1, Smoke = 2, Ending = 3, Count = 4;
};

struct CheatInfo {
    static constexpr double kGhostSeconds = 30.0;
    static const char* code(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "OPENALL";
            case CheatCode::Ghost: return "GHOSTMODE";
            case CheatCode::Smoke: return "SMOKEBOMB";
            default: return "ENDING";
        }
    }
    static const char* title(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "ALL ROADS OPEN";
            case CheatCode::Ghost: return "GHOST MODE";
            case CheatCode::Smoke: return "SMOKE BOMB";
            default: return "THE ENDING";
        }
    }
    static const char* subtitle(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "Every mission on the map is open";
            case CheatCode::Ghost: return "The guards lose Bob: no heat for 30 seconds";
            case CheatCode::Smoke: return "Bob vanishes in smoke: the heat meter is back to zero";
            default: return "Roll the finale and the credits";
        }
    }
    static const char* where(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "Type it on the main menu, the campaign map or inside a mission";
            case CheatCode::Ending: return "Type it on the main menu, the campaign map or inside a mission";
            default: return "Type it while playing a mission";
        }
    }
    static const char* effect(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "Opens all 10 missions until you quit. It never wins a mission for you and never changes your save.";
            case CheatCode::Ghost: return "30 seconds in which neither travel costs nor mistakes raise the heat. The mission then earns at most 1 star.";
            case CheatCode::Smoke: return "Resets the heat meter to zero, once per mission. The mission then earns at most 1 star.";
            default: return "Plays the finale comic and the credits at once, so you can see the ending of the story. It changes nothing in your save (a mission you are playing is abandoned).";
        }
    }
    static bool inMissionOnly(int c) { return c == CheatCode::Ghost || c == CheatCode::Smoke; }
};
