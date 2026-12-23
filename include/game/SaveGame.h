//claude: save game
#pragma once
#include "game/GameFlags.h"
#include "game/Inventory.h"
#include "game/Party.h"
#include "game/PCStorage.h" //claude: pc
#include "world/Warp.h"
#include <optional>
#include <string>

// Where Marte is when the game is saved (everything else lives in GameFlags, Party and Inventory).
struct SaveLocation {
    std::string map;
    sf::Vector2i tile{0, 0};
    direction facing = DOWN;
    bool winter = false;                // wearing the winter outfit
    std::optional<Warp> respawn;        // the Pokémon Center a lost battle sends her to (none = home)
};

// One save file, a small text file at save/save.txt (from the working directory).
// In the browser save/ is kept in the site's own storage (IndexedDB, see web/pre.js), so it survives closing the tab.
bool hasSaveGame();
bool writeSaveGame(const GameFlags& flags, const Party& party, const Inventory& inventory, const PCStorage& storage, const SaveLocation& location); //claude: pc (added storage)
// Replaces flags, party and inventory with the saved ones and returns where to start; nothing (and nothing changed) if the file is missing or broken.
std::optional<SaveLocation> readSaveGame(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage); //claude: pc (added storage; the PC boxes are replaced too)
//claude: save game done
