//claude: encounters
#include "world/Encounters.h"
#include "pokemon/Pokemon_loader.h"
#include "move/Move_loader.h"
#include <fstream>
#include <iostream>
#include <sstream>

namespace {
    // removes spaces, tabs and Windows line endings at both ends
    std::string trim(const std::string& text) {
        const char* whitespace = " \t\r\n";
        const std::size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) return "";
        const std::size_t last = text.find_last_not_of(whitespace);
        return text.substr(first, last - first + 1);
    }

    // splits "a, b, c" into trimmed parts
    std::vector<std::string> splitCommas(const std::string& text) {
        std::vector<std::string> parts;
        std::stringstream stream(text);
        std::string part;
        while (std::getline(stream, part, ',')) parts.push_back(trim(part));
        return parts;
    }
}

EncounterTables loadEncounters(const std::string& path) {
    EncounterTables tables;

    std::ifstream file(path);
    if (!file) {
        std::cerr << "could not open encounter file " << path << "\n";
        return tables;
    }

    std::string line;
    std::string current;
    int line_number = 0;

    while (std::getline(file, line)) {
        ++line_number;
        if (line_number == 1 && line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3); // UTF-8 byte order mark

        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        if (line.front() == '[' && line.back() == ']') {
            current = trim(line.substr(1, line.size() - 2));
            tables[current]; // an empty table is still a table
            continue;
        }

        if (current.empty()) {
            std::cerr << path << ":" << line_number << ": line before any [table], skipping\n";
            continue;
        }

        try {
            if (line.rfind("rate", 0) == 0) {
                const std::size_t equals = line.find('=');
                if (equals == std::string::npos) throw std::invalid_argument("expected 'rate = N'");
                tables[current].rate = std::stoi(trim(line.substr(equals + 1)));
                continue;
            }

            const std::vector<std::string> parts = splitCommas(line);
            if (parts.size() != 4) throw std::invalid_argument("expected 'Species, min, max, weight'");

            EncounterEntry entry;
            entry.species = parts[0];
            entry.min_level = std::stoi(parts[1]);
            entry.max_level = std::stoi(parts[2]);
            entry.weight = std::stoi(parts[3]);
            if (entry.max_level < entry.min_level || entry.weight <= 0) throw std::invalid_argument("bad levels or weight");

            tables[current].entries.push_back(entry);
        } catch (const std::exception& e) {
            std::cerr << path << ":" << line_number << ": " << e.what() << ", skipping\n";
        }
    }

    return tables;
}

std::optional<Pokemon> rollEncounter(const EncounterTable& table, std::mt19937& generator) {
    if (table.entries.empty()) return std::nullopt;

    std::uniform_int_distribution<int> percent(0, 99);
    if (percent(generator) >= table.rate) return std::nullopt;

    // pick an entry by weight
    int total_weight = 0;
    for (const EncounterEntry& entry : table.entries) total_weight += entry.weight;
    int roll = std::uniform_int_distribution<int>(0, total_weight - 1)(generator);
    const EncounterEntry* picked = &table.entries.back();
    for (const EncounterEntry& entry : table.entries) {
        if (roll < entry.weight) {
            picked = &entry;
            break;
        }
        roll -= entry.weight;
    }

    static const std::vector<Pokemon> dex = loadPokemon();
    static const std::vector<Move> movepool = loadMoves();

    for (const Pokemon& species : dex) {
        if (species.getName() != picked->species) continue;

        const int level = std::uniform_int_distribution<int>(picked->min_level, picked->max_level)(generator);
        Pokemon wild(species.getName(), species.getType1(), species.getType2(), level, species.getBaseStats(), {});
        wild.addMove(species.getMoves()[0]); // Struggle, always at index 0

        // no learnsets yet: the same fixed moves as the test battle
        const std::vector<std::string> preset_moves = {"Tackle", "Flamethrower", "Thunderbolt", "Shadow Ball"};
        for (const std::string& name : preset_moves) {
            for (const Move& move : movepool) {
                if (move.getName() == name) wild.addMove(move);
            }
        }
        return wild;
    }

    std::cerr << "encounter: species '" << picked->species << "' is not in the Pokémon data file\n";
    return std::nullopt;
}
//claude: encounters done
