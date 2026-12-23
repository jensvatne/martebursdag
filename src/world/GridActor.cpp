#include "world/GridActor.h"
#include <cmath>

sf::Vector2i directionToOffset(direction dir) {
    switch (dir) {
        case UP: return sf::Vector2i(0,-1);
        case DOWN: return sf::Vector2i(0,1);
        case LEFT: return sf::Vector2i(-1,0);
        case RIGHT: return sf::Vector2i(1,0);
    }
    return sf::Vector2i(0,0); //fallback
}

direction oppositeDirection(direction dir) {
    switch (dir) {
        case UP: return DOWN;
        case DOWN: return UP;
        case LEFT: return RIGHT;
        case RIGHT: return LEFT;
    }
    return DOWN;
}

static int directionToRow(direction dir) {
    switch (dir) {
        case DOWN: return 0;
        case UP: return 1;
        case LEFT: return 2;
        case RIGHT: return 3;
    }
    return 0;
}

GridActor::GridActor(
        sf::Vector2i tile_position,  
        direction facing,
        int tilesize,
        const sf::Texture& texture) :

    m_tile_position{tile_position},
    m_direction{facing},
    m_tilesize{tilesize},
    m_pixel_position{sf::Vector2f(tile_position) * static_cast<float>(tilesize)},
    m_sprite{texture}
{
    updateFrameSize(); //claude: bike
    refreshSprite();
};

void GridActor::setFacing(direction dir) {
    m_direction = dir;
    refreshSprite();
};

void GridActor::startMove(direction dir) {
    if (m_is_moving) return;

    m_direction = dir;
    m_target_tile = m_tile_position + directionToOffset(dir);
    m_is_moving = true;

    m_move_progression = 0;
    m_step_left_foot = !m_step_left_foot;
    refreshSprite();
};

//claude: ledges
// like startMove, but the target is two tiles away and the sprite hops (see refreshSprite)
void GridActor::startJump(direction dir) {
    if (m_is_moving) return;

    m_direction = dir;
    m_target_tile = m_tile_position + directionToOffset(dir) * 2;
    m_is_moving = true;
    m_is_jumping = true;

    m_move_progression = 0.f;
    m_step_left_foot = !m_step_left_foot;
    refreshSprite();
}
//claude: ledges done

void GridActor::setTilePosition(sf::Vector2i tile) {
    m_tile_position = tile;
    m_target_tile = tile;
    m_pixel_position = sf::Vector2f(tile) * static_cast<float>(m_tilesize);

    m_is_moving = false;
    m_is_jumping = false; //claude: ledges
    m_move_progression = 0.f;

    refreshSprite();
};

void GridActor::update(sf::Time dt) {
    if (!m_is_moving) return;

    float progress_step = m_move_speed * m_speed_factor * dt.asSeconds(); //claude: ledges (was added straight to m_move_progression)
    if (m_is_jumping) progress_step /= 2.f; //claude: ledges (a hop covers two tiles, so it takes as long as two steps)
    m_move_progression += progress_step; //claude: ledges

    if (m_move_progression >= 1) {
        m_tile_position = m_target_tile;
        m_pixel_position = sf::Vector2f(m_target_tile) * static_cast<float>(m_tilesize);
        m_is_moving = false;
        m_is_jumping = false; //claude: ledges
        refreshSprite();
        return;
    }

    sf::Vector2f start = sf::Vector2f(m_tile_position) * static_cast<float>(m_tilesize);
    sf::Vector2f end = sf::Vector2f(m_target_tile) * static_cast<float>(m_tilesize);
    m_pixel_position = start + (end - start) * m_move_progression;
    refreshSprite();

};

void GridActor::setTexture(const sf::Texture& texture) { //claude to toggle outfits
    m_sprite.setTexture(texture); //claude to toggle outfits
    updateFrameSize(); //claude: bike
    refreshSprite(); //claude to toggle outfits
} //claude to toggle outfits

//claude: bike
void GridActor::updateFrameSize() {
    const sf::Vector2u size = m_sprite.getTexture().getSize();
    m_frame_width = static_cast<int>(size.x) / 3;
    m_frame_height = static_cast<int>(size.y) / 4;
}
//claude: bike done

//claude: scripts
void GridActor::setSpeedFactor(float factor) {
    m_speed_factor = factor;
}
//claude: scripts done

void GridActor::refreshSprite() {
    int column = 1; // middle column is the standing frame (feet together)
    if (m_is_moving && m_move_progression < 0.5f) {
        column = m_step_left_foot ? 0 : 2; // outer columns are the two step frames
    }
    int row = directionToRow(m_direction);
    m_sprite.setTextureRect(sf::IntRect({column * m_frame_width, //claude: bike (frame size from the texture)
        row * m_frame_height}, {m_frame_width, m_frame_height})); //claude: bike
    
    float offset_x = static_cast<float>(m_tilesize - m_frame_width) / 2.f; //claude: bike
    float offset_y = static_cast<float>(m_tilesize - m_frame_height); //claude: bike
    //claude: ledges
    // the hop only lifts the sprite: the pixel position (camera, y-sorting) stays on the ground
    if (m_is_jumping) {
        offset_y -= std::sin(m_move_progression * 3.14159265f) * jump_height;
    }
    //claude: ledges done
    m_sprite.setPosition({std::round(m_pixel_position.x + offset_x), 
        std::round(m_pixel_position.y + offset_y)});
}

// i dont understand draw() so claude did it
void GridActor::draw(sf::RenderTarget& target, sf::RenderStates states) const {
    //claude: jump shadow
    // while hopping a ledge, a shadow stays on the ground under the lifted sprite
    if (m_is_jumping) {
        static const sf::Texture shadow_texture("assets/sprites/players/shared/jump_shadow.png");
        sf::Sprite shadow(shadow_texture);
        shadow.setPosition({std::round(m_pixel_position.x), std::round(m_pixel_position.y) + 6.f});
        target.draw(shadow, states);
    }
    //claude: jump shadow done
    target.draw(m_sprite, states);
};

// getters
bool GridActor::isMoving() const {
    return m_is_moving;
};

//claude: ledges
bool GridActor::isJumping() const {
    return m_is_jumping;
}
//claude: ledges done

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