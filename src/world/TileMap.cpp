#include "world/TileMap.h"

#include "tmxlite/Map.hpp"
#include "tmxlite/TileLayer.hpp"
#include "tmxlite/Tileset.hpp"
#include "tmxlite/ObjectGroup.hpp"

#include <iostream>
//claude solution for above-layer rows
#include <algorithm>
//claude solution for above-layer rows done
#include <cmath> //claude: grass overlay

static direction stringToDirection(const std::string& s) {
    if (s == "up") return UP;
    if (s == "down") return DOWN;
    if (s == "left") return LEFT;
    if (s == "right") return RIGHT;

    std::cerr << "TileMap: unknown warp facing '" << s << "', using down\n";
    return DOWN;
}

bool TileMap::loadFromFile(const std::string& path) {
    tmx::Map map;
    if (!map.load(path)) {
        std::cerr << "TileMap: failed to load" << path << "\n";
        return false;
    }

    if (map.getTilesets().empty()) {
        return false;
    }

    const tmx::Tileset& tileset = map.getTilesets()[0];
    
    const std::string texturePath = tileset.getImagePath();

    if (!m_tilesetTexture.loadFromFile(texturePath)) {
        std::cerr << "TileMap: failed to load tileset image " << texturePath << "\n";
        return false;
    }

    m_tileSize = map.getTileSize().x;
    m_width = map.getTileCount().x;
    m_height = map.getTileCount().y;

    m_collision.assign(static_cast<std::size_t>(m_width) * m_height, false);
    //claude: encounters
    m_grass.assign(static_cast<std::size_t>(m_width) * m_height, false);
    m_ledges.assign(static_cast<std::size_t>(m_width) * m_height, std::nullopt); //claude: ledges
    m_grassOverlays.assign(static_cast<std::size_t>(m_width) * m_height, -1); //claude: grass overlay
    m_counters.assign(static_cast<std::size_t>(m_width) * m_height, false); //claude: counters
    m_pcs.assign(static_cast<std::size_t>(m_width) * m_height, false); //claude: pc
    m_encounterTable.clear();
    m_cave = false; //claude: cave encounters
    for (const auto& prop : map.getProperties()) {
        if (prop.getName() == "encounters") m_encounterTable = prop.getStringValue();
        if (prop.getName() == "cave" && prop.getType() == tmx::Property::Type::Boolean) m_cave = prop.getBoolValue(); //claude: cave encounters
    }
    //claude: encounters done
    //claude: bike
    // rooms all use the interiors tileset; a map bool property "indoor" can also say so
    m_indoor = texturePath.find("interiors") != std::string::npos;
    for (const auto& prop : map.getProperties()) {
        if (prop.getName() == "indoor" && prop.getType() == tmx::Property::Type::Boolean) m_indoor = prop.getBoolValue();
    }
    //claude: bike done

    m_belowLayers.clear(); // emtpy below layers
    //claude solution for above-layer rows
    m_aboveRows.assign(m_height, sf::VertexArray(sf::PrimitiveType::Triangles)); // one empty array per row
    //claude solution for above-layer rows done
    m_warps.clear(); // emtpy warps
    m_npcSpawns.clear(); // emtpy npcs
    m_triggers.clear(); //claude: game flags

    const unsigned int columnCount = tileset.getColumnCount();

    //claude: encounters
    // one pass over the tileset: which local tile ids are solid / tall grass, so the tile loop only looks them up
    std::vector<bool> solidIds(tileset.getTileCount(), false);
    std::vector<bool> grassIds(tileset.getTileCount(), false);
    std::vector<std::optional<direction>> ledgeIds(tileset.getTileCount()); //claude: ledges
    std::vector<int> overlayIds(tileset.getTileCount(), -1); //claude: grass overlay
    std::vector<bool> counterIds(tileset.getTileCount(), false); //claude: counters
    std::vector<bool> pcIds(tileset.getTileCount(), false); //claude: pc
    for (const auto& tile : tileset.getTiles()) {
        if (tile.ID >= tileset.getTileCount()) continue;
        for (const auto& prop : tile.properties) {
            //claude: grass overlay
            // int property "grass_overlay" = local id of the tile drawn over an actor's feet on this tile
            if (prop.getName() == "grass_overlay" && prop.getType() == tmx::Property::Type::Int) {
                overlayIds[tile.ID] = prop.getIntValue();
                continue;
            }
            //claude: grass overlay done
            //claude: ledges
            // string property "ledge" = the direction you jump over the tile (down/left/right/up)
            if (prop.getName() == "ledge" && prop.getType() == tmx::Property::Type::String) {
                ledgeIds[tile.ID] = stringToDirection(prop.getStringValue());
                continue;
            }
            //claude: ledges done
            if (prop.getType() != tmx::Property::Type::Boolean || !prop.getBoolValue()) continue;
            if (prop.getName() == "solid") solidIds[tile.ID] = true;
            else if (prop.getName() == "grass") grassIds[tile.ID] = true;
            else if (prop.getName() == "counter") counterIds[tile.ID] = true; //claude: counters
            else if (prop.getName() == "pc") pcIds[tile.ID] = true; //claude: pc
        }
    }
    //claude: encounters done

    for (const auto& layer : map.getLayers()) { // going through each layer
        if (layer->getType() == tmx::Layer::Type::Tile) { // checking that the layer is of tiletype

            const auto& tileLayer = layer->getLayerAs<tmx::TileLayer>(); // fetching the tilelayer

            bool isAboveLayer = false; // sjekke om vi har abovelayer eller ikke under
            for (const auto& prop : layer->getProperties()) {
                if (prop.getName() == "above" && prop.getType() == tmx::Property::Type::Boolean && prop.getBoolValue()) {
                    isAboveLayer = true;
                    break;
                }
            }

            sf::VertexArray tileLayersVertices(sf::PrimitiveType::Triangles); // creating an empty VertexArray, where i will save information about the layer

            const auto& tiles = tileLayer.getTiles(); // fetching the specific tiles from the tilelayer, so that i can iterate through them

            for (std::size_t i = 0; i < tiles.size(); ++i) { // iterating through tiles
                unsigned int x = i % m_width;
                unsigned int y = i / m_width;

                if (tiles[i].ID == 0) {
                    continue; // dont record any data if the tile is a "none"-tile
                }

                // navigate the tileset:
                const unsigned int localId = tiles[i].ID - tileset.getFirstGID();
                const unsigned int tu = localId % columnCount;
                const unsigned int tv = localId / columnCount;

                const float left = static_cast<float>(tu * m_tileSize);
                const float top = static_cast<float>(tv * m_tileSize);

                // where on map should tile be placed
                const float destLeft = static_cast<float>(x * m_tileSize);
                const float destTop = static_cast<float>(y * m_tileSize);

                //claude solution for above-layer rows
                // above tiles go into their row's array, below tiles into this layer's array
                sf::VertexArray& dest = isAboveLayer ? m_aboveRows[y] : tileLayersVertices;
                //claude solution for above-layer rows done

                sf::Vertex v; // want to append 6 vertices that makes one tile

                v.position  = {destLeft, destTop};
                v.texCoords = {left, top};
                dest.append(v); //claude: above-layer rows (was tileLayersVertices.append)

                v.position  = {destLeft + m_tileSize, destTop};
                v.texCoords = {left + m_tileSize, top};
                dest.append(v); //claude: above-layer rows (was tileLayersVertices.append)

                v.position  = {destLeft, destTop + m_tileSize};
                v.texCoords = {left, top + m_tileSize};
                dest.append(v); //claude: above-layer rows (was tileLayersVertices.append)

                v.position  = {destLeft + m_tileSize, destTop};
                v.texCoords = {left + m_tileSize, top};
                dest.append(v); //claude: above-layer rows (was tileLayersVertices.append)

                v.position  = {destLeft + m_tileSize, destTop + m_tileSize};
                v.texCoords = {left + m_tileSize, top + m_tileSize};
                dest.append(v); //claude: above-layer rows (was tileLayersVertices.append)

                v.position  = {destLeft, destTop + m_tileSize};
                v.texCoords = {left, top + m_tileSize};
                dest.append(v); //claude: above-layer rows (was tileLayersVertices.append)

                //claude: encounters (replaces the per-tile getTile + property search)
                // only ever sets true, so a solid/grass tile on any below layer marks the cell
                if (!isAboveLayer && localId < solidIds.size()) {
                    if (solidIds[localId]) m_collision[y * m_width + x] = true;
                    if (grassIds[localId]) m_grass[y * m_width + x] = true;
                    if (ledgeIds[localId]) m_ledges[y * m_width + x] = ledgeIds[localId]; //claude: ledges
                    if (overlayIds[localId] >= 0) m_grassOverlays[y * m_width + x] = overlayIds[localId]; //claude: grass overlay
                    if (counterIds[localId]) m_counters[y * m_width + x] = true; //claude: counters
                    if (pcIds[localId]) m_pcs[y * m_width + x] = true; //claude: pc
                }
                //claude: encounters done
            }

            if (!isAboveLayer) { //claude: above-layer rows (was an if/else that also pushed above layers)
                m_belowLayers.push_back(tileLayersVertices); // above tiles already went into m_aboveRows //claude: above-layer rows (comment only)
            }

        } else if (layer->getType() == tmx::Layer::Type::Object){
            if (layer->getName() == "NPCs") {
                for (const auto& object : layer->getLayerAs<tmx::ObjectGroup>().getObjects()) {
                    NpcSpawn npc;

                    // same as warps: top-left pixel position / tile size = tile
                    const tmx::Vector2f pos = object.getPosition();
                    npc.tile.x = static_cast<int>(pos.x / m_tileSize);
                    npc.tile.y = static_cast<int>(pos.y / m_tileSize);

                    for (const auto& prop : object.getProperties()) {
                        if (prop.getName() == "id") npc.id = prop.getStringValue();
                        else if (prop.getName() == "sprite") npc.sprite_path = prop.getStringValue();
                        else if (prop.getName() == "facing") npc.facing = stringToDirection(prop.getStringValue());
                        else if (prop.getName() == "condition") npc.condition = prop.getStringValue(); //claude: npc conditions
                        else if (prop.getName() == "trainer") npc.trainer = prop.getStringValue(); //claude: trainers
                        else if (prop.getName() == "sight") npc.sight = prop.getIntValue(); //claude: trainers
                        else if (prop.getName() == "stationary") npc.stationary = prop.getBoolValue(); //claude: stationary trainer
                    }

                    if (npc.sprite_path.empty()) {
                        std::cerr << "TileMap: npc '" << npc.id << "' has no sprite, skipping\n";
                        continue;
                    }

                    m_npcSpawns.push_back(npc);
                }
                continue;
            }

            //claude: game flags
            if (layer->getName() == "Triggers") {
                for (const auto& object : layer->getLayerAs<tmx::ObjectGroup>().getObjects()) {
                    Trigger trigger;
                    Warp warp;

                    const tmx::Vector2f pos = object.getPosition();
                    trigger.tile.x = static_cast<int>(pos.x / m_tileSize);
                    trigger.tile.y = static_cast<int>(pos.y / m_tileSize);
                    warp.tile = trigger.tile;

                    for (const auto& prop : object.getProperties()) {
                        if (prop.getName() == "dialogue") trigger.dialogue = prop.getStringValue();
                        else if (prop.getName() == "script") trigger.script = prop.getStringValue(); //claude: scripts
                        else if (prop.getName() == "condition") trigger.condition = prop.getStringValue();
                        else if (prop.getName() == "target_map") warp.target_map = prop.getStringValue();
                        else if (prop.getName() == "target_x") warp.target_tile.x = prop.getIntValue();
                        else if (prop.getName() == "target_y") warp.target_tile.y = prop.getIntValue();
                        else if (prop.getName() == "facing") warp.facing = stringToDirection(prop.getStringValue());
                        else if (prop.getName() == "step_out") warp.step_out = prop.getBoolValue();
                    }

                    if (!warp.target_map.empty()) trigger.warp_after = warp;

                    if (trigger.dialogue.empty() && !trigger.warp_after && trigger.script.empty()) { //claude: scripts (a script alone is enough)
                        std::cerr << "TileMap: trigger '" << object.getName() << "' has no dialogue and no target_map, skipping\n";
                        continue;
                    }

                    m_triggers.push_back(trigger);
                }
                continue;
            }
            //claude: game flags done

            if (layer->getName() != "Warps") continue;

            for (const auto& object : layer->getLayerAs<tmx::ObjectGroup>().getObjects()) {
                Warp warp;

                //pix. posit. of the top left corner is the tiles coordinates
                const tmx::Vector2f pos = object.getPosition();
                warp.tile.x = static_cast<int>(pos.x / m_tileSize);
                warp.tile.y = static_cast<int>(pos.y / m_tileSize);

                for (const auto& prop : object.getProperties()) {
                    if (prop.getName() == "target_map") warp.target_map = prop.getStringValue();
                    else if (prop.getName() == "target_x") warp.target_tile.x = prop.getIntValue();
                    else if (prop.getName() == "target_y") warp.target_tile.y = prop.getIntValue();
                    else if (prop.getName() == "facing") warp.facing = stringToDirection(prop.getStringValue());
                    //claude solution for fade to black
                    else if (prop.getName() == "step_out") warp.step_out = prop.getBoolValue();
                    //claude solution for fade to black done
                    //claude: game flags
                    else if (prop.getName() == "condition") warp.condition = prop.getStringValue();
                    else if (prop.getName() == "locked_dialogue") warp.locked_dialogue = prop.getStringValue();
                    //claude: game flags done
                }

                if (warp.target_map.empty()) {
                    std::cerr << "TileMap: warp '" << object.getName() << "has no target_map, skipping \n";
                    continue;
                }

                m_warps.push_back(warp);
            }

        }
    }

    return true;
}

