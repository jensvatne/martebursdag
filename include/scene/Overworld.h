#pragma once
#include "scene/IScene.h"
#include "world/TileMap.h"
#include <string>

class Overworld : public IScene {

    public:
        Overworld(const std::string& filepath);

        void handleEvent(const sf::Event&) override;
        SceneTransition update(sf::Time) override;
        void draw(sf::RenderTarget&) const override;

    private:
        TileMap m_tilemap;

};