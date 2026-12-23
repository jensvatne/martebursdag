//claude: give pokemon
#include "pokemon/PokemonFactory.h"
#include "pokemon/Pokemon_loader.h"
#include "move/Move_loader.h"
#include <iostream>
#include <vector>
#include <random> //claude: ivs evs natures

std::optional<Pokemon> makePokemon(const std::string& species, int level) {
    static const std::vector<Pokemon> dex = loadPokemon();
    static const std::vector<Move> movepool = loadMoves();

    for (const Pokemon& entry : dex) {
        if (entry.getName() != species) continue;

        Pokemon pokemon(entry.getName(), entry.getType1(), entry.getType2(), level, entry.getBaseStats(), {});
        pokemon.addMove(entry.getMoves()[0]); // Struggle, always at index 0

        // no learnsets yet: the same fixed moves as the test battle
        const std::vector<std::string> preset_moves = {"Tackle", "Flamethrower", "Thunderbolt", "Shadow Ball"};
        for (const std::string& name : preset_moves) {
            for (const Move& move : movepool) {
                if (move.getName() == name) pokemon.addMove(move);
            }
        }
        //claude: ivs evs natures
        // random IVs (0-31 each) and nature; EVs start at 0
        static std::mt19937 random{std::random_device{}()};
        std::uniform_int_distribution<int> roll_iv(0, max_iv);
        std::uniform_int_distribution<int> roll_nature(0, nature_count - 1);
        pokemon.setIVs({roll_iv(random), roll_iv(random), roll_iv(random), roll_iv(random), roll_iv(random), roll_iv(random)});
        pokemon.setNature(static_cast<Nature>(roll_nature(random)));
        //claude: ivs evs natures done
        return pokemon;
    }

    std::cerr << "species '" << species << "' is not in the Pokémon data file\n";
    return std::nullopt;
}
//claude: give pokemon done
