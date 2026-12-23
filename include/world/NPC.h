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
    //claude: trainers
    std::string trainer;       // trainer id in data/trainers.txt; empty = not a trainer
    bool stationary = false;   //claude: stationary trainer (bool prop "stationary": never turns on its own)
    int sight = 0;             // how many tiles straight ahead the trainer spots the player (0 = only when talked to)
    //claude: trainers done
};
