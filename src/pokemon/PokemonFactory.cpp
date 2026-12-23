//claude: give pokemon
#include "pokemon/PokemonFactory.h"
#include "pokemon/Pokemon_loader.h"
#include "move/Move_loader.h"
#include <iostream>
#include <vector>
#include <random> //claude: ivs evs natures
#include "pokemon/Learnset.h" //claude: learnsets
#include "pokemon/Leveling.h" //claude: exp

std::optional<Pokemon> makePokemon(const std::string& species, int level) {
    static const std::vector<Pokemon> dex = loadPokemon();

    for (const Pokemon& entry : dex) {
        if (entry.getName() != species) continue;

        Pokemon pokemon(entry.getName(), entry.getType1(), entry.getType2(), level, entry.getBaseStats(), {});
        pokemon.addMove(entry.getMoves()[0]); // Struggle, always at index 0

        //claude: learnsets (replaces the four fixed test moves)
        // the last four moves of its learnset up to this level (Abra and Ditto have none the engine supports)
        for (const std::string& name : startingMoves(entry.getName(), level)) {
            if (const Move* move = findMove(name)) pokemon.addMove(*move);
        }
        pokemon.setExp(expForLevel(growthRateOf(pokemon), level)); //claude: exp (at the start of its level)
        //claude: learnsets done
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