unsigned int TileMap::getTileSize() const {
    return m_tileSize;
}

unsigned int TileMap::getWidthInTiles() const {
    return m_width;
}

unsigned int TileMap::getHeightInTiles() const {
    return m_height;
}

bool TileMap::isSolid(sf::Vector2i tile) const {
    if (tile.x < 0 || tile.y < 0) return true;
    if (static_cast<unsigned int>(tile.x) >= m_width || static_cast<unsigned int>(tile.y) >= m_height) return true; // out of bounds

    return m_collision[static_cast<std::size_t>(tile.y) * m_width + tile.x]; // check the specific tile
}

//claude: encounters
bool TileMap::isGrass(sf::Vector2i tile) const {
    if (tile.x < 0 || tile.y < 0) return false;
    if (static_cast<unsigned int>(tile.x) >= m_width || static_cast<unsigned int>(tile.y) >= m_height) return false;

    return m_grass[static_cast<std::size_t>(tile.y) * m_width + tile.x];
}

const std::string& TileMap::getEncounterTable() const {
    return m_encounterTable;
}
//claude: encounters done

//claude: ledges
std::optional<direction> TileMap::getLedge(sf::Vector2i tile) const {
    if (tile.x < 0 || tile.y < 0) return std::nullopt;
    if (static_cast<unsigned int>(tile.x) >= m_width || static_cast<unsigned int>(tile.y) >= m_height) return std::nullopt;

    return m_ledges[static_cast<std::size_t>(tile.y) * m_width + tile.x];
}
//claude: ledges done

