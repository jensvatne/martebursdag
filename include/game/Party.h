//claude: party
#pragma once
#include "pokemon/Pokemon.h"
#include <cstddef>
#include <vector>

// The player's team: up to 6 Pokémon. Index 0 is the lead.
// The party keeps its own copies, so changes made through get() (HP, PP) stay.
class Party {
    public:
        static constexpr std::size_t max_size = 6;

        bool add(const Pokemon& pokemon);       // false if the party is already full

        std::size_t size() const;
        bool isEmpty() const;
        bool isFull() const;

        Pokemon& get(std::size_t index);        // throws if the index is out of range
        const Pokemon& get(std::size_t index) const;

        int firstAbleIndex() const;             // first Pokémon that hasn't fainted; -1 if there is none
        Pokemon remove(std::size_t index);      // takes it out of the party (the ones after it move up); throws if out of range //claude: pc
        int ableCount() const;                  // how many haven't fainted //claude: pc
        void healAll();                         // full HP and PP, no status (after a lost battle; later the Pokémon Center) //claude: trainers

    private:
        std::vector<Pokemon> m_pokemon;
};
//claude: party done
