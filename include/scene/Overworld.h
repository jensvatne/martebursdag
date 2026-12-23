#pragma once
#include "scene/IScene.h"
#include "world/TileMap.h"
#include "world/GridActor.h"
#include <string>
#include "world/Camera.h"
//claude solution for fade to black
#include <optional>
#include <vector>
//claude solution for fade to black done
#include <map>
#include "world/Dialogue.h" //claude: npc dialogue

struct Npc {
    std::string id;
    GridActor actor;
};

class Overworld : public IScene {

    public:
        Overworld(const std::string& filepath, sf::Vector2i start_tile = {12, 10}, direction start_facing = DOWN); //claude: intro (added start tile and facing)

        void handleEvent(const sf::Event&) override;
        SceneTransition update(sf::Time) override;
        void draw(sf::RenderTarget&) const override;

    private:
        bool isBlocked(sf::Vector2i tile) const;
        void tryMoveActor(GridActor& actor, direction dir);
        void updateCamera();
        void checkForWrap();
        //claude solution for fade to black
        void performWarp();
        void updateFade(sf::Time dt);
        //claude solution for fade to black done
        void updateOutfitChange(sf::Time dt); //claude to toggle outfits
        void updateHeldDirections();
        void spawnNpcs();
        void interact(); //interact button

        TileMap m_tilemap;
        sf::Texture m_player_texture;
        sf::Texture m_player_winter_texture; //claude to toggle outfits
        GridActor m_player;
        Camera m_camera;std::map<std::string, sf::Texture> m_npc_textures;
        std::vector<Npc> m_npcs;

        float m_turn_timer = 0.f; //claude: seconds the current direction key has been held after a turn
        float m_turn_delay = 0.05f; //claude: how long to hold after turning before walking starts
        bool m_turned_this_press = false; //claude: true if the current key press started with a turn
        std::vector<direction> m_held_directions; // held direction keys, oldest press first; the last one wins
        std::optional<std::vector<std::string>> m_pending_dialogue; //claude: dialogue (lines to open in a DialogueScene on the next update)
        DialogueTable m_dialogue = loadDialogue("data/dialogue.txt"); //claude: npc dialogue (every NPC's lines, by NPC id)

        //claude solution for fade to black
        enum class FadePhase { None, FadingOut, FadingIn };
        FadePhase m_fade_phase = FadePhase::None;
        float m_fade_timer = 0.f;                       // seconds into the current fade phase
        static constexpr float fade_duration = 0.25f;   // seconds per fade direction
        std::optional<Warp> m_pending_warp;             // the warp to do once the screen is black
        bool m_step_out_after_fade = false;             // take one step when the fade-in ends
        //claude solution for fade to black done

        bool m_wearing_winter = false; //claude to toggle outfits
        bool m_changing_outfit = false; //claude to toggle outfits
        bool m_outfit_swapped = false; //claude to toggle outfits
        float m_outfit_timer = 0.f; //claude to toggle outfits
        direction m_facing_before_change = DOWN; //claude to toggle outfits
        static constexpr float outfit_spin_step = 0.06f; //claude to toggle outfits
        static constexpr int outfit_spin_steps = 12; //claude to toggle outfits

};