#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class TileMap : public sf::Drawable {
    public:
        bool loadFromFile(const std::string& path);

        unsigned int getTileSize() const;
        unsigned int getWidthInTiles() const;
        unsigned int getHeightInTiles() const;

        bool isSolid(int tileX, int tileY) const;

    private:
        void draw(sf::RenderTarget& target, sf::RenderStates states) const override;
        
        sf::Texture m_tilesetTexture;
        std::vector<sf::VertexArray> m_layers;
        std::vector<bool> m_collision;
        
        unsigned int m_tileSize = 0;
        unsigned int m_width = 0;
        unsigned int m_height = 0;
};