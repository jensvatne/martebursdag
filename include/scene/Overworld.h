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
#include <unordered_set> //claude: npc conditions
#include "world/Dialogue.h" //claude: npc dialogue
#include "game/GameFlags.h" //claude: game flags
#include "game/Party.h" //claude: party
#include "world/Encounters.h" //claude: encounters
//claude: scripts
#include "world/Script.h"
#include <deque>
#include <functional>
//claude: scripts done

struct Npc {
    std::string id;
    GridActor actor;
};

class Overworld : public IScene {

    public:
        Overworld(GameFlags& flags, Party& party, const std::string& filepath, sf::Vector2i start_tile = {12, 10}, direction start_facing = DOWN); //claude: intro (added start tile and facing), game flags (added flags), party (added party)

        void handleEvent(const sf::Event&) override;
        SceneTransition update(sf::Time) override;
        void draw(sf::RenderTarget&) const override;
        void onResume() override; //claude: game flags (runs when a dialogue closes)

    private:
        bool isBlocked(sf::Vector2i tile) const;
        void tryMoveActor(GridActor& actor, direction dir);
        void updateCamera();
        void checkForWrap();
        void checkForEncounter(); //claude: encounters (rolls for a wild Pokémon when a step ends in tall grass)
        //claude solution for fade to black
        void performWarp();
        void updateFade(sf::Time dt);
        //claude solution for fade to black done
        void updateOutfitChange(sf::Time dt); //claude to toggle outfits
        //claude: running
        void setRunning(bool running);  // speed factor 2 and the run sheet, or 1 and the walk sheet
        void refreshPlayerTexture();    // picks walk/run x normal/winter
        //claude: running done
        void updateHeldDirections();
        void spawnNpcs();
        void refreshNpcs(); // adds/removes map NPCs whose condition changed since they were spawned //claude: npc conditions
        void interact(); //interact button
        bool startDialogue(const std::string& id); //claude: game flags (picks the version that fits the flags; false if there is nothing to say)
        //claude: scripts
        void startScript(const std::string& id);
        void endScript();
        void updateScript(sf::Time dt);                     // runs commands until one has to wait
        void startCommand(const ScriptCommand& command);
        bool isCommandDone(const ScriptCommand& command, sf::Time dt);
        void updateScriptWalk();                            // starts the next step of a walk command
        void updateFollower();                              // the follower steps into the tile the leader just left
        GridActor* findActor(const std::string& id);        // "player" or an NPC id; nullptr if there is none
        std::vector<direction> findPath(const GridActor& mover, const std::function<bool(sf::Vector2i)>& is_goal) const;
        //claude: scripts done

        GameFlags& m_flags; //claude: game flags (owned by main.cpp, shared by every scene)
        Party& m_party; //claude: party (owned by main.cpp, shared by every scene)
        TileMap m_tilemap;
        sf::Texture m_player_texture;
        sf::Texture m_player_winter_texture; //claude to toggle outfits
        //claude: running
        sf::Texture m_player_run_texture;
        sf::Texture m_player_run_winter_texture;
        //claude: running done
        GridActor m_player;
        Camera m_camera;std::map<std::string, sf::Texture> m_npc_textures;
        std::vector<Npc> m_npcs;
        std::unordered_set<std::string> m_hidden_npcs; // ids of this map's NPCs left out because their condition doesn't hold //claude: npc conditions

        float m_turn_timer = 0.f; //claude: seconds the current direction key has been held after a turn
        float m_turn_delay = 0.05f; //claude: how long to hold after turning before walking starts
        bool m_turned_this_press = false; //claude: true if the current key press started with a turn
        std::vector<direction> m_held_directions; // held direction keys, oldest press first; the last one wins
        std::optional<std::vector<std::string>> m_pending_dialogue; //claude: dialogue (lines to open in a DialogueScene on the next update)
        DialogueTable m_dialogue = loadDialogue("data/dialogue.txt"); //claude: npc dialogue (every NPC's lines, by NPC id)
        //claude: game flags
        std::optional<Warp> m_warp_after_dialogue;      // a trigger's warp, done once its dialogue closes
        bool m_locked_door_message_shown = false;       // so holding a direction into a locked door shows the message once
        //claude: game flags done
        //claude: scripts
        ScriptTable m_scripts = loadScripts("data/scripts.txt");
        const std::vector<ScriptCommand>* m_script = nullptr;  // the running script, nullptr if none
        std::size_t m_script_step = 0;                      // index of the current command
        bool m_command_started = false;                     // the current command has been started and is waiting
        std::string m_walker_id;                            // who walks the current walk/walk_to/approach command
        std::deque<direction> m_walk_path;                  // steps left of that walk
        std::string m_face_after_walk;                      // approach: the actor to face when the walk ends
        float m_wait_timer = 0.f;                           // seconds left of a wait command
        std::string m_follower_id;                          // follow: this actor steps after the leader
        std::string m_leader_id;
        //claude: scripts done
        bool m_battle_keys_down = false; //claude: battle scene (the 4+5+6 debug keys were held last frame)
        //claude: encounters
        EncounterTables m_encounters = loadEncounters("data/encounters.txt");
        std::mt19937 m_random{std::random_device{}()};
        std::optional<Pokemon> m_pending_wild;          // the wild Pokémon to fight on the next update
        //claude: encounters done

        //claude solution for fade to black
        enum class FadePhase { None, FadingOut, FadingIn };
        FadePhase m_fade_phase = FadePhase::None;
        float m_fade_timer = 0.f;                       // seconds into the current fade phase
        static constexpr float fade_duration = 0.25f;   // seconds per fade direction
        std::optional<Warp> m_pending_warp;             // the warp to do once the screen is black
        bool m_step_out_after_fade = false;             // take one step when the fade-in ends
        //claude solution for fade to black done

        bool m_wearing_winter = false; //claude to toggle outfits
        bool m_running = false; //claude: running (the player is running: run sheet + double speed)
        bool m_changing_outfit = false; //claude to toggle outfits
        bool m_outfit_swapped = false; //claude to toggle outfits
        float m_outfit_timer = 0.f; //claude to toggle outfits
        direction m_facing_before_change = DOWN; //claude to toggle outfits
        static constexpr float outfit_spin_step = 0.06f; //claude to toggle outfits
        static constexpr int outfit_spin_steps = 12; //claude to toggle outfits

};