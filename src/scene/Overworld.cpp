#include "scene/Overworld.h"

Overworld::Overworld(const std::string& filepath) {
    m_tilemap.loadFromFile(filepath);
}

void Overworld::handleEvent(const sf::Event&) {
//fyll inn senere når jeg får en gridactor    
};

SceneTransition Overworld::update(sf::Time) {
    return {SceneAction::None, nullptr};
};

void Overworld::draw(sf::RenderTarget& target) const {
    target.draw(m_tilemap);
};