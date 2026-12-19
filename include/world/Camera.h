#pragma once //claude: only include this header once per translation unit
#include <SFML/Graphics.hpp> //claude: for sf::View and sf::Vector2f


class Camera {
    public:
        Camera();
        void update(sf::Vector2f player_pixel_position, float tile_size, sf::Vector2f map_pixel_size);
        sf::View getView() const;

    private:
        sf::View m_view;
        static constexpr sf::Vector2f view_size = {240.f, 160.f}; 
};