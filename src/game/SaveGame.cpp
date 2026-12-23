//claude: save game
#include "game/SaveGame.h"
#include "pokemon/Learnset.h"
#include "pokemon/PokemonFactory.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

// File format (one thing per line; names come last on their line, so they may contain spaces):
//   martebursdag-save 1
//   map maps/by_1.tmx
//   pos 12 8 up
//   winter 0
//   respawn maps/pokemon_center_by_1.tmx 7 4 up      (or: respawn none)
//   money 1340
//   flag met_professor
//   item 7 Pokéball
//   pokemon Charmander          (then the Pokémon's lines, ending with "end")
//   nick Flammy
//   level 14
//   exp 2850
//   hp 38
//   status 0 0 0                (Status value, sleep counter, toxic counter)
//   nature 3
//   ivs 21 8 30 14 3 27         (hp attack defence spattack spdefence speed)
//   evs 40 12 0 6 0 30
//   move 22 Ember               (current PP, then the name; Struggle isn't saved)
//   end
//   pcbox 2                     (the box the PC opens on) //claude: pc
//   box 0 4                     (box, slot: the next pokemon block is in the PC, not the party) //claude: pc

namespace {
    const std::string save_dir = "save";
    const std::string save_path = "save/save.txt";
    const std::string header = "martebursdag-save 1";

    std::string directionName(direction d) {
        switch (d) {
            case UP: return "up";
            case LEFT: return "left";
            case RIGHT: return "right";
            default: return "down";
        }
    }

    direction directionFromName(const std::string& name) {
        if (name == "up") return UP;
        if (name == "left") return LEFT;
        if (name == "right") return RIGHT;
        return DOWN;
    }

    // the rest of the line after the first word, without the separating space
    std::string restOfLine(const std::string& line) {
        const std::size_t space = line.find(' ');
        return space == std::string::npos ? "" : line.substr(space + 1);
    }

    void writePokemon(std::ostream& out, const Pokemon& pokemon) {
        out << "pokemon " << pokemon.getSpecies() << "\n";
        out << "nick " << pokemon.getName() << "\n";
        out << "level " << pokemon.getLevel() << "\n";
        out << "exp " << pokemon.getExp() << "\n";
        out << "hp " << pokemon.getCurrHP() << "\n";
        out << "status " << static_cast<int>(pokemon.getStatus()) << " " << pokemon.getSleepCounter() << " " << pokemon.getToxicCounter() << "\n";
        out << "nature " << static_cast<int>(pokemon.getNature()) << "\n";
        const IVs iv = pokemon.getIVs();
        out << "ivs " << iv.hp << " " << iv.attack << " " << iv.defence << " " << iv.spAttack << " " << iv.spDefence << " " << iv.speed << "\n";
        const EVs ev = pokemon.getEVs();
        out << "evs " << ev.hp << " " << ev.attack << " " << ev.defence << " " << ev.spAttack << " " << ev.spDefence << " " << ev.speed << "\n";
        const std::vector<Move> moves = pokemon.getMoves();
        for (std::size_t i = 1; i < moves.size(); i++) out << "move " << moves[i].getCurrPP() << " " << moves[i].getName() << "\n";
        out << "end\n";
    }

    // the saved values of one Pokémon, read before it is rebuilt
    struct SavedPokemon {
        std::string species;
        std::string nick;
        int level = 1, exp = 0, hp = 0;
        int status = 0, sleep = 0, toxic = 0;
        int nature = 0;
        IVs ivs{};
        EVs evs{};
        std::vector<std::pair<int, std::string>> moves;   // current PP, name
        int box = -1, slot = -1;                          // PC box and slot; -1 = in the party //claude: pc
    };

