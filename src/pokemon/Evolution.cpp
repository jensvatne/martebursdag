//claude: evolutions
#include "pokemon/Evolution.h"
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>

namespace {
    std::string trim(const std::string& text) {
        const char* whitespace = " \t\r\n";
        const std::size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) return "";
        const std::size_t last = text.find_last_not_of(whitespace);
        return text.substr(first, last - first + 1);
    }

    // "Species, level, N, Into" or "Species, item, Item, Into"
    std::map<std::string, std::vector<Evolution>> loadEvolutions(const std::string& path) {
        std::map<std::string, std::vector<Evolution>> table;

        std::ifstream file(path);
        if (!file) {
            std::cerr << "could not open evolution file " << path << "\n";
            return table;
        }

        std::string line;
        int line_number = 0;
        while (std::getline(file, line)) {
            ++line_number;
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            std::vector<std::string> parts;
            std::stringstream stream(line);
            std::string part;
            while (std::getline(stream, part, ',')) parts.push_back(trim(part));

            try {
                if (parts.size() != 4) throw std::invalid_argument("expected 'Species, method, value, Into'");
                Evolution evolution;
                evolution.method = parts[1];
                evolution.into = parts[3];
                if (evolution.method == "level") evolution.level = std::stoi(parts[2]);
                else if (evolution.method == "item") evolution.item = parts[2];
                else throw std::invalid_argument("unknown method '" + evolution.method + "'");
                table[parts[0]].push_back(evolution);
            } catch (const std::exception& e) {
                std::cerr << path << ":" << line_number << ": " << e.what() << ", skipping\n";
            }
        }
        return table;
    }
}

const std::vector<Evolution>& evolutionsFor(const std::string& species) {
    static const std::map<std::string, std::vector<Evolution>> table = loadEvolutions("data/evolutions.txt");
    static const std::vector<Evolution> none;
    const auto found = table.find(species);
    return found == table.end() ? none : found->second;
}

std::optional<std::string> levelEvolution(const std::string& species, int level) {
    for (const Evolution& evolution : evolutionsFor(species)) {
        if (evolution.method == "level" && level >= evolution.level) return evolution.into;
    }
    return std::nullopt;
}
//claude: evolutions done
