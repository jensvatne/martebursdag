//claude: exp
#pragma once
#include "pokemon/Pokemon.h"
#include "pokemon/Species.h"
#include <vector>

constexpr int max_level = 100;

// total EXP a Pokémon with this growth rate has when it reaches the level (Gen 3 formulas; level 1 = 0)
int expForLevel(GrowthRate rate, int level);

// the growth rate of the Pokémon's species (MediumFast if the species isn't in the data file)
GrowthRate growthRateOf(const Pokemon& pokemon);

// EXP for beating this Pokémon (Gen 3): exp yield * its level / 7, times 1.5 in a trainer battle; at least 1
int expReward(const Pokemon& defeated, bool trainer_battle);

// Adds EXP and levels the Pokémon up as far as it reaches (max level 100; stats are recalculated
// at every level, keeping the HP lost). Returns each new level, in order.
std::vector<int> gainExp(Pokemon& pokemon, int amount);

// how far it is through its current level, 0-1 (for the EXP bar); 0 at level 100
float expProgress(const Pokemon& pokemon);
//claude: exp done
