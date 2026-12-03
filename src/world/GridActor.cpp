#include "world/GridActor.h"

sf::Vector2i directionToOffset(direction dir) {
    switch (dir) {
        case UP: return sf::Vector2i(0,-1);
        case DOWN: return sf::Vector2i(0,1);
        case LEFT: return sf::Vector2i(-1,0);
        case RIGHT: return sf::Vector2i(1,0);
    }
    return sf::Vector2i(0,0); //fallback
}

GridActor::GridActor(
        sf::Vector2i tile_position,  
        direction facing,
        int tilesize) :

    m_tile_position{tile_position},
    m_direction{facing},
    m_tilesize{tilesize},
    m_pixel_position{sf::Vector2f(tile_position) * static_cast<float>(tilesize)}
{
    m_placeholder_sprite.setSize(sf::Vector2f(static_cast<float>(m_tilesize),
    static_cast<float>(m_tilesize)));
    m_placeholder_sprite.setFillColor(sf::Color::Red);
};

void GridActor::setFacing(direction dir) {
    m_direction = dir;
};

void GridActor::startMove(direction dir) {
    if (m_is_moving) return;

    m_direction = dir;
    m_target_tile = m_tile_position + directionToOffset(dir);
    m_is_moving = true;

    m_move_progression = 0;
};

void GridActor::update(sf::Time dt) {
    if (!m_is_moving) return;

    m_move_progression += m_move_speed * dt.asSeconds();

    if (m_move_progression >= 1) {
        m_tile_position = m_target_tile;
        m_pixel_position = sf::Vector2f(m_target_tile) * static_cast<float>(m_tilesize);
        m_is_moving = false;
        return;
    }

    sf::Vector2f start = sf::Vector2f(m_tile_position) * static_cast<float>(m_tilesize);
    sf::Vector2f end = sf::Vector2f(m_target_tile) * static_cast<float>(m_tilesize);
    m_pixel_position = start + (end - start) * m_move_progression;

};

// i dont understand draw() so claude did it
void GridActor::draw(sf::RenderTarget& target, sf::RenderStates states) const {
    states.transform.translate(m_pixel_position);
    target.draw(m_placeholder_sprite, states);

    // below is temporary

    //claude: green half shows which way the actor is facing
    float full = static_cast<float>(m_tilesize); //claude: tile size as float for the rectangle math
    float half = full / 2.f; //claude: half a tile, the size of the green half
    sf::RectangleShape facing_half; //claude: shape for the facing half, rebuilt each draw
    facing_half.setFillColor(sf::Color::Green); //claude: green marks the front of the actor
    switch (m_direction) { //claude: pick which half to cover based on facing
        case UP:    facing_half.setSize({full, half}); facing_half.setPosition({0.f, 0.f}); break; //claude: facing up: top half
        case DOWN:  facing_half.setSize({full, half}); facing_half.setPosition({0.f, half}); break; //claude: facing down: bottom half
        case LEFT:  facing_half.setSize({half, full}); facing_half.setPosition({0.f, 0.f}); break; //claude: facing left: left half
        case RIGHT: facing_half.setSize({half, full}); facing_half.setPosition({half, 0.f}); break; //claude: facing right: right half
    } //claude: end of facing switch
    target.draw(facing_half, states); //claude: draw the green half on top of the red square, at the actor's position
};

// getters
bool GridActor::isMoving() const {
    return m_is_moving;
};

sf::Vector2i GridActor::getPosition() const {
    return m_tile_position;
};

sf::Vector2f GridActor::getPixelPosition() const {
    return m_pixel_position;
};

direction GridActor::getFacing() const {
    return m_direction;
};

sf::Vector2i GridActor::getTargetTile() const {
    return m_target_tile;
};