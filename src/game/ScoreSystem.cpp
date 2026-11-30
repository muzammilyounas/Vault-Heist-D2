#include "ScoreSystem.h"

int ScoreState::stars(bool completed) const {
    if (!completed || exhausted()) return 0;
    if (assisted || cheated) return 1;
    if (routeLevel) {
        if (mistakes == 0 && routeCost <= optimal) return 3;
        if (routeCost * 4 <= optimal * 5 && mistakes <= 1) return 2;         // routeCost <= 1.25 x optimal
        return 1;
    }
    if (mistakes == 0) return 3;
    if (mistakes == 1) return 2;
    return 1;
}
