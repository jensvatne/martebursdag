//claude: battle scene
#pragma once
#include "scene/IScene.h"
#include "ui/TextBox.h"
#include "battle/Simulator.h"
#include "pokemon/Pokemon.h"
#include "game/Party.h" //claude: party
#include <cstddef> //claude: party
#include <deque>
#include <memory>
#include <functional> //claude: trainers
#include <string> //claude: trainers
#include <vector> //claude: trainers
#include "game/Inventory.h" //claude: catching
#include "game/PCStorage.h" //claude: pc
#include <optional> //claude: level-up display

// Fire Red-style battle screen for one 1v1 battle, pushed on top of the overworld.
// It shows the intro text, lets the player pick a move, runs the turn in the Simulator
// and shows its messages one by one while the HP bars go down. Pops itself when someone faints.
// Your Pokémon is a copy of a party member; HP, PP and status are written back when the battle ends. //claude: party
class BattleScene : public IScene {
    public:
        BattleScene(Party& party, std::size_t player_index, const Pokemon& enemy); //claude: party (fights with a party member instead of a loose copy)
        //claude: trainers
        // a trainer battle: the team is sent out in order, and on_end(won) is called just before the scene pops
        // (enemy_team must not be empty)
        BattleScene(Party& party, std::size_t player_index, std::vector<Pokemon> enemy_team,
                    std::string trainer_name, std::function<void(bool won)> on_end);
        //claude: trainers done

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;
        //claude: catching
        // the items Marte carries (owned by main.cpp); without it the bag is empty
        void setInventory(Inventory* inventory);
        // the PC boxes (owned by main.cpp): a Pokémon caught with a full party goes there; without them it is lost //claude: pc
        void setStorage(PCStorage* storage) { m_storage = storage; } //claude: pc
        //claude: run from script battles
        // called instead of on_end when the battle ends with nobody winning: you ran away, or Teleport/Roar/Whirlwind
        void setOnRun(std::function<void()> on_run) { m_on_run = std::move(on_run); }
        //claude: run from script battles done
        //claude: snorlax caught
        // called just before on_end(true) when the wild Pokémon was caught
        void setOnCaught(std::function<void()> on_caught) { m_on_caught = std::move(on_caught); }
        void setCatchBonus(double bonus) { m_catch_bonus = bonus; } //claude: catch bonus (every Pokéball counts this many times)
        //claude: snorlax caught done
        //claude: music
        void setMusic(std::string id) { m_music = std::move(id); }  // the battle song; BattleTransitionScene starts it
        const std::string& music() const { return m_music; }
        //claude: music done
        //claude: catching done

    private:
        enum class Phase {
            Messages,   // showing queued messages in the text box
            ChooseAction, // the KAMP/SEKK/POKéMON/LØP menu //claude: action menu
            ChooseMove, // the move menu
            ChooseItem, // the bag: items that can be used in battle //claude: catching
        };

        //claude: action menu
        enum class Action { Fight, Bag, Pokemon, Run }; // same order as the menu: 0 1 / 2 3
        void chooseAction(Action action);
        void drawActionMenu(sf::RenderTarget& target) const;
        //claude: action menu done

        void queueMessages(const std::vector<BattleMessage>& messages);
        void queueText(const std::string& text);    // a message that doesn't come from the Simulator
        void showNextMessage();
        void afterMessages();                       // what comes when the queue is empty
        void playTurn(int player_move);             // runs one turn with the player's move index
        int pickEnemyMove();
        void saveToParty();                         // writes your Pokémon back, without the battle-only state //claude: party
        std::vector<int> menuMoves() const;         // move indexes shown in the menu (Struggle at 0 is left out)
        bool sendOutNextEnemy();                    // trainer battles: the next team member comes out; false if there is none //claude: trainers
        bool tryToRun();                            // Fire Red's escape roll; true = got away //claude: run away
        bool awardExp();                            // EVs and EXP for the fainted enemy, level-ups and new moves; false if no message was queued //claude: exp
        //claude: switching
        bool awardActiveExp(int exp);               // the fighting Pokémon's share, with the box display and forget-a-move flow
        bool awardBenchedExp(std::size_t index, int exp); // a switched-out participant's share, straight into the party
        bool hasOtherAblePokemon() const;           // someone besides the fighting Pokémon can fight
        void openPartyScreen(bool forced);          // PartyScene in Choose mode; forced = after a faint, can't cancel
        void handleSwitchPick(int index);           // what the party screen picked (-1 = cancelled)
        void sendInPlayer(std::size_t index);       // the party member comes out in m_player's place
        //claude: switching done

