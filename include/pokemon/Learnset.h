//claude: learnsets
#pragma once
#include "move/Move.h"
#include <string>
#include <vector>

class Pokemon;

struct LearnsetEntry {
    int level = 1;
    std::string move;   // name as in data/test_movesv2.txt
};

// The species' level-up moves from data/learnsets.txt, in file order; empty if it has none.
// The file is read the first time this is called.
const std::vector<LearnsetEntry>& learnsetFor(const std::string& species);

// the moves the species learns exactly at this level
std::vector<std::string> movesLearnedAt(const std::string& species, int level);

// What a fresh Pokémon of this species at this level knows (Fire Red's rule): go through the learnset
// up to the level, skip moves it already knows, and when a fifth move comes the oldest one goes.
std::vector<std::string> startingMoves(const std::string& species, int level);

// the move with this name from data/test_movesv2.txt, or nullptr
const Move* findMove(const std::string& name);

// Teaches the Pokémon the moves its species learns at this level and returns the messages to show.
// With four moves already it doesn't learn the new one yet (there's no "forget a move" menu).
std::vector<std::string> learnLevelUpMoves(Pokemon& pokemon, int level);
//claude: learnsets done
