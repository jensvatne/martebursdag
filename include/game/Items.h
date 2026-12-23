//claude: medicine
#pragma once
#include "pokemon/Pokemon.h"
#include <optional>
#include <string>
#include <vector>

// What every item does, in one place, so the bag, the battle and the Mart agree.
// Pokéball/Potion names are in game/Inventory.h; itemPrice() there reads the prices from this table.

inline const std::string antidote_item = "Motgift";
inline const std::string burn_heal_item = "Brennsalve";
inline const std::string awakening_item = "Oppvåkning";
inline const std::string parlyz_heal_item = "Lammelsesmedisin";
inline const std::string ice_heal_item = "Ismedisin";
inline const std::string full_heal_item = "Universalmedisin";
inline const std::string super_potion_item = "Super Potion";
inline const std::string hyper_potion_item = "Hyper Potion";
inline const std::string max_potion_item = "Maks Potion";
inline const std::string full_restore_item = "Full Restore";
inline const std::string revive_item = "Gjenoppliver";
inline const std::string ether_item = "Eter";
inline const std::string max_ether_item = "Maks eter";

struct ItemData {
    std::string name;
    int price;                  // in a Mart; 0 = not sold
    std::string icon;           // file name in assets/sprites/items/ (without .png)
    std::string description;    // short text for the Mart, like Fire Red's
};

const ItemData* findItem(const std::string& item);     // nullptr for an unknown item
std::string itemIconPath(const std::string& item);     // "" if the item has no icon
std::string itemDescription(const std::string& item);  // "" if there is none
const std::vector<std::string>& medicineItems();       // every medicine, in Mart order

bool isMedicine(const std::string& item);       // can be used on a Pokémon
bool itemNeedsMove(const std::string& item);    // Ether / Max Ether: a move must be picked too
bool isReviveItem(const std::string& item);     // only works on fainted Pokémon

// Uses a medicine on the Pokémon (move_index = which move, for Ether; Struggle at 0 doesn't count).
// Returns the Norwegian text to show, or nothing (and the Pokémon is untouched) if it has no effect.
std::optional<std::string> applyItem(const std::string& item, Pokemon& pokemon, int move_index = -1);
// whether applyItem would do something; for Ether with move_index -1: on any move
bool itemHasEffect(const std::string& item, const Pokemon& pokemon, int move_index = -1);

inline const std::string no_effect_text = "Det vil ikke ha noen virkning.";
//claude: medicine done