//claude: counters
bool TileMap::isCounter(sf::Vector2i tile) const {
    if (tile.x < 0 || tile.y < 0) return false;
    if (static_cast<unsigned int>(tile.x) >= m_width || static_cast<unsigned int>(tile.y) >= m_height) return false;

    return m_counters[static_cast<std::size_t>(tile.y) * m_width + tile.x];
}
//claude: counters done

//claude: pc
bool TileMap::isPC(sf::Vector2i tile) const {
    if (tile.x < 0 || tile.y < 0) return false;
    if (static_cast<unsigned int>(tile.x) >= m_width || static_cast<unsigned int>(tile.y) >= m_height) return false;

    return m_pcs[static_cast<std::size_t>(tile.y) * m_width + tile.x];
}
//claude: pc done

const Warp* TileMap::findWarpAt(sf::Vector2i tile) const {
    for (const auto& warp : m_warps) {
        if (warp.tile == tile) {
            return &warp;
        }
    }
    return nullptr;
}

const std::vector<NpcSpawn>& TileMap::getNpcSpawns() const {
    return m_npcSpawns;
}

//claude: game flags
const Trigger* TileMap::findTriggerAt(sf::Vector2i tile) const {
    for (const auto& trigger : m_triggers) {
        if (trigger.tile == tile) {
            return &trigger;
        }
    }
    return nullptr;
}
//claude: game flags done


