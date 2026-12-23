//claude: npc dialogue
#include "world/Dialogue.h"
#include <fstream>
#include <iostream>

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

DialogueTable loadDialogue(const std::string& path) {
    DialogueTable table;

    std::ifstream file(path);
    if (!file) {
        std::cerr << "could not open dialogue file " << path << "\n";
        return table;
    }

    std::string line;
    std::string current_id;
    bool first_line = true;

    while (std::getline(file, line)) {
        // skip the UTF-8 byte order mark some editors put at the start of the file
        if (first_line) {
            if (line.rfind("\xEF\xBB\xBF", 0) == 0) line.erase(0, 3);
            first_line = false;
        }

        line = trim(line);
        if (line.empty() || line[0] == '#') continue;

        // "[npc_id]" starts a new NPC
        if (line.front() == '[' && line.back() == ']') {
            current_id = trim(line.substr(1, line.size() - 2));
            if (table.count(current_id)) {
                std::cerr << "dialogue: '" << current_id << "' appears twice in " << path << ", the lines are added together\n";
            }
            continue;
        }

        if (current_id.empty()) {
            std::cerr << "dialogue: line before any [npc_id] in " << path << " is ignored: " << line << "\n";
            continue;
        }

        table[current_id].push_back(line);
    }

    return table;
}
//claude: npc dialogue done
