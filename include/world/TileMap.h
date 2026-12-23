#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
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

        void drawBelow(sf::RenderTarget& target) const; //layer beneath player
        //claude solution for above-layer rows
        void drawAboveRows(sf::RenderTarget& target, int firstRow, int lastRow) const; // above-layer rows [firstRow, lastRow)
        //claude solution for above-layer rows done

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
        std::vector<Warp> m_warps;
        std::vector<NpcSpawn> m_npcSpawns;
        std::vector<Trigger> m_triggers; //claude: game flags
        
        unsigned int m_tileSize = 0;
        unsigned int m_width = 0;
        unsigned int m_height = 0;
};