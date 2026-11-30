#pragma once
#include "../core/Algo.h"
#include "../core/Box.h"
#include <string>

// ---------------------------------------------------------------------------
// Heat meter and stars (Sections 2.2 and 2.3).  Heat is a lightweight GAMEPLAY mechanic; it does not measure algorithmic complexity.
//
//   route levels (non-negative travel costs):  heat rises with the travel cost of every edge the player uses, and with every
//                                              mistake.  Heat capacity = ceil(1.5 x reference optimal cost) + 2.
//   selection levels (MST, traversal, bipartite, flow ...): heat only rises by the predefined mistake penalty.  The capacity is a
//                                              fixed budget stored in the level file - the route formula is NOT used there.
//   Bellman-Ford: the algorithmic edge weights are never touched; heat uses the non-negative mistake penalty only.
//
//   stars:  3 = valid optimal result without mistakes
//           2 = (route levels) within 1.25 x the reference cost with at most one mistake;  (other levels) exactly one mistake
//           1 = valid completion before the heat budget is used up
//           0 = invalid result or heat budget exhausted (restart allowed)
//   Using a cheat code (Cheats.h) caps the mission at 1 star as well.
//   Letting the game perform steps (Step / Run buttons) is an ASSIST: such a level is capped at 1 star.
// ---------------------------------------------------------------------------
struct ScoreState {
    bool routeLevel = false;
    int optimal = 0;              // reference optimal route cost (route levels)
    int capacity = 10;            // heat capacity
    int heat = 0;
    int mistakes = 0;
    int penalty = 2;              // heat added by one mistake
    int routeCost = 0;            // total travel cost of the route the player took
    bool assisted = false;
    bool cheated = false;         // a cheat code was used in this mission: at most 1 star (see Cheats.h)
    double ghostLeft = 0.0;       // GHOSTMODE: seconds during which the heat meter does not rise

    static int routeCapacity(int optimalCost) { return (3 * optimalCost + 1) / 2 + 2; }     // ceil(1.5 * cost) + 2
    void setRoute(int optimalCost) { routeLevel = true; optimal = optimalCost; capacity = routeCapacity(optimalCost); }
    void setBudget(int cap, int mistakePenalty) { routeLevel = false; capacity = cap; penalty = mistakePenalty; }
    void addMistake() { ++mistakes; if (ghostLeft <= 0.0) heat += penalty; }
    void travel(int cost) { routeCost += cost; if (ghostLeft <= 0.0) heat += cost; }
    void tickCheats(double dt) { ghostLeft = ghostLeft > dt ? ghostLeft - dt : 0.0; }             // cost is never negative
    bool exhausted() const { return heat >= capacity; }
    int stars(bool completed) const;
};
