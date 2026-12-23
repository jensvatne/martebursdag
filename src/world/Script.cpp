//claude: scripts
#include "world/Script.h"
#include <fstream>
#include <iostream>
#include <sstream>

ScriptTable loadScripts(const std::string& path) {
    ScriptTable table;

    std::ifstream file(path);
    if (!file) {
        std::cerr << "could not open script file " << path << "\n";
        return table;
    }

    std::string line;
    std::string current_id;

    while (std::getline(file, line)) {
        std::stringstream words(line);
        ScriptCommand command;
        if (!(words >> command.verb)) continue;     // empty line
        if (command.verb[0] == '#') continue;       // comment

        // "[id]" starts a new script
        if (command.verb.front() == '[' && command.verb.back() == ']') {
            current_id = command.verb.substr(1, command.verb.size() - 2);
            if (table.count(current_id)) {
                std::cerr << "scripts: '" << current_id << "' appears twice in " << path << ", the commands are added together\n";
            }
            table[current_id];
            continue;
        }

        if (current_id.empty()) {
            std::cerr << "scripts: line before any [id] in " << path << " is ignored: " << line << "\n";
            continue;
        }

        std::string word;
        while (words >> word) command.args.push_back(word);
        table[current_id].push_back(command);
    }

    return table;
}
//claude: scripts done
