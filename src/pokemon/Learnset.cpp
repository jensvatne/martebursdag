//claude: learnsets
#include "pokemon/Learnset.h"
#include "pokemon/Pokemon.h"
#include "move/Move_loader.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>

namespace {
    // Struggle at index 0, then up to four real moves
    constexpr std::size_t max_moves_with_struggle = 5;

    std::string trim(const std::string& text) {
        const char* whitespace = " \t\r\n";
        const std::size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) return "";
        const std::size_t last = text.find_last_not_of(whitespace);
        return text.substr(first, last - first + 1);
    }

    // "[Species]" starts a species, then one "level, Move" per line
    std::map<std::string, std::vector<LearnsetEntry>> loadLearnsets(const std::string& path) {
        std::map<std::string, std::vector<LearnsetEntry>> table;

        std::ifstream file(path);
        if (!file) {
            std::cerr << "could not open learnset file " << path << "\n";
            return table;
        }

        std::string line;
        std::string current;
        int line_number = 0;
        while (std::getline(file, line)) {
            ++line_number;
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            if (line.front() == '[' && line.back() == ']') {
                current = trim(line.substr(1, line.size() - 2));
                table[current];
                continue;
            }
            if (current.empty()) {
                std::cerr << path << ":" << line_number << ": line before any [species], skipping\n";
                continue;
            }

            const std::size_t comma = line.find(',');
            try {
                if (comma == std::string::npos) throw std::invalid_argument("expected 'level, Move'");
                table[current].push_back({std::stoi(trim(line.substr(0, comma))), trim(line.substr(comma + 1))});
            } catch (const std::exception& e) {
                std::cerr << path << ":" << line_number << ": " << e.what() << ", skipping\n";
            }
        }
        return table;
    }
}

const std::vector<LearnsetEntry>& learnsetFor(const std::string& species) {
    static const std::map<std::string, std::vector<LearnsetEntry>> table = loadLearnsets("data/learnsets.txt");
    static const std::vector<LearnsetEntry> none;
    const auto found = table.find(species);
    return found == table.end() ? none : found->second;
}

std::vector<std::string> movesLearnedAt(const std::string& species, int level) {
    std::vector<std::string> moves;
    for (const LearnsetEntry& entry : learnsetFor(species)) {
        if (entry.level == level) moves.push_back(entry.move);
    }
    return moves;
}

std::vector<std::string> startingMoves(const std::string& species, int level) {
    std::vector<std::string> moves;
    for (const LearnsetEntry& entry : learnsetFor(species)) {
        if (entry.level > level) continue;
        if (std::find(moves.begin(), moves.end(), entry.move) != moves.end()) continue;
        moves.push_back(entry.move);
        if (moves.size() > 4) moves.erase(moves.begin());
    }
    return moves;
}

const Move* findMove(const std::string& name) {
    static const std::vector<Move> movepool = loadMoves();
    for (const Move& move : movepool) {
        if (move.getName() == name) return &move;
    }
    return nullptr;
}

std::vector<std::string> learnLevelUpMoves(Pokemon& pokemon, int level, std::vector<std::string>* waiting) { //claude: forget move (added waiting)
    std::vector<std::string> messages;
    for (const std::string& name : movesLearnedAt(pokemon.getSpecies(), level)) {
        if (pokemon.knowsMove(name)) continue;
        const Move* move = findMove(name);
        if (!move) {
            std::cerr << "learnset: move '" << name << "' is not in the move data file\n";
            continue;
        }

        if (pokemon.getMoves().size() < max_moves_with_struggle) {
            pokemon.addMove(*move);
            messages.push_back(pokemon.getName() + " lærte " + name + "!");
        } else if (waiting) { //claude: forget move
            waiting->push_back(name); //claude: forget move
        } else {
            messages.push_back(pokemon.getName() + " prøver å lære " + name + ".");
            messages.push_back("Men " + pokemon.getName() + " kan ikke lære mer enn fire trekk!");
        }
    }
    return messages;
}
//claude: learnsets done
