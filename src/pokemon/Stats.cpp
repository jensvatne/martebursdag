#include "pokemon/Stats.h"

double stageToMultiplier (int stage) {
    int positiveStage = 0;
    int negativeStage = 0;

    if (stage > 0) positiveStage = stage;
    if (stage < 0) negativeStage = stage;

    double numerator = 2.0 + static_cast<double>(positiveStage);
    double denominator = 2.0 - static_cast<double>(negativeStage);

    return numerator/denominator;
}

//claude: ivs evs natures
int applyNature(int value, Nature nature, NatureStat stat) {
    const int index = static_cast<int>(nature);
    const int raised = index / 5;
    const int lowered = index % 5;
    if (raised == lowered) return value; // neutral nature

    const int which = static_cast<int>(stat);
    if (which == raised) return value * 11 / 10;
    if (which == lowered) return value * 9 / 10;
    return value;
}
//claude: ivs evs natures done