    // a fresh Pokémon of the species, then everything that was saved put back on top
    std::optional<Pokemon> rebuild(const SavedPokemon& saved) {
        std::optional<Pokemon> pokemon = makePokemon(saved.species, saved.level);
        if (!pokemon) return std::nullopt;
        pokemon->setNickname(saved.nick);
        pokemon->setIVs(saved.ivs);
        pokemon->setNature(static_cast<Nature>(saved.nature));
        pokemon->addEVs(saved.evs);
        pokemon->setExp(saved.exp);
        pokemon->fullRestore();   // full HP with the restored stats (PP and HP are set below)

        std::vector<Move> moves{pokemon->getMove(0)};   // Struggle
        for (const auto& [pp, name] : saved.moves) {
            const Move* data = findMove(name);
            if (!data) { std::cerr << "Save: unknown move " << name << " (left out)\n"; continue; }
            Move move = *data;
            move.restorePP();
            for (int used = move.getMaxPP() - pp; used > 0 && move.getCurrPP() > 0; used--) move.use();
            moves.push_back(move);
        }
        if (moves.size() > 1) pokemon->setMoves(moves);   // a save without moves keeps the starting moves

        pokemon->tookDamage(pokemon->getCalculatedStats().hp - saved.hp);
        pokemon->setStatus(static_cast<Status>(saved.status));
        pokemon->setSleepCounter(saved.sleep);
        pokemon->setToxicCounter(saved.toxic);
        return pokemon;
    }

    // web: copy save/ into the browser's storage (it only lives in memory until then)
    void flushToBrowserStorage() {
#ifdef __EMSCRIPTEN__
        EM_ASM(
            FS.syncfs(false, function (err) { if (err) console.warn('Kunne ikke lagre spillet:', err); });
        );
#endif
    }
}

bool hasSaveGame() {
    std::error_code error;
    return std::filesystem::exists(save_path, error);
}

bool writeSaveGame(const GameFlags& flags, const Party& party, const Inventory& inventory, const PCStorage& storage, const SaveLocation& location) { //claude: pc (added storage)
    std::ostringstream out;
    out << header << "\n";
    out << "map " << location.map << "\n";
    out << "pos " << location.tile.x << " " << location.tile.y << " " << directionName(location.facing) << "\n";
    out << "winter " << (location.winter ? 1 : 0) << "\n";
    if (location.respawn) {
        const Warp& r = *location.respawn;
        out << "respawn " << r.target_tile.x << " " << r.target_tile.y << " " << directionName(r.facing) << " " << r.target_map << "\n";
    } else {
        out << "respawn none\n";
    }
    out << "money " << inventory.getMoney() << "\n";
    for (const std::string& flag : flags.all()) out << "flag " << flag << "\n";
    for (const auto& [item, count] : inventory.items()) out << "item " << count << " " << item << "\n";
    for (std::size_t i = 0; i < party.size(); i++) writePokemon(out, party.get(i));
    //claude: pc
    out << "pcbox " << storage.currentBox() << "\n";
    for (int box = 0; box < PCStorage::box_count; box++) {
        for (int slot = 0; slot < PCStorage::box_size; slot++) {
            if (!storage.slot(box, slot)) continue;
            out << "box " << box << " " << slot << "\n";
            writePokemon(out, *storage.slot(box, slot));
        }
    }
    //claude: pc done

    // write a new file next to the old one, then swap it in, so a crash never leaves half a save
    std::error_code error;
    std::filesystem::create_directories(save_dir, error);
    const std::string temp_path = save_path + ".new";
    {
        std::ofstream file(temp_path, std::ios::binary | std::ios::trunc);
        if (!file) { std::cerr << "Save: could not write " << temp_path << "\n"; return false; }
        file << out.str();
        if (!file) { std::cerr << "Save: writing " << temp_path << " failed\n"; return false; }
    }
    std::filesystem::rename(temp_path, save_path, error);
    if (error) { std::cerr << "Save: could not replace " << save_path << ": " << error.message() << "\n"; return false; }
    flushToBrowserStorage();
    return true;
}

