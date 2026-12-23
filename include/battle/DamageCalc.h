#pragma once
#include "move/Category_moves.h"
#include "pokemon/Stats.h"
#include "misc/Status.h"
#include "misc/Type.h"

bool isCrit(bool highCrit);
bool isCritAtStage(int stage); // Fire Red's table: stage 0 = 1/16, 1 = 1/8, 2 = 1/4, 3 = 1/3, 4+ = 1/2 //claude: more moves

int damageCalculator(int power,
    Category category,
    CalculatedStats calculatedStatsAttack,
    CalculatedStats calculatedStatsDefence,
    BattleStages battleStagesAttack,
    BattleStages battleStagesDefence,
    Status statusAttack,
    Type moveType,
    Type pokemonAttackType1,
    Type pokemonAttackType2,
    Type pokemonDefenceType1,
    Type pokemonDefenceType2,
    double typeEffectiveness,
    bool isCrit,
    int level
);
