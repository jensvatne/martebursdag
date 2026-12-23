#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <optional> //claude: ledges
#include "world/Warp.h"
#include "world/NPC.h"
#include "world/Trigger.h" //claude: game flags

class TileMap {
    public:
        bool loadFromFile(const std::string& path);

        unsigned int getTileSize() const;
        unsigned int getWidthInTiles() const;
        unsigned int getHeightInTiles() const;

        bool isSolid(sf::Vector2i tile) const;
        //claude: encounters
        bool isGrass(sf::Vector2i tile) const;                  // tall grass (bool tile property "grass"); false outside the map
        const std::string& getEncounterTable() const;           // the map's "encounters" property, empty = no wild Pokémon
        //claude: encounters done
        bool isCave() const { return m_cave; } //claude: cave encounters (map bool property "cave": wild Pokémon on every walkable tile)
        bool isIndoor() const; //claude: bike (the map uses the interiors tileset, or has map bool property "indoor"; no biking here)
        std::optional<direction> getLedge(sf::Vector2i tile) const; //claude: ledges (the jump direction of a ledge tile, empty = no ledge or outside the map)
        bool isCounter(sf::Vector2i tile) const; //claude: counters (bool tile property "counter": interact reaches across it to the NPC behind)
        bool isPC(sf::Vector2i tile) const; //claude: pc (bool tile property "pc": A in front of it opens the PC)

        void drawBelow(sf::RenderTarget& target) const; //layer beneath player
        //claude solution for above-layer rows
        void drawAboveRows(sf::RenderTarget& target, int firstRow, int lastRow) const; // above-layer rows [firstRow, lastRow)
        //claude solution for above-layer rows done
        void drawGrassOverlay(sf::RenderTarget& target, sf::Vector2f actorPixelPosition) const; //claude: grass overlay (hides an actor's feet if the tile it is closest to is tall grass)

        const Warp* findWarpAt(sf::Vector2i tile) const; // find the warp

        const std::vector<NpcSpawn>& getNpcSpawns() const;
        const Trigger* findTriggerAt(sf::Vector2i tile) const; //claude: game flags

    private:
        sf::Texture m_tilesetTexture;
        std::vector<sf::VertexArray> m_belowLayers; //tile layers with above != true
        //claude solution for above-layer rows
        std::vector<sf::VertexArray> m_aboveRows; // above-layer tiles, one array per map row
        //claude solution for above-layer rows done
        std::vector<bool> m_collision;
        //claude: encounters
        std::vector<bool> m_grass;          // same layout as m_collision
        std::string m_encounterTable;
        bool m_cave = false; //claude: cave encounters
        //claude: encounters done
        std::vector<std::optional<direction>> m_ledges; //claude: ledges (same layout as m_collision)
        std::vector<int> m_grassOverlays; //claude: grass overlay (same layout as m_collision; local id of the tile drawn over the feet, -1 = none)
        std::vector<bool> m_counters; //claude: counters (same layout as m_collision)
        std::vector<bool> m_pcs; //claude: pc (same layout as m_collision)
        bool m_indoor = false; //claude: bike
        std::vector<Warp> m_warps;
        std::vector<NpcSpawn> m_npcSpawns;
        std::vector<Trigger> m_triggers; //claude: game flags
        
        unsigned int m_tileSize = 0;
        unsigned int m_width = 0;
        unsigned int m_height = 0;
};