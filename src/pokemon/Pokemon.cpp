#include "pokemon/Pokemon.h"
#include <stdexcept>
#include <iostream>
#include <algorithm> //claude: ivs evs natures

//startverdier
Pokemon::Pokemon(std::string name,
            Type type_1,
            Type type_2,
            int level,
            BaseStats baseStats,
            BattleStages battlestages) :

    m_name{name},
    m_species{name}, //claude: nickname
    m_type_1{type_1},
    m_type_2{type_2},
    m_level{level},
    m_baseStats{baseStats},
    m_calculatedStats{},
    m_battleStages{0,0,0,0,0,0,0},
    m_status{Status::None},
    m_toxicCounter{0},
    m_sleepCounter{0},
    m_isFlinched{false},
    m_isProtected{false},
    m_consecutiveProtect{0},
    m_confusionCounter{0},
    m_isConfused{false}
{
    //formler for hvordan stats til pokemon regens ut
    computeStats(); //claude: ivs evs natures (replaces the six formulas, which now also use IVs, EVs and nature)

    m_curr_HP = m_calculatedStats.hp;
}

//claude: ivs evs natures
// HP = floor((2*base + IV + floor(EV/4)) * level / 100) + level + 10
// other = floor((floor((2*base + IV + floor(EV/4)) * level / 100) + 5) * nature)
void Pokemon::computeStats() {
    auto core = [this](int base, int iv, int ev) {
        return (2 * base + iv + ev / 4) * m_level / 100;
    };

    m_calculatedStats.hp = core(m_baseStats.hp, m_ivs.hp, m_evs.hp) + m_level + 10;
    m_calculatedStats.attack = applyNature(core(m_baseStats.attack, m_ivs.attack, m_evs.attack) + 5, m_nature, NatureStat::Attack);
    m_calculatedStats.defence = applyNature(core(m_baseStats.defence, m_ivs.defence, m_evs.defence) + 5, m_nature, NatureStat::Defence);
    m_calculatedStats.spAttack = applyNature(core(m_baseStats.spAttack, m_ivs.spAttack, m_evs.spAttack) + 5, m_nature, NatureStat::SpAttack);
    m_calculatedStats.spDefence = applyNature(core(m_baseStats.spDefence, m_ivs.spDefence, m_evs.spDefence) + 5, m_nature, NatureStat::SpDefence);
    m_calculatedStats.speed = applyNature(core(m_baseStats.speed, m_ivs.speed, m_evs.speed) + 5, m_nature, NatureStat::Speed);
}

void Pokemon::recalculateStats() {
    const int hp_lost = m_calculatedStats.hp - m_curr_HP;
    computeStats();
    if (m_curr_HP > 0) m_curr_HP = std::max(1, m_calculatedStats.hp - hp_lost);
}

void Pokemon::setIVs(const IVs& ivs) {
    auto clampIv = [](int value) { return std::clamp(value, 0, max_iv); };
    m_ivs = {clampIv(ivs.hp), clampIv(ivs.attack), clampIv(ivs.defence),
             clampIv(ivs.spAttack), clampIv(ivs.spDefence), clampIv(ivs.speed)};
    recalculateStats();
}

void Pokemon::setNature(Nature nature) {
    m_nature = nature;
    recalculateStats();
}

void Pokemon::addEVs(const EVs& gained) {
    int total = m_evs.hp + m_evs.attack + m_evs.defence + m_evs.spAttack + m_evs.spDefence + m_evs.speed;

    // adds as much as both caps allow, stat by stat in this order
    auto add = [&total](int& stat, int amount) {
        amount = std::clamp(amount, 0, std::min(max_ev - stat, max_ev_total - total));
        stat += amount;
        total += amount;
    };
    add(m_evs.hp, gained.hp);
    add(m_evs.attack, gained.attack);
    add(m_evs.defence, gained.defence);
    add(m_evs.spAttack, gained.spAttack);
    add(m_evs.spDefence, gained.spDefence);
    add(m_evs.speed, gained.speed);

    recalculateStats();
}

