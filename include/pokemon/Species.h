//claude: species data
#pragma once
#include "misc/Type.h"
#include "pokemon/Stats.h"
#include <string>

enum class GrowthRate { Fast, MediumFast, MediumSlow, Slow, Erratic, Fluctuating };

// One line of data/test_pokemonv1.txt: everything that is the same for every Pokémon of a species.
struct SpeciesData {
    std::string name;
    Type type1 = Type::None;
    Type type2 = Type::None;
    BaseStats base{};
    GrowthRate growth_rate = GrowthRate::MediumFast;
    int exp_yield = 0;              // base EXP for beating it
    EVs ev_yield{};                 // EVs it gives when beaten
    int catch_rate = 0;             // 3-255, higher = easier
    double female_percent = 50.0;   // chance to be female; -1 = genderless
    double weight_kg = 0.0;         // used by Low Kick; 0 = unknown //claude: more moves
};

// The species with this name, or nullptr if it isn't in the data file.
// The file is read the first time this is called. Lines with only the old 9 columns get the defaults above.
const SpeciesData* findSpecies(const std::string& name);
//claude: species data done
