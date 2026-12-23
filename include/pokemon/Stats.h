#pragma once

struct BaseStats {
    int hp;
    int attack;
    int defence;
    int spAttack;
    int spDefence;
    int speed;
};


struct CalculatedStats {
    int hp;
    int attack;
    int defence;
    int spAttack;
    int spDefence;
    int speed;
};


struct BattleStages {
    int attack;
    int defence;
    int spAttack;
    int spDefence;
    int speed;
    int accuracy;
    int evasion;
};


double stageToMultiplier (int stage);

//claude: ivs evs natures
// Individual values: fixed per Pokémon, 0-31 per stat, rolled when it is made
struct IVs {
    int hp = 0;
    int attack = 0;
    int defence = 0;
    int spAttack = 0;
    int spDefence = 0;
    int speed = 0;
};

// Effort values: earned in battle, 0-252 per stat and 510 in total
struct EVs {
    int hp = 0;
    int attack = 0;
    int defence = 0;
    int spAttack = 0;
    int spDefence = 0;
    int speed = 0;
};

constexpr int max_iv = 31;
constexpr int max_ev = 252;
constexpr int max_ev_total = 510;

// The 25 natures in the games' order (index = personality % 25).
// Nature n raises stat n / 5 and lowers stat n % 5, in the order of NatureStat;
// when they're the same stat (Hardy, Docile, Serious, Bashful, Quirky) nothing changes.
enum class Nature {
    Hardy, Lonely, Brave, Adamant, Naughty,
    Bold, Docile, Relaxed, Impish, Lax,
    Timid, Hasty, Serious, Jolly, Naive,
    Modest, Mild, Quiet, Bashful, Rash,
    Calm, Gentle, Sassy, Careful, Quirky
};
constexpr int nature_count = 25;

enum class NatureStat { Attack, Defence, Speed, SpAttack, SpDefence };

// the stat after the nature: +10 % if the nature raises it, -10 % if it lowers it (rounded down)
int applyNature(int value, Nature nature, NatureStat stat);
//claude: ivs evs natures done
