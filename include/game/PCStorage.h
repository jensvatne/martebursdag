//claude: pc
#pragma once
#include "pokemon/Pokemon.h"
#include <array>
#include <optional>
#include <string>
#include <vector>

// Bill's PC, Fire Red style: Pokémon that don't fit in the party wait here, in boxes of 30 slots.
// The boxes keep their own copies (HP, PP and status stay as they were when the Pokémon went in).
class PCStorage {
    public:
        static constexpr int box_count = 8;
        static constexpr int box_size = 30;    // 6 columns x 5 rows

        std::string boxName(int box) const;                         // "BOKS 1" ...
        const std::optional<Pokemon>& slot(int box, int index) const;
        std::optional<Pokemon> take(int box, int index);            // empties the slot; nothing if it was empty
        int count(int box) const;                                   // Pokémon in that box
        // puts it in the first free slot, trying start_box first and then the next boxes;
        // returns the box it went into, or -1 (nothing stored) if every box is full
        int deposit(const Pokemon& pokemon, int start_box = 0);
        bool put(int box, int index, const Pokemon& pokemon);       // into that exact slot (loading a save); false if taken or out of range

        int currentBox() const { return m_current_box; }           // the box the PC opens on (the last one looked at)
        void setCurrentBox(int box);

    private:
        // on the heap (a vector): 240 Pokémon are too big for the browser build's small stack
        std::vector<std::array<std::optional<Pokemon>, box_size>> m_boxes = std::vector<std::array<std::optional<Pokemon>, box_size>>(box_count);
        int m_current_box = 0;
};
//claude: pc done
