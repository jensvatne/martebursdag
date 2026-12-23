//claude: where a new game starts (2F of the player house, in front of the TV)
#pragma once
#include <SFML/System/Vector2.hpp>
#include "world/GridActor.h"

inline constexpr const char* start_map = "maps/player_house_2f.tmx";
inline constexpr sf::Vector2i start_tile{6, 7};
inline constexpr direction start_facing = UP;
//claude: where a new game starts done
