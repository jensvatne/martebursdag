#pragma once
#include "scene/IScene.h"
#include "world/TileMap.h"
#include "world/GridActor.h"
#include <string>
#include "world/Camera.h"

class Overworld : public IScene {

    public:
        Overworld(const std::string& filepath);

        void handleEvent(const sf::Event&) override;
        SceneTransition update(sf::Time) override;
        void draw(sf::RenderTarget&) const override;

    private:
        bool isBlocked(sf::Vector2i tile) const;
        void tryMoveActor(GridActor& actor, direction dir);
        void updateCamera();
        void updateOutfitChange(sf::Time dt); //claude to toggle outfits

        TileMap m_tilemap;
        sf::Texture m_player_texture;
        sf::Texture m_player_winter_texture; //claude to toggle outfits
        GridActor m_player;
        Camera m_camera;

        float m_turn_timer = 0.f; //claude: seconds the current direction key has been held after a turn
        float m_turn_delay = 0.05f; //claude: how long to hold after turning before walking starts
        bool m_turned_this_press = false; //claude: true if the current key press started with a turn

        bool m_wearing_winter = false; //claude to toggle outfits
        bool m_changing_outfit = false; //claude to toggle outfits
        bool m_outfit_swapped = false; //claude to toggle outfits
        float m_outfit_timer = 0.f; //claude to toggle outfits
        direction m_facing_before_change = DOWN; //claude to toggle outfits
        static constexpr float outfit_spin_step = 0.06f; //claude to toggle outfits
        static constexpr int outfit_spin_steps = 12; //claude to toggle outfits

};