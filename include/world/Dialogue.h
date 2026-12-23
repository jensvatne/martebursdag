//claude: npc dialogue
#pragma once
#include <string>
#include <unordered_map>
#include <vector>

// NPC id -> that NPC's lines, one string per paragraph (UTF-8)
using DialogueTable = std::unordered_map<std::string, std::vector<std::string>>;

// Reads a dialogue file: a "[npc_id]" line starts an NPC, and every non-empty line after it is one paragraph.
// Lines starting with '#' are comments. Warns and returns an empty table if the file can't be opened.
DialogueTable loadDialogue(const std::string& path);
//claude: npc dialogue done
