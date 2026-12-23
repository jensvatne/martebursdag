#pragma once
#include <string>
#include <SFML/System/Vector2.hpp>
#include "GridActor.h"

struct NpcSpawn{
    sf::Vector2i tile{0, 0};   // where the NPC stands (tiles, not pixels)
    std::string id;            // unique name, for dialogue/flags later
    std::string sprite_path;   
    direction facing = DOWN;  
    std::string condition;     // flag condition (see GameFlags::check); the NPC is only there while it holds, empty = always //claude: npc conditions
};
