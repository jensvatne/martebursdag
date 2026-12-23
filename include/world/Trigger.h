//claude: game flags
#pragma once
#include <optional>
#include <string>
#include <SFML/System/Vector2.hpp>
#include "world/Warp.h"

// A story event on a tile, read from a map's "Triggers" object layer.
// It fires when the player's step ends on the tile and the condition holds:
// shows a dialogue, then optionally warps the player somewhere (with the fade).
struct Trigger {
    sf::Vector2i tile{0, 0};
    std::string dialogue;           // dialogue id in data/dialogue.txt
    std::string condition;          // GameFlags condition; empty = always
    std::optional<Warp> warp_after; // where to send the player once the dialogue closes
    std::string script;             // script id in data/scripts.txt; if set, the script runs instead //claude: scripts
};
//claude: game flags done
