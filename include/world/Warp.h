#pragma once
#include <string>
#include <SFML/System/Vector2.hpp>
#include "GridActor.h"

// One door/mat/stair warp, read from a map's "Warps" object layer.
struct Warp {
    sf::Vector2i tile{0, 0};         // where the warp is on this map (tiles, not pixels)
    std::string target_map;          // map to load, path from project root
    sf::Vector2i target_tile{0, 0};  // where the player arrives on the target map
    direction facing = DOWN;         // which way the player faces on arrival
    //claude solution for fade to black
    bool step_out = false;           // after the fade-in, take one step in the facing direction
    //claude solution for fade to black done
};