        void drawPokemonInfo(sf::RenderTarget& target, const Pokemon& pokemon, float shown_hp, bool is_player) const;
        void drawMoveMenu(sf::RenderTarget& target) const;
        //claude: catching
        std::vector<std::string> bagItems() const;  // items with a count that can be used in battle (for now only Pokéballs)
        void openBag();
        void throwBall();                           // uses one Pokéball on the wild Pokémon
        //claude: revive
        void openReviveScreen(const std::string& item); // PartyScene in Choose mode: which fainted, benched Pokémon gets the Revive
        void useRevive(int index);                      // what that screen picked (-1 = cancelled: back to the bag)
        //claude: revive done
        void useMedicine(const std::string& item, int move_index); //claude: medicine (on the active Pokémon, then the enemy's free turn; replaces usePotion)
        void finishThrow();                         // the ball animation is over: caught, or it broke free and the enemy acts
        bool updateBall(float dt);                  // runs the ball animation; true while it holds up the messages
        void drawBall(sf::RenderTarget& target) const;
        void drawItemMenu(sf::RenderTarget& target) const;
        //claude: catching done

        //claude: party
        Party& m_party;                 // owned by main.cpp
        std::size_t m_player_index;     // which party member is fighting
        //claude: party done
        // the Pokémon must be declared before the Simulator, which keeps references to them
        Pokemon m_player;
        Pokemon m_enemy;
        Simulator m_simulator;

        // the fonts must be declared before the text box, which keeps references to them
        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;

        // Fire Red battle art, cut from the rips in assets/battle into assets/sprites/battle
        sf::Texture m_background_texture;   // grass background with both platforms
        sf::Texture m_enemy_box_texture;    // enemy name/HP box
        sf::Texture m_player_box_texture;   // player name/HP/EXP box
        sf::Texture m_menu_texture;         // move menu with the PP panel
        sf::Texture m_text_box_texture;     // dark blue battle text box
        sf::Texture m_action_menu_texture;  // narrow text box + action box, text erased //claude: action menu
        // the enemy is seen from the front, yours from behind; species without a sprite in assets/sprites/pokemon get the placeholder //claude: pokemon sprites (comment only)
        sf::Texture m_pokemon_front_texture;
        sf::Texture m_pokemon_back_texture;

        Phase m_phase = Phase::Messages;
        float m_fade_in_timer = 0.f; // the battle fades in from black after the transition //claude: battle transition
        std::deque<BattleMessage> m_queue;          // messages not shown yet
        int m_cursor = 0;                           // move menu: 0 1 / 2 3
        //claude: action menu
        int m_action_cursor = 0;                    // action menu: 0 1 / 2 3, remembered between turns
        bool m_back_to_moves = false;               // after the next messages, open the move menu again (an out-of-PP pick)
        //claude: action menu done
        bool m_end_queued = false;                  // the win/lose message has been queued
        bool m_leave = false;                       // pop on the next update

        // HP bars: the shown value slides towards the target
        float m_shown_hp_player = 0.f;
        float m_shown_hp_enemy = 0.f;
        int m_target_hp_player = 0;
        int m_target_hp_enemy = 0;

