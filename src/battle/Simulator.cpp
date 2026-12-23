#include "battle/Simulator.h"
#include "move/Move.h"
#include "move/Special_effect.h"
#include "battle/DamageCalc.h"
#include "battle/StatusDamage.h"
#include "pokemon/Stats.h"
#include "typechart/TypeChart.h"
#include <iostream>
#include <random>

Simulator::Simulator(Pokemon& pokemon1, Pokemon& pokemon2) : m_pokemon1{pokemon1}, m_pokemon2{pokemon2} {}

//claude: battle log (runBattle with its cin loop was removed: the battle scene calls runTurn once per turn)

void Simulator::runTurn(int moveIndex_p1, int moveIndex_p2) {
    int speed_p1 = m_pokemon1.getCalculatedStats().speed;
    int speed_p2 = m_pokemon2.getCalculatedStats().speed;

    m_pokemon1.setIsProtected(false);
    m_pokemon2.setIsProtected(false);

    if (m_pokemon1.getStatus() == Status::Paralyzed) {
        speed_p1 = speed_p1 / 2;
    }

    if (m_pokemon2.getStatus() == Status::Paralyzed) {
        speed_p2 = speed_p2 / 2;
    }

    Move& move_p1 = m_pokemon1.getMove(moveIndex_p1);
    Move& move_p2 = m_pokemon2.getMove(moveIndex_p2);

    if (move_p1.getPriority() == move_p2.getPriority()) {

        if (speed_p1 > speed_p2) {

            bool flinched = executeTurn(move_p1, m_pokemon1, m_pokemon2);

            if (!flinched && !m_pokemon2.hasFainted() && !m_pokemon1.hasFainted()) {
                executeTurn(move_p2, m_pokemon2, m_pokemon1);
            }

        } else if (speed_p1 < speed_p2) {

            bool flinched = executeTurn(move_p2, m_pokemon2, m_pokemon1);

            if (!flinched && !m_pokemon1.hasFainted() && !m_pokemon2.hasFainted()) {
                executeTurn(move_p1, m_pokemon1, m_pokemon2);
            }

        } else {

        std::random_device rd;
        std::default_random_engine generator(rd());
        std::uniform_int_distribution<int> distrib(0, 99);

        int roll = distrib(generator);
        if (roll < 50) {

            bool flinched = executeTurn(move_p1, m_pokemon1, m_pokemon2);

            if (!flinched && !m_pokemon2.hasFainted() && !m_pokemon1.hasFainted()) {
                executeTurn(move_p2, m_pokemon2, m_pokemon1);
            }

        } else {

            bool flinched = executeTurn(move_p2, m_pokemon2, m_pokemon1);

            if (!flinched && !m_pokemon1.hasFainted() && !m_pokemon2.hasFainted()) {
                executeTurn(move_p1, m_pokemon1, m_pokemon2);
            }
        }
    }

    } else if (move_p1.getPriority() > move_p2.getPriority()) {

        bool flinched = executeTurn(move_p1, m_pokemon1, m_pokemon2);

        if (!flinched && !m_pokemon2.hasFainted() && !m_pokemon1.hasFainted()) {
            executeTurn(move_p2, m_pokemon2, m_pokemon1);
        }

    } else if (move_p1.getPriority() < move_p2.getPriority()) {

        bool flinched = executeTurn(move_p2, m_pokemon2, m_pokemon1);

        if (!flinched && !m_pokemon1.hasFainted() && !m_pokemon2.hasFainted()) {
            executeTurn(move_p1, m_pokemon1, m_pokemon2);
        }

    }

    applyStatusDamage(m_pokemon1);
    applyStatusDamage(m_pokemon2);

}

//claude: run away
// the player's turn went to a failed escape: only pokemon 2 moves, then end-of-turn damage as usual
void Simulator::runEnemyOnlyTurn(int moveIndex_p2) {
    m_pokemon1.setIsProtected(false);
    m_pokemon2.setIsProtected(false);

    executeTurn(m_pokemon2.getMove(moveIndex_p2), m_pokemon2, m_pokemon1);

    applyStatusDamage(m_pokemon1);
    applyStatusDamage(m_pokemon2);
}
//claude: run away done

