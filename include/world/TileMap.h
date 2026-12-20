#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class TileMap {
    public:
        bool loadFromFile(const std::string& path);

        unsigned int getTileSize() const;
        unsigned int getWidthInTiles() const;
        unsigned int getHeightInTiles() const;

        bool isSolid(sf::Vector2i tile) const;

        void drawBelow(sf::RenderTarget& target) const; //layer beneath player
        void drawAbove(sf::RenderTarget& target) const; //draws layer above player

    private:
        sf::Texture m_tilesetTexture;
        std::vector<sf::VertexArray> m_belowLayers; //tile layers with above != true
        std::vector<sf::VertexArray> m_aboveLayers; //tile layers with above = true
        std::vector<bool> m_collision;
        
        unsigned int m_tileSize = 0;
        unsigned int m_width = 0;
        unsigned int m_height = 0;
};