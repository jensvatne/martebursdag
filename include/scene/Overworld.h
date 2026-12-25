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
#include "game/Inventory.h" //claude: inventory
#include "game/PCStorage.h" //claude: pc
#include "game/SaveGame.h" //claude: save game
#include "world/Encounters.h" //claude: encounters
#include "world/Trainers.h" //claude: trainers
#include <memory> //claude: trainers
//claude: scripts
#include "world/Script.h"
#include "ui/PokemonPreview.h" //claude: pokemon preview
#include <deque>
#include <functional>
//claude: scripts done

struct Npc {
    std::string id;
    GridActor actor;
    float look_timer = 0.f; //claude: trainers look around (seconds until an unbeaten trainer turns again)
};

class Overworld : public IScene {

    public:
        Overworld(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage, const std::string& filepath, sf::Vector2i start_tile = {12, 10}, direction start_facing = DOWN); //claude: intro (added start tile and facing), game flags (added flags), party (added party) //claude: inventory (added inventory) //claude: pc (added storage)

        void handleEvent(const sf::Event&) override;
        SceneTransition update(sf::Time) override;
        void draw(sf::RenderTarget&) const override;
        void onResume() override; //claude: game flags (runs when a dialogue closes)
        void restoreSaved(const SaveLocation& location); //claude: save game (outfit and respawn point from a save; map, tile and facing go to the constructor)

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
        void setBike(bool on); //claude: bike (gets on/off the bike: bike sheet + speed factor 2.5, no running)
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
        //claude: trainers
        void updateTrainerLooks(sf::Time dt); //claude: trainers look around (unbeaten trainers turn now and then, and spot the player right away)
        void checkForTrainers();                            // a step just ended: does an unbeaten trainer see the player?
        const NpcSpawn* findSpawn(const std::string& npc_id) const;
        bool canChallenge(const NpcSpawn& spawn) const;     // an unbeaten trainer, and the player has a Pokémon that can fight
        void startTrainerScript(const std::string& npc_id, const std::string& trainer_id, bool spotted);
        void whiteOut(); //claude: wild whiteout (a battle was lost: heal, "skyndte seg hjem", warp home after the text)
        //claude: trainers done
        std::vector<direction> findPath(const GridActor& mover, const std::function<bool(sf::Vector2i)>& is_goal) const;
        //claude: scripts done

        GameFlags& m_flags; //claude: game flags (owned by main.cpp, shared by every scene)
        Party& m_party; //claude: party (owned by main.cpp, shared by every scene)
        Inventory& m_inventory; //claude: inventory (owned by main.cpp, shared by every scene)
        PCStorage& m_storage; //claude: pc (owned by main.cpp, shared by every scene)
        TileMap m_tilemap;
        sf::Texture m_player_texture;
        sf::Texture m_player_winter_texture; //claude to toggle outfits
        //claude: running
        sf::Texture m_player_run_texture;
        sf::Texture m_player_run_winter_texture;
        //claude: running done
        //claude: bike
        sf::Texture m_player_bike_texture;
        sf::Texture m_player_bike_winter_texture;
        //claude: bike done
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
        //claude: starter selection
        bool m_pending_question = false;                    // the pending dialogue ends in a JA/NEI question (ask command)
        std::optional<bool> m_script_answer;                // the answer to it, once given (true = JA)
        std::string m_branch_script;                        // the script an answered ask goes on with
        //claude: starter selection done
        //claude: pokemon preview
        PokemonPreview m_preview;                           // show_pokemon/hide_pokemon: a Pokémon's picture above the text box
        bool m_pending_credits = false; //claude: credits (show the credits on the next update)
        bool m_credits_open = false;    //claude: credits
        bool m_pending_mart = false; //claude: mart (open the buy screen on the next update)
        bool m_mart_open = false;    //claude: mart (pushed; false again once Overworld updates)
        std::optional<std::size_t> m_pending_naming;        // name_pokemon: party index to open the naming screen for on the next update
        //claude: pokemon preview done
        bool m_debug_test_battle = false; //claude: debug menu ("Testkamp" picked: start the test battle on the next update)
        bool m_debug_play_intro = false;  //claude: debug menu ("Spill introen" picked: play the intro on the next update)
        //claude: debug menu (F1)
        int m_debug_menu_to_open = -1;                          // 0 main, 1 story steps, 2 maps; pushed on the next update
        std::optional<std::pair<int, int>> m_debug_pick;        // (menu, option) picked; done on the next update
        bool m_debug_no_wild = false;
        bool m_debug_no_trainers = false;
        bool m_debug_noclip = false;
        std::unique_ptr<IScene> makeDebugMenu(int menu);
        void applyDebugPick(int menu, int index);
        void debugRaiseParty(int level);                        // no party: a Charmander; everyone below the level is remade at it
        void debugWarp(const std::string& map, sf::Vector2i tile, direction facing);
        //claude: debug menu done
        bool m_open_pc = false; //claude: pc (A on a PC tile or the debug menu; PCScene is pushed on the next update)
        bool m_open_start_menu = false; //claude: start menu (Escape/X was pressed; the menu is pushed on the next update)
        //claude: save game
        bool saveGame();                    // writes the save file from where Marte stands now
        bool m_pending_save = false;        // LAGRE was picked in the start menu: save on the next update
        //claude: save game done
        //claude: trainers
        TrainerTable m_trainers = loadTrainers("data/trainers.txt");
        std::vector<ScriptCommand> m_trainer_script;        // built on the fly when a trainer challenges the player
        std::unique_ptr<IScene> m_pending_battle;           // a trainer battle to push on the next update
        std::optional<bool> m_battle_won;                   // set by the battle's on_end (true = won)
        bool m_battle_skipped = false;                      // the battle command couldn't start a battle
        bool m_battle_fled = false;                         // the wild_battle ended by running away (or Teleport/Roar) //claude: run from script battles
        std::string m_emote_actor;                          // who has a "!" over their head, empty = nobody
        float m_emote_timer = 0.f;                          // seconds left of the "!"
        sf::Texture m_emote_texture{"assets/sprites/ui/emote_exclamation.png"};
        //claude: trainers done
        //claude: encounters
        EncounterTables m_encounters = loadEncounters("data/encounters.txt");
        std::mt19937 m_random{std::random_device{}()};
        std::optional<Pokemon> m_pending_wild;          // the wild Pokémon to fight on the next update
        //claude: respawn point
        std::string m_map_path;             // the map the player is on now
        std::optional<Warp> m_respawn;      // where a lost battle sends Marte (set by "set_respawn" at a nurse); none = home
        //claude: respawn point done
        std::string m_music_override; //claude: music (plays instead of the map's song: a challenging trainer's, or a script's "music"; "" = the map's)
        bool m_wild_lost = false; //claude: wild whiteout (set by a grass battle's on_end; handled on the next update)
        bool m_mom_after_whiteout = false; //claude: whiteout at home (run script whiteout_home when the fade into the house ends)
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
        //claude: bike
        bool m_biking = false;              // on the bike: bike sheet + speed factor 2.5, Shift doesn't run
        static constexpr float bike_speed_factor = 2.5f;
        //claude: bike done
        bool m_changing_outfit = false; //claude to toggle outfits
        bool m_outfit_swapped = false; //claude to toggle outfits
        float m_outfit_timer = 0.f; //claude to toggle outfits
        direction m_facing_before_change = DOWN; //claude to toggle outfits
        static constexpr float outfit_spin_step = 0.06f; //claude to toggle outfits
        static constexpr int outfit_spin_steps = 12; //claude to toggle outfits

};