MoveResult Simulator::applyMove(Move& move, Pokemon& pokemon1, Pokemon& pokemon2){

    std::string moveName = move.getName();

    Type moveType = move.getType();

    std::random_device rd;
    std::default_random_engine generator(rd());
    std::uniform_int_distribution<int> distrib(0, 99);

    bool crit = isCrit(move.getHighCrit());

    double type_multiplier = getTypeEffectiveness(pokemon2.getType1(), pokemon2.getType2(), move.getType());

    int damage = damageCalculator
(
    move.getPower(),
    move.getCategory(),
    pokemon1.getCalculatedStats(),
    pokemon2.getCalculatedStats(),
    pokemon1.getBattleStages(),
    pokemon2.getBattleStages(),
    pokemon1.getStatus(),
    move.getType(),
    pokemon1.getType1(),
    pokemon1.getType2(),
    pokemon2.getType1(),
    pokemon2.getType2(),
    type_multiplier,
    crit,
    pokemon1.getLevel()
);

    int roll1 = distrib(generator);

    double effectiveAccuracy = move.getAccuracy()
        * stageToMultiplier(pokemon1.getBattleStages().accuracy)
        / stageToMultiplier(pokemon2.getBattleStages().evasion);
    bool hit = roll1 < static_cast<int>(effectiveAccuracy);

    if (move.getAccuracy() == -1 || move.getAlwaysHits()) {
        hit = true;
    }

    Status status_applied = move.getStatus();

    int roll3 = distrib(generator);
    bool flinched = roll3 < move.getFlinchChance();

    bool protect = false;
    if (move.getSpecialEffect() == SpecialEffect::Protect) {
        protect = protectConsecutiveChance(pokemon1);
    }

    int recoil = move.getRecoil();
    int drain = move.getDrain();
    int healing = move.getHealing();

    bool status;
    if (move.getCategory() == Category::Status) {
        status = true;
    } else { status = false;}

    return MoveResult(moveName, damage, hit, crit, type_multiplier, status_applied, flinched, protect, recoil, drain, healing, status, moveType);
}

bool Simulator::executeTurn(Move& move, Pokemon& attacker, Pokemon& defender) {

    if (!checkStatus(attacker)) {
        return false;
    }

    if (attacker.getIsConfused()) {

        log(attacker.getName() + " er forvirret!"); //claude: battle log

        attacker.deIncrementConfusionCounter();

        if (attacker.getConfusionCounter() == 0) {

            attacker.setIsConfused(false);
            log(attacker.getName() + " er ikke forvirret lenger!"); //claude: battle log

        } else {

            std::random_device rd;
            std::default_random_engine generator(rd());
            std::uniform_int_distribution<int> distrib(0, 1);

            int roll = distrib(generator);

            if (roll == 0) {

                log(attacker.getName() + " skadet seg selv i forvirringen!"); //claude: battle log

                int level = attacker.getLevel();
                double attack = attacker.getCalculatedStats().attack * stageToMultiplier(attacker.getBattleStages().attack);
                double defence = attacker.getCalculatedStats().defence * stageToMultiplier(attacker.getBattleStages().defence);

                int confusionDamage = static_cast<int>(((2.0 * level / 5 + 2) * 40 * attack / defence) / 50 + 2);

                attacker.tookDamage(confusionDamage);

                return false;

            }

        }
    }

    MoveResult moveResult = applyMove(move, attacker, defender);

    if (move.getSpecialEffect() == SpecialEffect::Protect && !moveResult.protect) {

        log(attacker.getName() + " brukte Protect!"); //claude: battle log
        log(std::string("Men det mislyktes!")); //claude: battle log

        move.use();
        return false;
    }

    if (moveResult.protect && move.getSpecialEffect() == SpecialEffect::Protect) {
        attacker.setIsProtected(moveResult.protect);

        log(attacker.getName() + " brukte Protect!"); //claude: battle log

        move.use();

        attacker.incrementConsecutiveProtect();
        return false;
    }

    move.use();
    attacker.resetConsecutiveProtect();

    if (applyDamage(moveResult, attacker, defender)) {
        if (!defender.getIsProtected()) {
            applyEndOfTurn(move, attacker, defender);
        }
        return moveResult.flinched;
    }

    return false;
}

