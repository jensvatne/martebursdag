#pragma once
#include "pokemon/Pokemon.h"
#include "misc/Status.h"
#include <string> //claude: battle log
#include <vector> //claude: battle log
#include <optional> //claude: more moves
#include "move/Special_effect.h" //claude: more moves

//claude: battle scene
// one battle message, with both Pokémon's HP at the moment it was written
// (so a UI can lower the HP bars in step with the text)
struct BattleMessage {
    std::string text;
    int hp1 = 0;
    int hp2 = 0;
};
//claude: battle scene done

struct MoveResult {
    std::string moveName;
    int damage;
    bool hit;
    bool crit;
    double type_multiplier;
    Status status_applied;
    bool flinched;
    bool protect;
    int recoil;
    int drain;
    int healing;
    bool status;
    Type moveType;
    std::string note = "";  // shown right after "X brukte M!" (Magnitude's strength, a one-hit KO) //claude: more moves
    bool followup = false;  // the 2nd-5th hit of a multi-hit move: no "brukte" or effectiveness text //claude: more moves
};

//claude: more moves
// Battle-only state of one side, for the moves that need it. Cleared when a new Pokémon comes out on that
// side (Simulator::switchedIn), except Reflect, Light Screen, Mist and Safeguard, which protect the side.
struct SideState {
    bool seeded = false;                 // Leech Seed
    int trap_turns = 0;                  // Wrap, Bind, Fire Spin, ...
    std::string trap_move;
    int last_move = -1;                  // index of the last move used (Disable, Spite)
    int disabled_move = -1;
    int disable_turns = 0;
    bool focus_energy = false;
    bool recharging = false;             // after Hyper Beam
    int locked_move = -1;                // Thrash or a two-turn move: used again next turn without choosing
    int locked_turns = 0;
    bool semi_invulnerable = false;      // underground (Dig) or in the air (Fly, Bounce)
    std::string hidden_by;
    int reflect_turns = 0;
    int light_screen_turns = 0;
    int mist_turns = 0;
    int safeguard_turns = 0;
    bool cursed = false;
    bool identified = false;             // Foresight / Odor Sleuth
    bool charged = false;                // Charge: the next Electric move is twice as strong
    bool mud_sport = false;
    bool water_sport = false;
    bool ingrain = false;
    int yawn_turns = 0;
    bool damaged_this_turn = false;      // Revenge
    int turns_out = 0;                   // Fake Out only works on the first turn
    std::optional<Pokemon> before_transform;
};
//claude: more moves done

class Simulator {
    public:
        Simulator(Pokemon& pokemon1, Pokemon& pokemon2);
        void runTurn(int moveIndex_p1, int moveIndex_p2);
        MoveResult applyMove(Move& move, Pokemon& pokemon1, Pokemon& pokemon2);
        void applyEndOfTurn(Move& move, Pokemon& pokemon1, Pokemon& pokemon2);
        bool executeTurn(Move& move, Pokemon& attacker, Pokemon& defender);
        bool isValidMoveCheck(Pokemon& pokemon, int moveIndex);
        bool applyDamage(MoveResult& moveResult, Pokemon& attacker, Pokemon& defender);
        bool checkStatus(Pokemon& attacker);
        bool isImmuneToStatus(Pokemon& pokemon, Status status);
        void applyStatusDamage(Pokemon& pokemon);

        //claude: battle log
        // The engine no longer prints or reads anything: the battle scene calls runTurn once per turn
        // and then shows the messages from takeMessages() one by one.
        std::vector<std::string> takeMessages();    // everything that happened since the last call, oldest first; clears the log
        std::vector<BattleMessage> takeBattleMessages(); // the same, with HP snapshots; clears the log //claude: battle scene
        bool isOver();                              // true once one of the two has fainted
        int getWinner();                            // 1 or 2; 0 while the battle goes on, or if both fainted
        bool mustStruggle(Pokemon& pokemon);        // true if no move except index 0 (Struggle) has PP left
        //claude: battle log done
        void runEnemyOnlyTurn(int moveIndex_p2);    // a turn where only pokemon 2 acts (the player failed to run away) //claude: run away

        //claude: more moves
        void setWildBattle(bool wild);              // Teleport, Roar and Whirlwind end a wild battle; elsewhere they fail
        bool hasFled() const;                       // a wild battle was ended by Teleport/Roar/Whirlwind (isOver() is true)
        bool hasForcedMove(Pokemon& pokemon);       // recharging, or in the middle of Thrash or a two-turn move: no menu this turn
        bool canSelectMove(Pokemon& pokemon, int index); // has PP and isn't disabled
        void switchedIn(Pokemon& pokemon);          // a new Pokémon took this side's place (the trainer's next one)
        void undoTransform(Pokemon& pokemon);       // call before saving a Pokémon that may have used Transform
        //claude: more moves done

    private:
        void log(const std::string& message); //claude: battle log

        //claude: more moves
        SideState& stateOf(const Pokemon& pokemon);
        Pokemon& opponentOf(const Pokemon& pokemon);
        int moveIndexOf(Pokemon& pokemon, const Move& move);
        int movePower(const Move& move, Pokemon& attacker, Pokemon& defender, std::string& note);
        bool failsBeforeHitting(const Move& move, Pokemon& attacker, Pokemon& defender);
        bool useStatusEffect(Move& move, Pokemon& attacker, Pokemon& defender, const MoveResult& result);
        void afterHit(Move& move, Pokemon& attacker, Pokemon& defender, MoveResult& result);
        void finishMove(const Move& move, int move_index, Pokemon& attacker, const MoveResult& result, bool continuing);
        void applyEndOfTurnEffects(Pokemon& pokemon);
        void hurt(Pokemon& pokemon, int amount, const std::string& message);
        //claude: battle text
        void changeStat(Pokemon& pokemon, StatChange stat, int magnitude); // changes a stat stage and says so ("Angrepet til X steg!")
        void logStatusInflicted(const Pokemon& pokemon, Status status);    // "X ble forgiftet!" etc.
        //claude: battle text done
        int roll(int min, int max);
        int rollHits();

        SideState m_sides[2];
        bool m_wild = false;
        bool m_fled = false;
        //claude: more moves done

        Pokemon& m_pokemon1;
        Pokemon& m_pokemon2;
        std::vector<BattleMessage> m_messages; //claude: battle log (messages waiting to be shown) //claude: battle scene (now with HP snapshots)
};
