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
    bool need_new_variant = true; //claude: game flags (true right after "[id]", until the first version is started)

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
            need_new_variant = true; //claude: game flags
            continue;
        }

        if (current_id.empty()) {
            std::cerr << "dialogue: line before any [npc_id] in " << path << " is ignored: " << line << "\n";
            continue;
        }

        //claude: game flags
        auto& variants = table[current_id];

        // "? condition" starts a new version of this entry
        if (line[0] == '?') {
            variants.push_back(DialogueVariant{trim(line.substr(1)), {}, {}});
            need_new_variant = false;
            continue;
        }

        // text or a flag change before any "?" belongs to a version with no condition
        if (need_new_variant) {
            variants.push_back(DialogueVariant{});
            need_new_variant = false;
        }

        // "> set flag" or "> clear flag"
        if (line[0] == '>') {
            const std::string command = trim(line.substr(1));
            const std::size_t space = command.find(' ');
            const std::string verb = command.substr(0, space);
            const std::string flag = (space == std::string::npos) ? "" : trim(command.substr(space + 1));

            if ((verb == "set" || verb == "clear") && !flag.empty()) {
                variants.back().changes.push_back(FlagChange{flag, verb == "set"});
            }
            //claude: starter selection
            else if (verb == "script" && !flag.empty()) {
                variants.back().script = flag; // the word after "script" is the script id
            }
            //claude: starter selection done
            else {
                std::cerr << "dialogue: unknown command in [" << current_id << "]: " << line << "\n";
            }
            continue;
        }

        variants.back().lines.push_back(line);
        //claude: game flags done
    }

    return table;
}

//claude: game flags
const DialogueVariant* pickDialogue(const DialogueTable& table, const std::string& id, const GameFlags& flags) {
    const auto found = table.find(id);
    if (found == table.end()) return nullptr;

    for (const auto& variant : found->second) {
        if (flags.check(variant.condition)) return &variant;
    }
    return nullptr;
}
//claude: game flags done
//claude: npc dialogue done