//claude: more moves
void Pokemon::transformInto(const Pokemon& target) {
    m_type_1 = target.m_type_1;
    m_type_2 = target.m_type_2;
    const int hp = m_calculatedStats.hp;
    m_calculatedStats = target.m_calculatedStats;
    m_calculatedStats.hp = hp;
    m_battleStages = target.m_battleStages;
    m_moves = target.m_moves;
    for (std::size_t i = 1; i < m_moves.size(); i++) m_moves[i].setPP(5); // index 0 is Struggle
}

void Pokemon::undoTransform(const Pokemon& original) {
    m_type_1 = original.m_type_1;
    m_type_2 = original.m_type_2;
    m_moves = original.m_moves;
    recalculateStats();
}
//claude: more moves done

IVs Pokemon::getIVs() const { return m_ivs; }
EVs Pokemon::getEVs() const { return m_evs; }
Nature Pokemon::getNature() const { return m_nature; }
//claude: ivs evs natures done

//claude: trainers
void Pokemon::fullRestore() {
    m_curr_HP = m_calculatedStats.hp;
    for (Move& move : m_moves) move.restorePP();

    m_status = Status::None;
    m_toxicCounter = 0;
    m_sleepCounter = 0;
    m_isConfused = false;
    m_confusionCounter = 0;
    m_isFlinched = false;
    m_isProtected = false;
    m_consecutiveProtect = 0;
    resetBattleStage();
}
//claude: trainers done

//claude: exp
int Pokemon::getExp() const { return m_exp; }
void Pokemon::setExp(int exp) { m_exp = std::max(exp, 0); }

void Pokemon::setLevel(int level) {
    m_level = std::clamp(level, 1, 100);
    recalculateStats();
}

bool Pokemon::knowsMove(const std::string& name) const {
    for (const Move& move : m_moves) {
        if (move.getName() == name) return true;
    }
    return false;
}

void Pokemon::evolveInto(const std::string& species, Type type_1, Type type_2, const BaseStats& base_stats) {
    const bool has_nickname = m_name != m_species;
    m_species = species;
    if (!has_nickname) m_name = species;
    m_type_1 = type_1;
    m_type_2 = type_2;
    m_baseStats = base_stats;
    recalculateStats();
}
//claude: exp done

//moveset
void Pokemon::addMove (Move move) {if (m_moves.size() < 5){m_moves.push_back(move);};} //legger til trekk i m_moves-vector
void Pokemon::setMoves(std::vector<Move> moves) { m_moves = std::move(moves); } //claude: save game
Move& Pokemon::getMove(int index) {
    if (index < 0 || index >= (int)m_moves.size()) {
        throw std::out_of_range(m_name + " har ikke trekk på index " + std::to_string(index));
    }
    return m_moves[index];
}

//battle
void Pokemon::tookDamage(int damage) { //trekker fra damage (en variabel som regnes ut i simulatordel) fra HP
    m_curr_HP -= damage;
    if (m_curr_HP < 0) {
        m_curr_HP = 0;
    }
}

void Pokemon::healDamage(int healing) {
    m_curr_HP += healing;
    if (m_curr_HP > m_calculatedStats.hp) {
        m_curr_HP = m_calculatedStats.hp;
    }
}


bool Pokemon::hasFainted() const {return m_curr_HP < 1;} //sjekker om pokemon har faintet //claude: party (made const)

//status
void Pokemon::setStatus(Status status) {m_status = status;} //sette status til noe spesifikt (kan være none)
void Pokemon::setToxicCounter(int toxicCounter) {m_toxicCounter = toxicCounter;} //sette toxicCounter til noe spesifikt
void Pokemon::setSleepCounter(int sleepCounter) {m_sleepCounter = sleepCounter;} //sette sleepCounter til noe spesifikt
void Pokemon::incrementToxicCounter() {m_toxicCounter += 1;}//øke toxiccounter med 1
void Pokemon::deIncrementSleepCounter() {m_sleepCounter -= 1;};//senke sleepCounter med 1
void Pokemon::deIncrementConfusionCounter() {m_confusionCounter -= 1;}

