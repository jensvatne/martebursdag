#pragma once
#include <string>
#include <vector>
#include "misc/Type.h"
#include "misc/Status.h"
#include "pokemon/Stats.h"
#include "move/Move.h"

class Pokemon {

    public:
        Pokemon(std::string name,
            Type type_1,
            Type type_2,
            int level,
            BaseStats baseStats,
            BattleStages battleStages);

        // moveset
        void addMove(Move move);
        void setMoves(std::vector<Move> moves); //claude: save game (replaces the whole moveset, Struggle at index 0 included)
        Move& getMove(int index);

        // battle
        void tookDamage(int damage);
        void healDamage(int healing);
        bool hasFainted() const; //claude: party (made const so Party can call it)

        // status
        void setStatus(Status status);
        void setToxicCounter(int toxicCounter);
        void setSleepCounter(int sleepCounter);
        void setIsConfused(bool isConfused);
        void incrementToxicCounter();
        void deIncrementSleepCounter();
        void deIncrementConfusionCounter();

        // battle state
        void setIsFlinched(bool isFlinched);
        void setIsProtected(bool isProtected);
        void incrementConsecutiveProtect();
        void resetConsecutiveProtect();
        void setConfuisionCounter(int confusionCounter);

        //battlestages
        int clamp(int value);
        void applyAndClamp(int& stage, int magnitude, const std::string& statName);
        void applyStatChange(StatChange stat, int magnitude);
        void resetBattleStage();

        // get-funksjoner:
        // basis
        std::string getName() const;
        //claude: nickname
        std::string getSpecies() const;                 // the species from the data file; getName() is the shown name (nickname or species)
        void setNickname(const std::string& nickname);  // empty = go back to the species name
        //claude: nickname done
        Type getType1() const;
        Type getType2() const;
        int getCurrHP() const;
        int getLevel() const;

        // moveset
        std::vector<Move> getMoves() const;

        // status
        Status getStatus() const;
        int getToxicCounter() const;
        int getSleepCounter() const;
        bool getIsFlinched() const;
        bool getIsConfused() const;
        int getConfusionCounter() const;
        bool getIsProtected() const;
        int getConsecutiveProtect() const;

        //stats
        BaseStats getBaseStats() const;
        CalculatedStats getCalculatedStats() const;
        BattleStages getBattleStages() const;

        //claude: ivs evs natures
        // each of these recalculates the stats; HP lost so far stays lost (a fainted Pokémon stays at 0)
        void setIVs(const IVs& ivs);        // clamped to 0-31
        void setNature(Nature nature);
        void addEVs(const EVs& gained);     // each stat up to 252, never more than 510 in total
        IVs getIVs() const;
        EVs getEVs() const;
        Nature getNature() const;
        //claude: ivs evs natures done
        void fullRestore(); // full HP and PP, no status or battle state //claude: trainers

        //claude: exp
        int getExp() const;                             // total EXP (see pokemon/Leveling.h)
        void setExp(int exp);
        void setLevel(int level);                       // recalculates the stats; HP lost so far stays lost
        bool knowsMove(const std::string& name) const;
        // becomes another species: name (unless it has a nickname), types and base stats change;
        // level, EXP, IVs, EVs, nature, moves, HP lost and status stay
        void evolveInto(const std::string& species, Type type_1, Type type_2, const BaseStats& base_stats);
        //claude: exp done

        //claude: more moves
        // Transform: types, stats (not HP), stat stages and moves (5 PP each) become the target's
        void transformInto(const Pokemon& target);
        // back to itself after Transform: types and moves from `original`, stats recalculated (HP lost stays)
        void undoTransform(const Pokemon& original);
        //claude: more moves done

    private:
        //claude: ivs evs natures
        void computeStats();        // fills m_calculatedStats from base stats, IVs, EVs, nature and level
        void recalculateStats();    // computeStats, keeping the HP lost
        //claude: ivs evs natures done
        std::string m_name;
        std::string m_species; //claude: nickname (m_name is what's shown, this stays the species)
        Type m_type_1;
        Type m_type_2;
        int m_curr_HP;

        //moveset
        std::vector<Move> m_moves;

        //statuseffekter
        Status m_status;
        int m_toxicCounter;
        int m_sleepCounter;
        bool m_isFlinched;
        bool m_isConfused;
        int m_confusionCounter;
        bool m_isProtected;
        int m_consecutiveProtect;

        //stats (statistikk)
        int m_level;
        BaseStats m_baseStats;
        CalculatedStats m_calculatedStats;
        BattleStages m_battleStages;
        //claude: ivs evs natures
        IVs m_ivs{};
        EVs m_evs{};
        Nature m_nature = Nature::Hardy;
        //claude: ivs evs natures done
        int m_exp = 0; //claude: exp
};
