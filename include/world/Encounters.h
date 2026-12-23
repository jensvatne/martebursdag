//claude: encounters
#pragma once
#include <map>
#include <optional>
#include <random>
#include <string>
#include <vector>
#include "pokemon/Pokemon.h"

// one Pokémon that can show up in a map's tall grass
struct EncounterEntry {
    std::string species;    // name as in the Pokémon data file
    int min_level = 1;
    int max_level = 1;
    int weight = 1;         // relative chance against the other entries of the table
};

// everything that lives in one map's tall grass
struct EncounterTable {
    int rate = 10;                      // percent chance of a battle per step in tall grass
    std::vector<EncounterEntry> entries;
};

// table name (the map's "encounters" property) -> its table
using EncounterTables = std::map<std::string, EncounterTable>;

// Reads the encounter file: "[name]" starts a table, "rate = N" sets its chance per step,
// and every "Species, min level, max level, weight" line adds an entry.
// Lines starting with '#' are comments. Warns and returns no tables if the file can't be opened.
EncounterTables loadEncounters(const std::string& path);

// One step in tall grass: rolls the table's rate, and on a hit picks an entry by weight and a level in its range.
// Returns the wild Pokémon, or nothing if no battle starts (or the species isn't in the data file).
std::optional<Pokemon> rollEncounter(const EncounterTable& table, std::mt19937& generator);
//claude: encounters done
