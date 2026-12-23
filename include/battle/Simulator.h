#pragma once
#include "pokemon/Pokemon.h"
#include "misc/Status.h"
#include <string> //claude: battle log
#include <vector> //claude: battle log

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
};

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
        bool isOver();                              // true once one of the two has fainted
        int getWinner();                            // 1 or 2; 0 while the battle goes on, or if both fainted
        bool mustStruggle(Pokemon& pokemon);        // true if no move except index 0 (Struggle) has PP left
        //claude: battle log done

    private:
        void log(const std::string& message); //claude: battle log

        Pokemon& m_pokemon1;
        Pokemon& m_pokemon2;
        std::vector<std::string> m_messages; //claude: battle log (messages waiting to be shown)
};