void Simulator::applyEndOfTurn(Move& move, Pokemon& pokemon1, Pokemon& pokemon2) {

    std::random_device rd;
    std::default_random_engine generator(rd());
    std::uniform_int_distribution<int> distrib(0, 99);

    if (move.getStatus() != Status::None) {

        int roll1 = distrib(generator);

        if (roll1 < move.getStatusChance()) {

            if (move.getStatusTarget() == true && pokemon1.getStatus() == Status::None
                && !isImmuneToStatus(pokemon1, move.getStatus())) {
                pokemon1.setStatus(move.getStatus());

                if (pokemon1.getStatus() == Status::Asleep) {
                    std::uniform_int_distribution<int> distrib2(1,4);
                    pokemon1.setSleepCounter(distrib2(generator));
                }

            } else if (move.getStatusTarget() == false && pokemon2.getStatus() == Status::None
                        && !isImmuneToStatus(pokemon2, move.getStatus())) {
                pokemon2.setStatus(move.getStatus());

                if (pokemon2.getStatus() == Status::Asleep) {
                    std::uniform_int_distribution<int> distrib2(1,4);
                    pokemon2.setSleepCounter(distrib2(generator));
                }
            }
        }
    }

    if (!move.getStatChange1().empty()){
        int roll2 = distrib(generator);
        if (roll2 < move.getStatChangeChance1()) {

            std::vector<StatChange> stats = move.getStatChange1();
            int magnitude = move.getStatChangeMagnitude1();
            bool targetSelf = move.getStatTarget1();

            for (const StatChange& stat : stats) {
                if (targetSelf) {
                    pokemon1.applyStatChange(stat, magnitude);
                } else {
                    pokemon2.applyStatChange(stat, magnitude);
                }
            }
        }
    }

    if (!move.getStatChange2().empty()){
        int roll3 = distrib(generator);
        if (roll3 < move.getStatChangeChance2()) {

            std::vector<StatChange> stats = move.getStatChange2();
            int magnitude = move.getStatChangeMagnitude2();
            bool targetSelf = move.getStatTarget2();

            for (const StatChange& stat : stats) {
                if (targetSelf) {
                    pokemon1.applyStatChange(stat, magnitude);
                } else {
                    pokemon2.applyStatChange(stat, magnitude);
                }
            }
        }
    }

    if (move.getConfusion()) {
        pokemon2.setIsConfused(true);
        pokemon2.setConfuisionCounter(2 + rand() % 4);
        log(pokemon2.getName() + " ble forvirret!"); //claude: battle log
    }

}

void Simulator::applyStatusDamage(Pokemon& pokemon) {
    if (pokemon.getStatus() == Status::Burned) {
        if (!pokemon.hasFainted()) {
            log(pokemon.getName() + " ble skadet av brannsåret!"); //claude: battle log
            pokemon.tookDamage(burnDamage(pokemon.getCalculatedStats().hp)); //claude: battle log (fix: a share of max HP, not base HP)
        }
    } else if (pokemon.getStatus() == Status::Poisoned) {
        if (!pokemon.hasFainted()) {
            log(pokemon.getName() + " ble skadet av giften!"); //claude: battle log
            pokemon.tookDamage(poisonDamage(pokemon.getCalculatedStats().hp)); //claude: battle log (fix: a share of max HP, not base HP)
        }
    } else if (pokemon.getStatus() == Status::Toxic) {
        if (!pokemon.hasFainted()) {
            log(pokemon.getName() + " ble hardt skadet av giften!"); //claude: battle log
            pokemon.tookDamage(toxicDamage(pokemon.getCalculatedStats().hp, pokemon.getToxicCounter())); //claude: battle log (fix: a share of max HP, not base HP)
            pokemon.incrementToxicCounter();
        }
    }
}