/*void TileMap::draw(sf::RenderTarget& target, sf::RenderStates states) const {
    states.texture = &m_tilesetTexture;
    for (const auto& layer : m_layers) {
        target.draw(layer, states);
    }
}*/ // oldie, måtte bytte ut med ny


void TileMap::drawBelow(sf::RenderTarget& target) const {
    sf::RenderStates states;
    states.texture = &m_tilesetTexture;
    for (const auto& layer : m_belowLayers) {
        target.draw(layer, states);
    }
}

//claude solution for above-layer rows
// draws the above-layer rows [firstRow, lastRow), clamped to the map
void TileMap::drawAboveRows(sf::RenderTarget& target, int firstRow, int lastRow) const {
    firstRow = std::max(firstRow, 0);
    lastRow = std::min(lastRow, static_cast<int>(m_aboveRows.size()));
    //claude solution for above-layer rows done

    sf::RenderStates states;
    states.texture = &m_tilesetTexture;
    //claude solution for above-layer rows
    for (int row = firstRow; row < lastRow; ++row) {
        target.draw(m_aboveRows[row], states);
    }
    //claude solution for above-layer rows done
}

//claude: grass overlay
// Fire Red-style: an actor standing in tall grass has its feet hidden by the lower half of the grass.
// The tile used is the one the actor is closest to, so the grass covers the feet halfway through a step into it.
void TileMap::drawGrassOverlay(sf::RenderTarget& target, sf::Vector2f actorPixelPosition) const {
    if (m_tileSize == 0) return;

    const float size = static_cast<float>(m_tileSize);
    const int x = static_cast<int>(std::round(actorPixelPosition.x / size));
    const int y = static_cast<int>(std::round(actorPixelPosition.y / size));
    if (x < 0 || y < 0 || static_cast<unsigned int>(x) >= m_width || static_cast<unsigned int>(y) >= m_height) return;

    const int overlayId = m_grassOverlays[static_cast<std::size_t>(y) * m_width + x];
    if (overlayId < 0) return;

    const unsigned int columns = m_tilesetTexture.getSize().x / m_tileSize;
    if (columns == 0) return;
    const int tileSize = static_cast<int>(m_tileSize);

    sf::Sprite overlay(m_tilesetTexture);
    overlay.setTextureRect(sf::IntRect({(overlayId % static_cast<int>(columns)) * tileSize,
        (overlayId / static_cast<int>(columns)) * tileSize}, {tileSize, tileSize}));
    overlay.setPosition({x * size, y * size});
    target.draw(overlay);
}
//claude: grass overlay done
//claude: bike
bool TileMap::isIndoor() const {
    return m_indoor;
}
//claude: bike done
