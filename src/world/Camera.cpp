#include "world/Camera.h" //claude: the Camera class declaration
#include <cmath> //claude: for std::round, if you round the center to whole pixels
#include <algorithm>

Camera::Camera() :
    m_view(view_size / 2.f, view_size) {}


void Camera::update(sf::Vector2f player_pixel_position, float tile_size, sf::Vector2f map_pixel_size) {

    sf::Vector2f center = player_pixel_position + sf::Vector2f(tile_size / 2.f, tile_size / 2.f); //middle of tile

    sf::Vector2f half_view = view_size / 2.f;

    if (map_pixel_size.x < view_size.x) {
        center.x = map_pixel_size.x / 2.f;
    } else {
        center.x = std::clamp(center.x, half_view.x, map_pixel_size.x - half_view.x);
    }

    if (map_pixel_size.y < view_size.y) {
        center.y = map_pixel_size.y / 2.f;
    } else {
        center.y = std::clamp(center.y, half_view.y, map_pixel_size.y - half_view.y);
    }

    center.x = std::round(center.x);
    center.y = std::round(center.y);

    m_view.setCenter(center);
}


sf::View Camera::getView() const {
    return m_view;
}
