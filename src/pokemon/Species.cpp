//claude: species data
#include "pokemon/Species.h"
#include "move/Move_loader.h"
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace {
    std::string trim(const std::string& text) {
        const char* whitespace = " \t\r\n";
        const std::size_t first = text.find_first_not_of(whitespace);
        if (first == std::string::npos) return "";
        const std::size_t last = text.find_last_not_of(whitespace);
        return text.substr(first, last - first + 1);
    }

    GrowthRate stringToGrowthRate(const std::string& text) {
        if (text == "Fast") return GrowthRate::Fast;
        if (text == "MediumFast") return GrowthRate::MediumFast;
        if (text == "MediumSlow") return GrowthRate::MediumSlow;
        if (text == "Slow") return GrowthRate::Slow;
        if (text == "Erratic") return GrowthRate::Erratic;
        if (text == "Fluctuating") return GrowthRate::Fluctuating;
        throw std::invalid_argument("unknown growth rate '" + text + "'");
    }

    std::map<std::string, SpeciesData> loadSpecies(const std::string& path) {
        std::map<std::string, SpeciesData> table;

        std::ifstream file(path);
        if (!file) {
            std::cerr << "could not open species file " << path << "\n";
            return table;
        }

        std::string line;
        int line_number = 0;
        while (std::getline(file, line)) {
            ++line_number;
            line = trim(line);
            if (line.empty() || line[0] == '#') continue;

            std::vector<std::string> fields;
            std::stringstream stream(line);
            std::string field;
            while (std::getline(stream, field, ',')) fields.push_back(trim(field));

            try {
                if (fields.size() < 9) throw std::invalid_argument("expected at least 9 columns");

                SpeciesData species;
                species.name = fields[0];
                species.type1 = stringToType(fields[1]);
                species.type2 = stringToType(fields[2]);
                species.base = {std::stoi(fields[3]), std::stoi(fields[4]), std::stoi(fields[5]),
                                std::stoi(fields[6]), std::stoi(fields[7]), std::stoi(fields[8])};

                // the newer columns; an old 9-column line keeps the defaults
                if (fields.size() >= 19) {
                    species.growth_rate = stringToGrowthRate(fields[9]);
                    species.exp_yield = std::stoi(fields[10]);
                    species.ev_yield = {std::stoi(fields[11]), std::stoi(fields[12]), std::stoi(fields[13]),
                                        std::stoi(fields[14]), std::stoi(fields[15]), std::stoi(fields[16])};
                    species.catch_rate = std::stoi(fields[17]);
                    species.female_percent = std::stod(fields[18]);
                }
                if (fields.size() >= 20) species.weight_kg = std::stod(fields[19]); //claude: more moves

                table[species.name] = species;
            } catch (const std::exception& e) {
                std::cerr << path << ":" << line_number << ": " << e.what() << ", skipping\n";
            }
        }
        return table;
    }
}

const SpeciesData* findSpecies(const std::string& name) {
    static const std::map<std::string, SpeciesData> table = loadSpecies("data/test_pokemonv1.txt");
    const auto found = table.find(name);
    return found == table.end() ? nullptr : &found->second;
}
//claude: species data done
