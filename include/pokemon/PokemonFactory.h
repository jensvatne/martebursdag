//claude: give pokemon
#pragma once
#include <optional>
#include <string>
#include "pokemon/Pokemon.h"

// Builds a fresh Pokémon of a species from the data file at the given level:
// Struggle at move index 0, then the last four moves of its learnset up to that level, and the EXP for that level. //claude: learnsets
// Returns nothing (and warns) if the species isn't in the data file.
std::optional<Pokemon> makePokemon(const std::string& species, int level);
//claude: give pokemon done
