//claude: trainers
#pragma once
#include <map>
#include <string>
#include <vector>

// one Pokémon on a trainer's team
struct TrainerPokemon {
    std::string species;    // name as in the Pokémon data file
    int level = 1;
};

struct TrainerData {
    std::string name;                   // shown in battle: "<name> vil kjempe!"
    std::vector<TrainerPokemon> team;   // sent out in this order
    std::string music = "battle";       // battle song (data/music.txt ids), from an optional "music = ..." line //claude: music
};

// trainer id (an NPC's "trainer" property, or the argument of the battle script command) -> its data
using TrainerTable = std::map<std::string, TrainerData>;

// Reads the trainer file: "[id]" starts a trainer, "name = ..." sets the name shown in battle,
// and every "Species, level" line adds a Pokémon to the team.
// Lines starting with '#' are comments. Warns and returns no trainers if the file can't be opened.
TrainerTable loadTrainers(const std::string& path);

// the flag set when the player beats this trainer
std::string beatenFlag(const std::string& trainer_id);
//claude: trainers done