bool Simulator::isValidMoveCheck(Pokemon& pokemon, int moveIndex) {
    if (moveIndex >= 0 && moveIndex < static_cast<int>(pokemon.getMoves().size())) {
        if (pokemon.getMove(moveIndex).getCurrPP() > 0) {
            return true;
        } else {
            log(pokemon.getMove(moveIndex).getName() + " har ingen PP igjen!"); //claude: battle log
            return false;
        }
    } else {
        log("Angrep nummer " + std::to_string(moveIndex) + " finnes ikke!"); //claude: battle log
        return false;
    }
}

bool Simulator::checkStatus(Pokemon& attacker) {

    if (attacker.getStatus() == Status::Asleep) {

        attacker.deIncrementSleepCounter();

        if (attacker.getSleepCounter() == 0) {

            attacker.setStatus(Status::None);
            log(attacker.getName() + " våknet!"); //claude: battle log
            return true;

        } else {

            log(attacker.getName() + " sover tungt!"); //claude: battle log
            return false;
        }

    } else if (attacker.getStatus() == Status::Frozen) {

        std::random_device rd_freeze;
        std::default_random_engine generator(rd_freeze());
        std::uniform_int_distribution<int> distrib(0, 4);
        int roll1 = distrib(generator);

        if (roll1 == 0) {

            attacker.setStatus(Status::None);
            log(attacker.getName() + " tinte!"); //claude: battle log
            return true;

        } else {

            log(attacker.getName() + " er frosset fast!"); //claude: battle log
            return false;

        }

    } else if (attacker.getStatus() == Status::Paralyzed) {

        std::random_device rd_para;
        std::default_random_engine generator(rd_para());
        std::uniform_int_distribution<int> distrib(0, 3);
        int roll2 = distrib(generator);

        log(attacker.getName() + " er lammet!"); //claude: battle log

        if (roll2 == 0) {
            log(attacker.getName() + " klarte ikke å bevege seg på grunn av lammelsen!"); //claude: battle log
            return false;
        } else {
            return true;
        }

    } else {

        return true;

    }
}

bool Simulator::applyDamage(MoveResult& moveResult, Pokemon& attacker, Pokemon& defender) {

    if (!moveResult.hit) {
        log(attacker.getName() + " brukte " + moveResult.moveName + ", men bommet!"); //claude: battle log
        return false;
    }

    log(attacker.getName() + " brukte " + moveResult.moveName + "!"); //claude: battle log

    if (moveResult.crit && !moveResult.status) {
        log(std::string("Et kritisk treff!")); //claude: battle log
    }

    if (moveResult.type_multiplier >= 2.0 && !defender.getIsProtected() && !moveResult.status) {
        log(std::string("Det var supereffektivt!")); //claude: battle log
    } else if (moveResult.type_multiplier > 0.0 && moveResult.type_multiplier < 1.0 && !defender.getIsProtected() && !moveResult.status) {
        log(std::string("Det var ikke særlig effektivt...")); //claude: battle log
    } else if (moveResult.type_multiplier == 0.0 && !moveResult.status && !defender.getIsProtected()) {
        log(std::string("Det påvirker ikke ") + defender.getName() + "!"); //claude: battle log
        return false;
    }

    if (!defender.getIsProtected()) {

        int hpBeforeDamage = defender.getCurrHP();
        defender.tookDamage(moveResult.damage);

        if (defender.getStatus() == Status::Frozen && moveResult.moveType == Type::Fire) {
            defender.setStatus(Status::None);
            log(defender.getName() + " tinte!"); //claude: battle log
        }

        if (moveResult.recoil > 0) {
            if (moveResult.damage > hpBeforeDamage) {
                int recoilDamage = hpBeforeDamage * moveResult.recoil / 100;
                attacker.tookDamage(recoilDamage);
            } else {
                int recoilDamage = moveResult.damage * moveResult.recoil / 100;
                attacker.tookDamage(recoilDamage);
            }
            log(attacker.getName() + " ble skadet av rekylen!"); //claude: battle log
        }

        if (moveResult.drain > 0) {
            if (moveResult.damage > hpBeforeDamage) {
                int drainAmount = hpBeforeDamage * moveResult.drain / 100;
                attacker.healDamage(drainAmount);
            } else {
                int drainAmount = moveResult.damage * moveResult.drain / 100;
                attacker.healDamage(drainAmount);
            }
            log(attacker.getName() + " sugde til seg HP!"); //claude: battle log
        }

        if (moveResult.healing > 0) {
            int healAmount = attacker.getCalculatedStats().hp * moveResult.healing / 100; //claude: battle log (fix: heal a share of max HP, not base HP)
            attacker.healDamage(healAmount);
            log(attacker.getName() + " fikk tilbake HP!"); //claude: battle log
        }

        if (defender.hasFainted()) {
            log(defender.getName() + " besvimte!"); //claude: battle log
        }

    } else {

        log(defender.getName() + " beskyttet seg!"); //claude: battle log
    }

    return true;
}

