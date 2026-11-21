#pragma once
#include <string>

// ---------------------------------------------------------------------------
// Cheat codes: a development / testing aid. They are typed (case-insensitive) on the main menu, the campaign map or during a
// level. Codes are named int constants (the course forbids enums); the strings live in inline functions (no globals).
//
//   OPENALL   unlock all 20 campaign levels for this session (menu / map / level)
//   GHOSTMODE no alarm increases for 30 s (steps, penalties, guard ticks, shrinking capacity)       [in a level]
//   TIMEFREEZE every level timer stops for 30 s (guard ticks, shrinking capacity, Endless deliveries) [in a level]
//   MASTERKEY every locked feature of the current level opens (hints and autopilot in the boss, Heap Sort autopilot)
//   TREASUREEYE hidden values are revealed and the correct next target is highlighted for the whole level
//
// Rules (from the user's brief): GHOSTMODE and TIMEFREEZE are temporary (30 s) and then have a 30 s cooldown; every
// in-level cheat marks the level as "cheated": it earns at most 1 star and an Endless run cannot enter the leaderboard.
// ---------------------------------------------------------------------------
struct CheatCode {
    static constexpr int OpenAll = 0, Ghost = 1, Master = 2, Eye = 3, Freeze = 4, Count = 5;
};

struct CheatInfo {
    static constexpr double kDuration = 30.0;   // seconds a temporary cheat lasts
    static constexpr double kCooldown = 30.0;   // seconds after it ends before it can be used again
    static const char* code(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "OPENALL";
            case CheatCode::Ghost: return "GHOSTMODE";
            case CheatCode::Master: return "MASTERKEY";
            case CheatCode::Eye: return "TREASUREEYE";
            default: return "TIMEFREEZE";
        }
    }
    static const char* title(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "ALL LEVELS UNLOCKED";
            case CheatCode::Ghost: return "GHOST MODE";
            case CheatCode::Master: return "MASTER KEY";
            case CheatCode::Eye: return "TREASURE EYE";
            default: return "TIME FROZEN";
        }
    }
    static const char* subtitle(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "Every level is open - pick any level on the map";
            case CheatCode::Ghost: return "The guards cannot see you: no alarm for 30 seconds";
            case CheatCode::Master: return "Every locked feature of this level is open";
            case CheatCode::Eye: return "Hidden values revealed, the next target is highlighted";
            default: return "Every timer is stopped for 30 seconds";
        }
    }
    // text of the Cmd+Q cheat list: where the code can be typed, and what it does
    static const char* where(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "Type it on the main menu, the campaign map or inside a level";
            case CheatCode::Ghost: return "Type it while playing a level";
            case CheatCode::Master: return "Type it while playing a level";
            case CheatCode::Eye: return "Type it while playing a level";
            default: return "Type it while playing a level";
        }
    }
    static const char* effect(int c) {
        switch (c) {
            case CheatCode::OpenAll: return "Unlocks all 20 levels until you quit. Never wins a level for you and never changes your save.";
            case CheatCode::Ghost: return "30 seconds with no alarm increase (steps, penalties, guard ticks). Then a 30 second cooldown.";
            case CheatCode::Master: return "Opens every locked feature of the level: Hint and autopilot in the boss, Heap Sort autopilot.";
            case CheatCode::Eye: return "For the whole level: hidden values are shown and the correct next target gets a gold ring.";
            default: return "30 seconds with every timer stopped (guards, shrinking capacity, deliveries). Then a 30 second cooldown.";
        }
    }
    static bool temporary(int c) { return c == CheatCode::Ghost || c == CheatCode::Freeze; }
};

// What the active cheats currently do to one level. Copied with the level (undo snapshots), so the screen
// re-applies it after an undo (see Level::restoreCheat).
struct CheatEffects {
    double ghostLeft = 0;    // seconds of ghost mode left
    double freezeLeft = 0;   // seconds of time freeze left
    bool eye = false;        // treasure eye on for this level
    bool master = false;     // master key on for this level
    bool used = false;       // any in-level cheat was used: at most 1 star, no leaderboard entry
};
