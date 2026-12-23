//claude: evolutions
#pragma once
#include <optional>
#include <string>
#include <vector>

// one line of data/evolutions.txt
struct Evolution {
    std::string method;     // "level" or "item"
    int level = 0;          // "level": evolves on reaching this level
    std::string item;       // "item": evolves when this item is used on it (needs the bag)
    std::string into;       // the species it becomes
};

// The species' evolutions, in file order; empty if it has none.
// The file is read the first time this is called.
const std::vector<Evolution>& evolutionsFor(const std::string& species);

// the species it evolves into by leveling up at this level (the first level evolution it has reached), if any
std::optional<std::string> levelEvolution(const std::string& species, int level);
//claude: evolutions done
