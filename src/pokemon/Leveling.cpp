//claude: exp
#include "pokemon/Leveling.h"
#include <algorithm>

int expForLevel(GrowthRate rate, int level) {
    if (level <= 1) return 0;
    const long long n = std::min(level, max_level);
    const long long cube = n * n * n;

    long long exp = cube;
    switch (rate) {
        case GrowthRate::Fast:       exp = 4 * cube / 5; break;
        case GrowthRate::MediumFast: exp = cube; break;
        case GrowthRate::MediumSlow: exp = 6 * cube / 5 - 15 * n * n + 100 * n - 140; break;
        case GrowthRate::Slow:       exp = 5 * cube / 4; break;
        case GrowthRate::Erratic:
            if (n <= 50)      exp = cube * (100 - n) / 50;
            else if (n <= 68) exp = cube * (150 - n) / 100;
            else if (n <= 98) exp = cube * ((1911 - 10 * n) / 3) / 500;
            else              exp = cube * (160 - n) / 100;
            break;
        case GrowthRate::Fluctuating:
            if (n <= 15)      exp = cube * ((n + 1) / 3 + 24) / 50;
            else if (n <= 36) exp = cube * (n + 14) / 50;
            else              exp = cube * (n / 2 + 32) / 50;
            break;
    }
    return static_cast<int>(std::max(exp, 0LL));
}

GrowthRate growthRateOf(const Pokemon& pokemon) {
    const SpeciesData* species = findSpecies(pokemon.getSpecies());
    return species ? species->growth_rate : GrowthRate::MediumFast;
}

int expReward(const Pokemon& defeated, bool trainer_battle) {
    const SpeciesData* species = findSpecies(defeated.getSpecies());
    const int yield = species ? species->exp_yield : 0;

    int exp = yield * defeated.getLevel() / 7;
    if (trainer_battle) exp = exp * 3 / 2;
    exp = exp * 3 / 2; //claude: faster leveling (all EXP x1.5, user's choice 2026-12-23)
    return std::max(exp, 1);
}

std::vector<int> gainExp(Pokemon& pokemon, int amount) {
    std::vector<int> new_levels;
    const GrowthRate rate = growthRateOf(pokemon);

    // a Pokémon made without EXP (e.g. the debug battle) starts at the bottom of its level
    if (pokemon.getExp() < expForLevel(rate, pokemon.getLevel())) pokemon.setExp(expForLevel(rate, pokemon.getLevel()));
    if (pokemon.getLevel() >= max_level) return new_levels;

    pokemon.setExp(std::min(pokemon.getExp() + std::max(amount, 0), expForLevel(rate, max_level)));
    while (pokemon.getLevel() < max_level && pokemon.getExp() >= expForLevel(rate, pokemon.getLevel() + 1)) {
        pokemon.setLevel(pokemon.getLevel() + 1);
        new_levels.push_back(pokemon.getLevel());
    }
    return new_levels;
}

float expProgress(const Pokemon& pokemon) {
    if (pokemon.getLevel() >= max_level) return 0.f;
    const GrowthRate rate = growthRateOf(pokemon);
    const int start = expForLevel(rate, pokemon.getLevel());
    const int next = expForLevel(rate, pokemon.getLevel() + 1);
    if (next <= start) return 0.f;
    return std::clamp(static_cast<float>(pokemon.getExp() - start) / static_cast<float>(next - start), 0.f, 1.f);
}
//claude: exp done
