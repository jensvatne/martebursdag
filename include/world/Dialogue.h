//claude: npc dialogue
#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "game/GameFlags.h" //claude: game flags

//claude: game flags
// a flag to set (value true) or clear (value false) when a dialogue is shown
struct FlagChange {
    std::string flag;
    bool value = true;
};

// one version of what someone says, used when its condition holds
struct DialogueVariant {
    std::string condition;              // checked with GameFlags::check; empty = always
    std::vector<std::string> lines;     // one string per paragraph (UTF-8)
    std::vector<FlagChange> changes;    // applied when this version is shown
    std::string script;                 // "> script id": a script from data/scripts.txt to run when this version is picked //claude: starter selection
};

// dialogue id (usually the NPC id) -> its versions, first match wins
using DialogueTable = std::unordered_map<std::string, std::vector<DialogueVariant>>;
//claude: game flags done

// Reads a dialogue file: a "[id]" line starts an entry, and every non-empty line after it is one paragraph.
// "? condition" starts a new version of the entry, "> set flag" / "> clear flag" change flags when it's shown. //claude: game flags
// "> script id" runs a script when the version is picked. //claude: starter selection
// Lines starting with '#' are comments. Warns and returns an empty table if the file can't be opened.
DialogueTable loadDialogue(const std::string& path);

//claude: game flags
// the first version of 'id' whose condition holds, or nullptr if there is none
const DialogueVariant* pickDialogue(const DialogueTable& table, const std::string& id, const GameFlags& flags);
//claude: game flags done
//claude: npc dialogue done