bool Simulator::isImmuneToStatus(Pokemon& pokemon, Status status) {
    if (status == Status::Burned) {
        if (pokemon.getType1() == Type::Fire || pokemon.getType2() == Type::Fire) {
            log(pokemon.getName() + " kan ikke bli brent!"); //claude: battle log
            return true;
        }
    }
    if (status == Status::Paralyzed) {
        if (pokemon.getType1() == Type::Electric || pokemon.getType2() == Type::Electric) {
            log(pokemon.getName() + " kan ikke bli lammet!"); //claude: battle log
            return true;
        }
    }
    if (status == Status::Poisoned || status == Status::Toxic) {
        if (pokemon.getType1() == Type::Poison || pokemon.getType2() == Type::Poison) {
            log(pokemon.getName() + " kan ikke bli forgiftet!"); //claude: battle log
            return true;
        }
        if (pokemon.getType1() == Type::Steel || pokemon.getType2() == Type::Steel) {
            log(pokemon.getName() + " kan ikke bli forgiftet!"); //claude: battle log
            return true;
        }
    }
    return false;
}

//claude: battle log
void Simulator::log(const std::string& message) {
    m_messages.push_back(BattleMessage{message, m_pokemon1.getCurrHP(), m_pokemon2.getCurrHP()}); //claude: battle scene (stores the HP snapshot)
}

std::vector<std::string> Simulator::takeMessages() {
    //claude: battle scene (only the texts, from the messages with snapshots)
    std::vector<std::string> texts;
    for (const BattleMessage& message : takeBattleMessages()) texts.push_back(message.text);
    return texts;
    //claude: battle scene done
}

//claude: battle scene
std::vector<BattleMessage> Simulator::takeBattleMessages() {
    std::vector<BattleMessage> messages = std::move(m_messages);
    m_messages.clear();
    return messages;
}
//claude: battle scene done

bool Simulator::isOver() {
    return m_pokemon1.hasFainted() || m_pokemon2.hasFainted();
}

int Simulator::getWinner() {
    const bool first_fainted = m_pokemon1.hasFainted();
    const bool second_fainted = m_pokemon2.hasFainted();
    if (first_fainted == second_fainted) return 0;
    return first_fainted ? 2 : 1;
}

bool Simulator::mustStruggle(Pokemon& pokemon) {
    const std::vector<Move> moves = pokemon.getMoves();
    for (std::size_t i = 1; i < moves.size(); i++) {
        if (moves[i].getCurrPP() > 0) return false;
    }
    return true;
}
//claude: battle log done
