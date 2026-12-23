//claude: scripts
#pragma once
#include <string>
#include <unordered_map>
#include <vector>

// One line of a cutscene script, e.g. "walk_to professor 16 14" -> verb "walk_to", args {"professor", "16", "14"}.
struct ScriptCommand {
    std::string verb;
    std::vector<std::string> args;
};

// script id -> its commands, run top to bottom
using ScriptTable = std::unordered_map<std::string, std::vector<ScriptCommand>>;

// Reads a script file: a "[id]" line starts a script, every non-empty line after it is one command
// (words separated by spaces). Lines starting with '#' are comments. See data/scripts.txt for the commands.
// Warns and returns an empty table if the file can't be opened.
ScriptTable loadScripts(const std::string& path);
//claude: scripts done