        //claude: trainers
        std::vector<Pokemon> m_enemy_team;          // the whole enemy team; m_enemy is a copy of member m_enemy_index
        std::size_t m_enemy_index = 0;
        std::string m_trainer_name;                 // empty = a wild battle
        std::function<void(bool)> m_on_end;
        std::function<void()> m_on_run; //claude: run from script battles
        std::function<void()> m_on_caught; //claude: snorlax caught
        double m_catch_bonus = 1.0; //claude: catch bonus
        std::string m_music = "battle"; //claude: music
        //claude: trainers done

        //claude: run away
        int m_run_attempts = 0;                     // escape tries this battle (each adds 30 to the odds)
        bool m_escaped = false;                     // "Du kom deg unna!" is shown; the battle ends after it
        //claude: run away done

        //claude: exp
        bool m_exp_given = false;                   // the current enemy's EXP has been handed out
        bool m_leveled_up = false;                  // your Pokémon gained a level this battle (then it may evolve)
        float m_shown_exp = 0.f;                    // EXP bar fill, 0-1; slides towards the real value
        std::unique_ptr<IScene> m_next_scene;       // the evolution scene that replaces this one when the battle ends
        //claude: exp done
        //claude: catching
        enum class BallPhase {
            None,
            Thrown,     // "Marte kastet en Pokéball!" is showing; the ball flies once it is dismissed
            Flying,     // the ball arcs to the enemy
            Wobbling,   // the enemy is inside, the ball shakes
            Caught,     // the ball stays closed until the battle ends
        };
        Inventory* m_inventory = nullptr;
        PCStorage* m_storage = nullptr; //claude: pc
        sf::Texture m_ball_texture{"assets/sprites/intro/pokeball.png"};
        int m_item_cursor = 0;
        std::string m_ether_item; //claude: medicine (Ether/Max Ether: the move menu picks the move; "" = normal move menu)
        BallPhase m_ball_phase = BallPhase::None;
        float m_ball_timer = 0.f;
        int m_ball_shakes = 0;                      // 0-3 shakes, or 4 = caught
        bool m_caught = false;                      // the battle ends after the catch messages
        //claude: catching done
        //claude: forget move
        // a queued message with empty text marks where the next of these moves gets the forget-a-move flow
        std::deque<std::string> m_learn_moves;      // moves that didn't fit, in order
        std::unique_ptr<IScene> m_learn_scene;      // MoveLearnScene to push on the next update
        //claude: forget move done

        //claude: switching
        std::unique_ptr<IScene> m_party_scene;      // PartyScene to push on the next update
        std::optional<int> m_switch_pick;           // set by the party screen when it closes (-1 = cancelled)
        std::string m_revive_item;                  // the open party screen picks who gets this Revive ("" = it's for switching) //claude: revive
        bool m_forced_switch = false;               // the open party screen is after a faint
        std::optional<std::size_t> m_pending_switch; // "Kom tilbake, X!" is showing; this one comes out after it
        std::vector<std::size_t> m_participants;    // party indexes that fought the current enemy (share its EXP)
        //claude: switching done

        //claude: level-up display
        // What the player's box shows. The real Pokémon gets all its EXP and levels at once, but the box
        // only changes when the message carrying the new values is shown (like the HP snapshots in BattleMessage).
        struct PlayerDisplay {
            int level;
            int max_hp;
            int hp;             // only used for a level-up: the HP numbers jump to it
            float exp_target;   // the EXP bar fills up to this (0-1)
            bool level_up;      // the bar starts again from empty and the HP jumps
        };
        std::deque<std::optional<PlayerDisplay>> m_queue_display; // one per message in m_queue; nullopt = no change
        int m_shown_level = 0;
        int m_shown_max_hp = 1;
        float m_exp_target = 0.f;
        //claude: level-up display done
};

//claude: party
// Debug: your party's first Pokémon that can fight against a random Pokémon from the test data.
// If the party is empty, a random test Pokémon (four fixed moves) joins it first.
// Returns nullptr if nobody in the party can fight.
std::unique_ptr<BattleScene> makeTestBattle(Party& party);
//claude: party done
//claude: battle scene done
