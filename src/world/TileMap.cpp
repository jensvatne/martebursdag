#include "world/TileMap.h"

#include "tmxlite/Map.hpp"
#include "tmxlite/TileLayer.hpp"
#include "tmxlite/Tileset.hpp"

#include <iostream>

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

    m_belowLayers.clear(); // emtpy below layers
    m_aboveLayers.clear(); // emtpy above layers

    const unsigned int columnCount = tileset.getColumnCount();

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

                sf::Vertex v; // want to append 6 vertices that makes one tile

                v.position  = {destLeft, destTop};
                v.texCoords = {left, top};
                tileLayersVertices.append(v);

                v.position  = {destLeft + m_tileSize, destTop};
                v.texCoords = {left + m_tileSize, top};
                tileLayersVertices.append(v);

                v.position  = {destLeft, destTop + m_tileSize};
                v.texCoords = {left, top + m_tileSize};
                tileLayersVertices.append(v);

                v.position  = {destLeft + m_tileSize, destTop};
                v.texCoords = {left + m_tileSize, top};
                tileLayersVertices.append(v);

                v.position  = {destLeft + m_tileSize, destTop + m_tileSize};
                v.texCoords = {left + m_tileSize, top + m_tileSize};
                tileLayersVertices.append(v);

                v.position  = {destLeft, destTop + m_tileSize};
                v.texCoords = {left, top + m_tileSize};
                tileLayersVertices.append(v);

                const tmx::Tileset::Tile* tileData = tileset.getTile(tiles[i].ID);

                if (!isAboveLayer && tileData != nullptr) {
                    for (const auto& a : tileData->properties) {
                        if (a.getName() == "solid" && a.getType() == tmx::Property::Type::Boolean && a.getBoolValue() == true) {
                            m_collision[y * m_width + x] = true;
                            break;
                        }
                    }
                }
            }

            if (isAboveLayer) {
                m_aboveLayers.push_back(tileLayersVertices); // put into correct variable
            } else {
                m_belowLayers.push_back(tileLayersVertices);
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

void TileMap::drawAbove(sf::RenderTarget& target) const {
    sf::RenderStates states;
    states.texture = &m_tilesetTexture;
    for (const auto& layer : m_aboveLayers) {
        target.draw(layer, states);
    }
}