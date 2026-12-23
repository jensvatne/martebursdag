#pragma once
#include <SFML/Graphics.hpp>

enum direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

sf::Vector2i directionToOffset(direction dir); //claude løsning jeg tror funker bra

direction oppositeDirection(direction dir);

class GridActor : public sf::Drawable {
    public:
        GridActor(sf::Vector2i tile_position,  
            direction facing,
            int tilesize,
            const sf::Texture& texture);

        void setFacing(direction dir);
        void startMove(direction dir); // no collision check, call through Overworld::tryMoveActor
        void startJump(direction dir); //claude: ledges (hop two tiles, over a ledge; no collision check, call through Overworld::tryMoveActor)
        void setTilePosition(sf::Vector2i tile); //teleport, no collision check, canclels any move
        void update(sf::Time dt);
        void setTexture(const sf::Texture& texture); //claude to toggle outfits
        void setSpeedFactor(float factor); //claude: scripts (1 = normal walk, 2 = twice as fast, for running NPCs)

        //getters
        bool isMoving() const;
        bool isJumping() const; //claude: ledges
        sf::Vector2i getPosition() const;
        sf::Vector2f getPixelPosition() const;
        direction getFacing() const;
        sf::Vector2i getTargetTile() const;
        

    private:
        void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

        void refreshSprite();

        sf::Vector2i m_tile_position;
        sf::Vector2f m_pixel_position;
        direction m_direction;
        bool m_is_moving = false;
        float m_move_progression = 0.f;
        sf::Vector2i m_target_tile;
        float m_move_speed = 4.f; // tiles per second, kan endre senere tho //claude: back to the normal speed (was 12 for testing)
        float m_speed_factor = 1.f; //claude: scripts (multiplies m_move_speed)
        int m_tilesize;
        sf::Sprite m_sprite;
        bool m_step_left_foot = false; //flipped every step
        //claude: ledges
        bool m_is_jumping = false;          // the current move is a two-tile hop over a ledge
        static constexpr float jump_height = 10.f; // pixels the sprite rises at the top of the hop
        //claude: ledges done
        //claude: bike
        // one frame of the sheet: every sheet has 3 columns and 4 rows (down/up/left/right),
        // so the frame size comes from the texture (16x32 for walk/run, 32x32 for the bike)
        int m_frame_width = 16;
        int m_frame_height = 32;
        void updateFrameSize();
        //claude: bike done
};