//battlestate
void Pokemon::setIsFlinched(bool isFlinched) {m_isFlinched = isFlinched;}
void Pokemon::setIsProtected(bool isProtected) {m_isProtected = isProtected;}
void Pokemon::setIsConfused(bool isConfused) {m_isConfused = isConfused;}
void Pokemon::incrementConsecutiveProtect() {m_consecutiveProtect += 1;}
void Pokemon::resetConsecutiveProtect() {m_consecutiveProtect = 0;}
void Pokemon::setConfuisionCounter(int confusionCounter) { m_confusionCounter = confusionCounter; };

//battlestages
int Pokemon::clamp(int value) {
    if (value > 6) return 6;
    if (value < -6) return -6;
    return value;
}

void Pokemon::applyAndClamp(int& stage, int magnitude, const std::string& statName) {
    int before = stage;
    stage += magnitude;
    stage = clamp(stage);
    if (stage == before) {
        if (magnitude > 0) {
            std::cout << m_name << "'s " << statName << " won't go any higher!\n";
        } else {
            std::cout << m_name << "'s " << statName << " won't go any lower!\n";
        }
    }
}

void Pokemon::applyStatChange(StatChange stat, int magnitude) {
    switch (stat) {
        case StatChange::Attack:    applyAndClamp(m_battleStages.attack,    magnitude, "Attack");   break;
        case StatChange::Defense:   applyAndClamp(m_battleStages.defence,   magnitude, "Defense");  break;
        case StatChange::SpAttack:  applyAndClamp(m_battleStages.spAttack,  magnitude, "Sp. Atk"); break;
        case StatChange::SpDefence: applyAndClamp(m_battleStages.spDefence, magnitude, "Sp. Def"); break;
        case StatChange::Speed:     applyAndClamp(m_battleStages.speed,     magnitude, "Speed");    break;
        case StatChange::Accuracy:  applyAndClamp(m_battleStages.accuracy,  magnitude, "Accuracy"); break;
        case StatChange::Evasion:   applyAndClamp(m_battleStages.evasion,   magnitude, "Evasion");  break;
        case StatChange::AllStats:
            applyAndClamp(m_battleStages.attack,    magnitude, "Attack");
            applyAndClamp(m_battleStages.defence,   magnitude, "Defense");
            applyAndClamp(m_battleStages.spAttack,  magnitude, "Sp. Atk");
            applyAndClamp(m_battleStages.spDefence, magnitude, "Sp. Def");
            applyAndClamp(m_battleStages.speed,     magnitude, "Speed");
            break;
            case StatChange::None: break;
        }
}
void Pokemon::resetBattleStage() {m_battleStages={0,0,0,0,0,0,0};}

//get-funksjoner
// basis
std::string Pokemon::getName() const { return m_name; }
//claude: nickname
std::string Pokemon::getSpecies() const { return m_species; }
void Pokemon::setNickname(const std::string& nickname) { m_name = nickname.empty() ? m_species : nickname; }
//claude: nickname done
Type Pokemon::getType1() const { return m_type_1; }
Type Pokemon::getType2() const { return m_type_2; }
int Pokemon::getCurrHP() const { return m_curr_HP; }
int Pokemon::getLevel() const { return m_level; }

// moveset
std::vector<Move> Pokemon::getMoves() const { return m_moves; }

// status
Status Pokemon::getStatus() const { return m_status; }
int Pokemon::getToxicCounter() const { return m_toxicCounter; }
int Pokemon::getSleepCounter() const { return m_sleepCounter; }
bool Pokemon::getIsFlinched() const { return m_isFlinched; }
bool Pokemon::getIsConfused() const { return m_isConfused; }
int Pokemon::getConfusionCounter() const { return m_confusionCounter; }
bool Pokemon::getIsProtected() const { return m_isProtected; }
int Pokemon::getConsecutiveProtect() const { return m_consecutiveProtect; }

// stats
BaseStats Pokemon::getBaseStats() const { return m_baseStats; }
CalculatedStats Pokemon::getCalculatedStats() const { return m_calculatedStats; }
BattleStages Pokemon::getBattleStages() const { return m_battleStages; }
