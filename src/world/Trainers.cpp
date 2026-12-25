//claude: trainers
#include "world/Trainers.h"
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {
    // removes spaces, tabs and Windows line endings at both ends
    std::string trim(const std::string& text) {
        const char* whitespace = " \t\r\n";
        const std::size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) return "";
        const std::size_t last = text.find_last_not_of(whitespace);
        return text.substr(first, last - first + 1);
    }
}

TrainerTable loadTrainers(const std::string& path) {
    TrainerTable trainers;

    std::ifstream file(path);
    if (!file) {
        std::cerr << "could not open trainer file " << path << "\n";
        return trainers;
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
            trainers[current].name = current; // until a "name =" line says otherwise
            continue;
        }

        if (current.empty()) {
            std::cerr << path << ":" << line_number << ": line before any [trainer], skipping\n";
            continue;
        }

        if (line.rfind("name", 0) == 0 && line.find('=') != std::string::npos) {
            trainers[current].name = trim(line.substr(line.find('=') + 1));
            continue;
        }

        //claude: music
        if (line.rfind("music", 0) == 0 && line.find('=') != std::string::npos) {
            trainers[current].music = trim(line.substr(line.find('=') + 1));
            continue;
        }
        //claude: music done

        try {
            const std::size_t comma = line.find(',');
            if (comma == std::string::npos) throw std::invalid_argument("expected 'Species, level'");

            TrainerPokemon pokemon;
            pokemon.species = trim(line.substr(0, comma));
            pokemon.level = std::stoi(trim(line.substr(comma + 1)));
            if (pokemon.species.empty() || pokemon.level < 1 || pokemon.level > 100) throw std::invalid_argument("bad species or level");

            trainers[current].team.push_back(pokemon);
        } catch (const std::exception& e) {
            std::cerr << path << ":" << line_number << ": " << e.what() << ", skipping\n";
        }
    }

    return trainers;
}

std::string beatenFlag(const std::string& trainer_id) {
    return "beat_" + trainer_id;
}
//claude: trainers done
