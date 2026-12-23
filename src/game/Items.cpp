//claude: medicine
#include "game/Items.h"
#include "game/Inventory.h"
#include <algorithm>

namespace {
    const std::vector<ItemData> item_table = {
        {pokeball_item, 200, "pokeball", "En ball som kastes på ville Pokémon for å fange dem."},
        {potion_item, 300, "potion", "Gir en Pokémon 20 HP tilbake."},
        {super_potion_item, 700, "super_potion", "Gir en Pokémon 50 HP tilbake."},
        {hyper_potion_item, 1200, "hyper_potion", "Gir en Pokémon 200 HP tilbake."},
        {max_potion_item, 2500, "max_potion", "Gir en Pokémon all HP tilbake."},
        {full_restore_item, 3000, "full_restore", "Gir all HP tilbake og kurerer alle plager."},
        {antidote_item, 100, "antidote", "Kurerer en forgiftet Pokémon."},
        {burn_heal_item, 250, "burn_heal", "Leger brannskader på en Pokémon."},
        {ice_heal_item, 250, "ice_heal", "Tiner opp en frossen Pokémon."},
        {awakening_item, 250, "awakening", "Vekker en sovende Pokémon."},
        {parlyz_heal_item, 200, "parlyz_heal", "Kurerer en lammet Pokémon."},
        {full_heal_item, 600, "full_heal", "Kurerer alle plager på en Pokémon."},
        {revive_item, 1500, "revive", "Vekker en besvimt Pokémon med halv HP."},
        {ether_item, 1200, "ether", "Gir 10 PP tilbake til ett trekk."},
        {max_ether_item, 2000, "max_ether", "Gir all PP tilbake til ett trekk."},
    };

    // HP an item heals (-1 = all, 0 = none)
    int healAmount(const std::string& item) {
        if (item == potion_item) return 20;
        if (item == super_potion_item) return 50;
        if (item == hyper_potion_item) return 200;
        if (item == max_potion_item || item == full_restore_item) return -1;
        return 0;
    }

    // whether the item cures this status (Full Heal / Full Restore cure all of them)
    bool curesStatus(const std::string& item, Status status) {
        if (status == Status::None) return false;
        if (item == full_heal_item || item == full_restore_item) return true;
        if (item == antidote_item) return status == Status::Poisoned || status == Status::Toxic;
        if (item == burn_heal_item) return status == Status::Burned;
        if (item == ice_heal_item) return status == Status::Frozen;
        if (item == awakening_item) return status == Status::Asleep;
        if (item == parlyz_heal_item) return status == Status::Paralyzed;
        return false;
    }

    bool curesConfusion(const std::string& item) {
        return item == full_heal_item || item == full_restore_item;
    }

    std::string curedText(const std::string& name, Status status) {
        switch (status) {
            case Status::Poisoned:
            case Status::Toxic: return name + " ble kurert for giften.";
            case Status::Burned: return name + " ble kurert for brannskaden.";
            case Status::Frozen: return name + " tinte opp.";
            case Status::Asleep: return name + " våknet.";
            case Status::Paralyzed: return name + " ble kurert for lammelsen.";
            default: return name + " ble frisk igjen.";
        }
    }

    void clearStatus(Pokemon& pokemon) {
        pokemon.setStatus(Status::None);
        pokemon.setToxicCounter(0);
        pokemon.setSleepCounter(0);
    }
}

const ItemData* findItem(const std::string& item) {
    const auto found = std::find_if(item_table.begin(), item_table.end(), [&](const ItemData& data) { return data.name == item; });
    return found == item_table.end() ? nullptr : &*found;
}

std::string itemIconPath(const std::string& item) {
    const ItemData* data = findItem(item);
    return data ? "assets/sprites/items/" + data->icon + ".png" : "";
}

std::string itemDescription(const std::string& item) {
    const ItemData* data = findItem(item);
    return data ? data->description : "";
}

const std::vector<std::string>& medicineItems() {
    static const std::vector<std::string> items = [] {
        std::vector<std::string> names;
        for (const ItemData& data : item_table) if (data.name != pokeball_item) names.push_back(data.name);
        return names;
    }();
    return items;
}

bool isMedicine(const std::string& item) {
    return item != pokeball_item && findItem(item) != nullptr;
}

bool itemNeedsMove(const std::string& item) {
    return item == ether_item || item == max_ether_item;
}

bool isReviveItem(const std::string& item) {
    return item == revive_item;
}

std::optional<std::string> applyItem(const std::string& item, Pokemon& pokemon, int move_index) {
    if (!isMedicine(item)) return std::nullopt;
    const std::string name = pokemon.getName();
    const int max_hp = pokemon.getCalculatedStats().hp;

    if (isReviveItem(item)) {
        if (!pokemon.hasFainted()) return std::nullopt;
        clearStatus(pokemon);
        pokemon.healDamage(std::max(1, max_hp / 2));
        return name + " fikk kreftene tilbake!";
    }
    if (pokemon.hasFainted()) return std::nullopt;

    if (itemNeedsMove(item)) {
        const int count = static_cast<int>(pokemon.getMoves().size());
        if (move_index < 1 || move_index >= count) return std::nullopt;
        Move& move = pokemon.getMove(move_index);
        if (move.getCurrPP() >= move.getMaxPP()) return std::nullopt;
        const int add = item == max_ether_item ? move.getMaxPP() : 10;
        for (int i = 0; i < add && move.getCurrPP() < move.getMaxPP(); i++) move.unUse();
        return "PP-en til " + move.getName() + " ble fylt opp.";
    }

    const int heal = healAmount(item);
    const Status status = pokemon.getStatus();
    const bool can_heal = heal != 0 && pokemon.getCurrHP() < max_hp;
    const bool can_cure = curesStatus(item, status);
    const bool can_unconfuse = curesConfusion(item) && pokemon.getIsConfused();
    if (!can_heal && !can_cure && !can_unconfuse) return std::nullopt;

    if (can_cure) clearStatus(pokemon);
    if (can_unconfuse) {
        pokemon.setIsConfused(false);
        pokemon.setConfuisionCounter(0);
    }
    if (can_heal) {
        const int before = pokemon.getCurrHP();
        pokemon.healDamage(heal < 0 ? max_hp : heal);
        return name + " fikk tilbake " + std::to_string(pokemon.getCurrHP() - before) + " HP.";
    }
    return can_cure ? curedText(name, status) : name + " ble frisk igjen.";
}

bool itemHasEffect(const std::string& item, const Pokemon& pokemon, int move_index) {
    if (itemNeedsMove(item) && move_index < 0) {
        const int count = static_cast<int>(pokemon.getMoves().size());
        for (int i = 1; i < count; i++) if (itemHasEffect(item, pokemon, i)) return true;
        return false;
    }
    Pokemon copy = pokemon;
    return applyItem(item, copy, move_index).has_value();
}
//claude: medicine done