std::optional<SaveLocation> readSaveGame(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage) { //claude: pc (added storage)
    std::ifstream file(save_path, std::ios::binary);
    if (!file) return std::nullopt;
    std::string line;
    if (!std::getline(file, line) || line != header) {
        std::cerr << "Save: " << save_path << " is not a save file this version understands\n";
        return std::nullopt;
    }

    SaveLocation location;
    GameFlags new_flags;
    Inventory new_inventory;
    new_inventory.spendMoney(new_inventory.getMoney());
    std::vector<SavedPokemon> pokemon;
    SavedPokemon* current = nullptr;   // the Pokémon whose lines are being read
    //claude: pc
    int pc_box = 0;
    int next_box = -1, next_slot = -1; // from a "box" line: where the next pokemon block goes
    //claude: pc done

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        std::istringstream words(line);
        std::string key;
        words >> key;
        if (key.empty()) continue;

        if (current) {
            if (key == "end") current = nullptr;
            else if (key == "nick") current->nick = restOfLine(line);
            else if (key == "level") words >> current->level;
            else if (key == "exp") words >> current->exp;
            else if (key == "hp") words >> current->hp;
            else if (key == "status") words >> current->status >> current->sleep >> current->toxic;
            else if (key == "nature") words >> current->nature;
            else if (key == "ivs") words >> current->ivs.hp >> current->ivs.attack >> current->ivs.defence >> current->ivs.spAttack >> current->ivs.spDefence >> current->ivs.speed;
            else if (key == "evs") words >> current->evs.hp >> current->evs.attack >> current->evs.defence >> current->evs.spAttack >> current->evs.spDefence >> current->evs.speed;
            else if (key == "move") {
                int pp = 0;
                words >> pp;
                const std::string rest = restOfLine(restOfLine(line));
                if (!rest.empty()) current->moves.emplace_back(pp, rest);
            }
            continue;
        }

        if (key == "map") location.map = restOfLine(line);
        else if (key == "pos") { std::string facing; words >> location.tile.x >> location.tile.y >> facing; location.facing = directionFromName(facing); }
        else if (key == "winter") { int winter = 0; words >> winter; location.winter = winter != 0; }
        else if (key == "respawn") {
            std::string first;
            words >> first;
            if (first != "none") {
                Warp respawn;
                std::string facing;
                respawn.target_tile.x = std::stoi(first);
                words >> respawn.target_tile.y >> facing;
                respawn.facing = directionFromName(facing);
                std::getline(words >> std::ws, respawn.target_map);
                location.respawn = respawn;
            }
        }
        else if (key == "money") { int money = 0; words >> money; new_inventory.addMoney(money); }
        else if (key == "flag") new_flags.set(restOfLine(line));
        else if (key == "item") {
            int count = 0;
            words >> count;
            const std::string item = restOfLine(restOfLine(line));
            if (!item.empty() && count > 0) new_inventory.add(item, count);
        }
        else if (key == "pokemon") { pokemon.emplace_back(); current = &pokemon.back(); current->species = restOfLine(line); }
        //claude: pc
        if (key == "pokemon") { current->box = next_box; current->slot = next_slot; next_box = next_slot = -1; }
        else if (key == "box") words >> next_box >> next_slot;
        else if (key == "pcbox") words >> pc_box;
        //claude: pc done
    }

    if (location.map.empty()) {
        std::cerr << "Save: " << save_path << " has no map\n";
        return std::nullopt;
    }

    Party new_party;
    PCStorage new_storage; //claude: pc
    new_storage.setCurrentBox(pc_box); //claude: pc
    for (const SavedPokemon& saved : pokemon) {
        std::optional<Pokemon> rebuilt = rebuild(saved);
        //claude: pc
        if (rebuilt && saved.box >= 0) {
            if (!new_storage.put(saved.box, saved.slot, *rebuilt)) std::cerr << "Save: PC slot " << saved.box << " " << saved.slot << " is taken or invalid (left out)\n";
            continue;
        }
        //claude: pc done
        if (rebuilt) new_party.add(*rebuilt);
        else std::cerr << "Save: unknown species " << saved.species << " (left out)\n";
    }

    flags = new_flags;
    party = new_party;
    inventory = new_inventory;
    storage = new_storage; //claude: pc
    return location;
}
//claude: save game done
