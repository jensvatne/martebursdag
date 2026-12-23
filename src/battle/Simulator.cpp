#include "battle/Simulator.h"
#include "move/Move.h"
#include "move/Special_effect.h"
#include "battle/DamageCalc.h"
#include "battle/StatusDamage.h"
#include "pokemon/Stats.h"
#include "typechart/TypeChart.h"
#include <iostream>
#include <random>
#include <algorithm> //claude: more moves
#include "pokemon/Species.h" //claude: more moves (Low Kick needs the weight)

Simulator::Simulator(Pokemon& pokemon1, Pokemon& pokemon2) : m_pokemon1{pokemon1}, m_pokemon2{pokemon2} {}

//claude: battle log (runBattle with its cin loop was removed: the battle scene calls runTurn once per turn)

void Simulator::runTurn(int moveIndex_p1, int moveIndex_p2) {
    //claude: more moves
    // a side in the middle of Thrash or a two-turn move uses it again, whatever was picked
    if (m_sides[0].locked_move >= 0) moveIndex_p1 = m_sides[0].locked_move;
    if (m_sides[1].locked_move >= 0) moveIndex_p2 = m_sides[1].locked_move;
    m_sides[0].damaged_this_turn = false;
    m_sides[1].damaged_this_turn = false;
    //claude: more moves done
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

    if (m_fled) return; //claude: more moves
    applyStatusDamage(m_pokemon1);
    applyStatusDamage(m_pokemon2);
    //claude: more moves
    applyEndOfTurnEffects(m_pokemon1);
    applyEndOfTurnEffects(m_pokemon2);
    //claude: more moves done

}

//claude: run away
// the player's turn went to a failed escape: only pokemon 2 moves, then end-of-turn damage as usual
void Simulator::runEnemyOnlyTurn(int moveIndex_p2) {
    if (m_sides[1].locked_move >= 0) moveIndex_p2 = m_sides[1].locked_move; //claude: catching (a locked Thrash/two-turn move goes on)
    m_sides[0].damaged_this_turn = false; //claude: catching
    m_sides[1].damaged_this_turn = false; //claude: catching
    m_pokemon1.setIsProtected(false);
    m_pokemon2.setIsProtected(false);

    executeTurn(m_pokemon2.getMove(moveIndex_p2), m_pokemon2, m_pokemon1);

    if (m_fled) return; //claude: catching
    applyStatusDamage(m_pokemon1);
    applyStatusDamage(m_pokemon2);
    applyEndOfTurnEffects(m_pokemon1); //claude: catching
    applyEndOfTurnEffects(m_pokemon2); //claude: catching
}
//claude: run away done

MoveResult Simulator::applyMove(Move& move, Pokemon& pokemon1, Pokemon& pokemon2){

    std::string moveName = move.getName();

    Type moveType = move.getType();

    std::random_device rd;
    std::default_random_engine generator(rd());
    std::uniform_int_distribution<int> distrib(0, 99);

    //claude: more moves (replaces: bool crit = isCrit(move.getHighCrit());)
    SideState& defender_state = stateOf(pokemon2);
    const SpecialEffect effect = move.getSpecialEffect();
    // high-crit moves are one stage up, Focus Energy two
    bool crit = isCritAtStage((move.getHighCrit() ? 1 : 0) + (stateOf(pokemon1).focus_energy ? 2 : 0));
    std::string note;
    const int power = movePower(move, pokemon1, pokemon2, note);
    //claude: more moves done

    double type_multiplier = getTypeEffectiveness(pokemon2.getType1(), pokemon2.getType2(), move.getType());
    //claude: more moves
    // Foresight / Odor Sleuth: Normal and Fighting moves hit Ghost types
    if (type_multiplier == 0.0 && defender_state.identified && (moveType == Type::Normal || moveType == Type::Fighting)) {
        type_multiplier = getTypeEffectiveness(pokemon2.getType1() == Type::Ghost ? Type::None : pokemon2.getType1(),
                                               pokemon2.getType2() == Type::Ghost ? Type::None : pokemon2.getType2(), moveType);
    }
    //claude: more moves done

    int damage = damageCalculator
(
    power, //claude: more moves (was move.getPower(); some moves work it out in battle)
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

    //claude: more moves
    // Foresight: the target's evasion boosts don't count
    if (defender_state.identified && pokemon2.getBattleStages().evasion > 0 && move.getAccuracy() != -1 && !move.getAlwaysHits()) {
        hit = roll1 < static_cast<int>(move.getAccuracy() * stageToMultiplier(pokemon1.getBattleStages().accuracy));
    }
    if (effect == SpecialEffect::OHKO) hit = roll1 < 30 + pokemon1.getLevel() - pokemon2.getLevel();

    // underground (Dig) or in the air (Fly, Bounce): only a few moves reach it
    if (defender_state.semi_invulnerable && (move.getCategory() != Category::Status || move.getAccuracy() != -1)) {
        const std::string& name = move.getName();
        const bool underground = defender_state.hidden_by == "Dig";
        const bool reaches = underground ? (name == "Earthquake" || name == "Magnitude")
                                         : (name == "Gust" || name == "Twister" || name == "Thunder" || name == "Sky Uppercut");
        if (!reaches) hit = false;
        else if (name != "Thunder" && name != "Sky Uppercut") damage *= 2;
    }

    // Reflect / Light Screen halve the damage, except for critical hits
    if (!crit && move.getCategory() == Category::Physical && defender_state.reflect_turns > 0) damage /= 2;
    if (!crit && move.getCategory() == Category::Special && defender_state.light_screen_turns > 0) damage /= 2;

    // damage that doesn't depend on the stats (type immunity still counts)
    const bool fixed_damage = effect == SpecialEffect::FixedDamage || effect == SpecialEffect::LevelDamage
        || effect == SpecialEffect::SuperFang || effect == SpecialEffect::Endeavor || effect == SpecialEffect::OHKO;
    if (effect == SpecialEffect::FixedDamage) damage = move.getPower();
    if (effect == SpecialEffect::LevelDamage) damage = pokemon1.getLevel();
    if (effect == SpecialEffect::SuperFang) damage = std::max(1, pokemon2.getCurrHP() / 2);
    if (effect == SpecialEffect::Endeavor) damage = std::max(0, pokemon2.getCurrHP() - pokemon1.getCurrHP());
    if (effect == SpecialEffect::OHKO) {
        damage = pokemon2.getCurrHP();
        note = "Et knockout-slag!";
    }
    if (fixed_damage && type_multiplier != 0.0) type_multiplier = 1.0; // no "supereffektivt" text
    if (effect == SpecialEffect::FalseSwipe) damage = std::max(0, std::min(damage, pokemon2.getCurrHP() - 1));
    //claude: more moves done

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

    return MoveResult(moveName, damage, hit, crit, type_multiplier, status_applied, flinched, protect, recoil, drain, healing, status, moveType, note); //claude: more moves (note)
}

bool Simulator::executeTurn(Move& move, Pokemon& attacker, Pokemon& defender) {

    //claude: more moves
    if (m_fled) return false;
    SideState& self = stateOf(attacker);
    const SpecialEffect effect = move.getSpecialEffect();
    const int move_index = moveIndexOf(attacker, move);
    const bool continuing = self.locked_move >= 0 && self.locked_move == move_index; // a later turn of Thrash / a two-turn move
    const bool two_turn = effect == SpecialEffect::TwoTurn || effect == SpecialEffect::SkullBash || effect == SpecialEffect::SemiInvulnerable;
    auto breakLock = [&self]() {
        self.locked_move = -1;
        self.locked_turns = 0;
        self.semi_invulnerable = false;
    };

    if (self.recharging) {
        self.recharging = false;
        log(attacker.getName() + " må hvile!");
        return false;
    }
    if (move_index >= 1 && move_index == self.disabled_move) {
        log(move.getName() + " er sperret!");
        return false;
    }
    //claude: more moves done

    if (!checkStatus(attacker)) {
        breakLock(); //claude: more moves (sleep, freezing or paralysis stops Thrash and two-turn moves)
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
                breakLock(); //claude: more moves

                return false;

            }

        }
    }

    //claude: more moves
    // first turn of a two-turn move: charge up (or dig / fly away), hit next turn
    if (two_turn && !continuing) {
        move.use();
        self.last_move = move_index;
        log(attacker.getName() + " brukte " + move.getName() + "!");
        const std::string& name = move.getName();
        if (name == "Solar Beam") log(attacker.getName() + " tok inn sollys!");
        else if (name == "Skull Bash") log(attacker.getName() + " senket hodet!");
        else if (name == "Sky Attack") log(attacker.getName() + " ble omgitt av et sterkt lys!");
        else if (name == "Dig") log(attacker.getName() + " gravde seg ned i bakken!");
        else if (name == "Fly") log(attacker.getName() + " fløy høyt opp!");
        else if (name == "Bounce") log(attacker.getName() + " hoppet høyt opp!");
        else log(attacker.getName() + " lader opp!");
        self.locked_move = move_index;
        self.locked_turns = 1;
        if (effect == SpecialEffect::SemiInvulnerable) {
            self.semi_invulnerable = true;
            self.hidden_by = name;
        }
        if (effect == SpecialEffect::SkullBash) changeStat(attacker, StatChange::Defense, 1); //claude: battle text (was attacker.applyStatChange)
        return false;
    }
    if (two_turn) self.semi_invulnerable = false; // comes back and hits
    //claude: more moves done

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

    if (!continuing) move.use(); //claude: more moves (Thrash and two-turn moves only use PP on the first turn)
    attacker.resetConsecutiveProtect();

    //claude: more moves
    self.last_move = move_index;
    // status moves with their own effect; after Transform `move` no longer exists, so return right away
    if (useStatusEffect(move, attacker, defender, moveResult)) return false;
    if (failsBeforeHitting(move, attacker, defender)) return false;
    //claude: more moves done

    if (applyDamage(moveResult, attacker, defender)) {
        afterHit(move, attacker, defender, moveResult); //claude: more moves (more hits, trapping, recharge, Tri Attack)
        if (!defender.getIsProtected()) {
            applyEndOfTurn(move, attacker, defender);
        }
        finishMove(move, move_index, attacker, moveResult, continuing); //claude: more moves
        return moveResult.flinched;
    }

    finishMove(move, move_index, attacker, moveResult, continuing); //claude: more moves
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
                logStatusInflicted(pokemon1, move.getStatus()); //claude: battle text

                if (pokemon1.getStatus() == Status::Asleep) {
                    std::uniform_int_distribution<int> distrib2(1,4);
                    pokemon1.setSleepCounter(distrib2(generator));
                }

            } else if (move.getStatusTarget() == false && pokemon2.getStatus() == Status::None
                        && stateOf(pokemon2).safeguard_turns == 0 //claude: more moves (Safeguard)
                        && !pokemon2.hasFainted() //claude: battle text (no burn on a fainted Pokémon)
                        && !isImmuneToStatus(pokemon2, move.getStatus())) {
                pokemon2.setStatus(move.getStatus());
                logStatusInflicted(pokemon2, move.getStatus()); //claude: battle text

                if (pokemon2.getStatus() == Status::Asleep) {
                    std::uniform_int_distribution<int> distrib2(1,4);
                    pokemon2.setSleepCounter(distrib2(generator));
                }
            }
            //claude: battle text
            // a status move (Thunder Wave, Sleep Powder, ...) that didn't work says why
            else if (move.getCategory() == Category::Status && move.getStatusTarget() == false) {
                if (stateOf(pokemon2).safeguard_turns > 0) log(pokemon2.getName() + " er beskyttet av Safeguard!");
                else if (pokemon2.getStatus() != Status::None) log("Men det mislyktes!");
            }
            //claude: battle text done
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
                    changeStat(pokemon1, stat, magnitude); //claude: battle text (was pokemon1.applyStatChange)
                } else {
                    if (magnitude > 0 || stateOf(pokemon2).mist_turns == 0) changeStat(pokemon2, stat, magnitude); //claude: more moves (Mist) //claude: battle text (was pokemon2.applyStatChange)
                    else if (move.getCategory() == Category::Status) log(pokemon2.getName() + " er beskyttet av Mist!"); //claude: battle text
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
                    changeStat(pokemon1, stat, magnitude); //claude: battle text (was pokemon1.applyStatChange)
                } else {
                    if (magnitude > 0 || stateOf(pokemon2).mist_turns == 0) changeStat(pokemon2, stat, magnitude); //claude: more moves (Mist) //claude: battle text (was pokemon2.applyStatChange)
                    else if (move.getCategory() == Category::Status) log(pokemon2.getName() + " er beskyttet av Mist!"); //claude: battle text
                }
            }
        }
    }

    //claude: more moves (the chance counts now, and not when already confused or behind Safeguard)
    if (move.getConfusion() && distrib(generator) < move.getConfusionChance()
        && !pokemon2.getIsConfused() && stateOf(pokemon2).safeguard_turns == 0 && !pokemon2.hasFainted()) { //claude: battle text (hasFainted)
        pokemon2.setIsConfused(true);
        pokemon2.setConfuisionCounter(2 + rand() % 4);
        log(pokemon2.getName() + " ble forvirret!"); //claude: battle log
    }
    //claude: battle text
    else if (move.getConfusion() && move.getCategory() == Category::Status) {
        if (pokemon2.getIsConfused()) log(pokemon2.getName() + " er allerede forvirret!");
        else if (stateOf(pokemon2).safeguard_turns > 0) log(pokemon2.getName() + " er beskyttet av Safeguard!");
    }
    //claude: battle text done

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
        //claude: more moves
        if (moveIndex == stateOf(pokemon).disabled_move) {
            log(pokemon.getMove(moveIndex).getName() + " er sperret!");
            return false;
        }
        //claude: more moves done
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

    if (!moveResult.followup) log(attacker.getName() + " brukte " + moveResult.moveName + "!"); //claude: battle log //claude: more moves (not for the 2nd-5th hit)
    if (!moveResult.note.empty()) log(moveResult.note); //claude: more moves

    if (moveResult.crit && !moveResult.status) {
        log(std::string("Et kritisk treff!")); //claude: battle log
    }

    if (moveResult.type_multiplier >= 2.0 && !defender.getIsProtected() && !moveResult.status && !moveResult.followup) { //claude: more moves (followup)
        log(std::string("Det var supereffektivt!")); //claude: battle log
    } else if (moveResult.type_multiplier > 0.0 && moveResult.type_multiplier < 1.0 && !defender.getIsProtected() && !moveResult.status && !moveResult.followup) { //claude: more moves (followup)
        log(std::string("Det var ikke særlig effektivt...")); //claude: battle log
    } else if (moveResult.type_multiplier == 0.0 && !moveResult.status && !defender.getIsProtected()) {
        log(std::string("Det påvirker ikke ") + defender.getName() + "!"); //claude: battle log
        return false;
    }

    if (!defender.getIsProtected()) {

        int hpBeforeDamage = defender.getCurrHP();
        defender.tookDamage(moveResult.damage);
        if (moveResult.damage > 0) stateOf(defender).damaged_this_turn = true; //claude: more moves (Revenge)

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
    return m_fled || m_pokemon1.hasFainted() || m_pokemon2.hasFainted(); //claude: more moves (m_fled)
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
        if (moves[i].getCurrPP() > 0 && static_cast<int>(i) != stateOf(pokemon).disabled_move) return false; //claude: more moves (a disabled move doesn't count)
    }
    return true;
}
//claude: battle log done

//claude: more moves
void Simulator::setWildBattle(bool wild) { m_wild = wild; }

bool Simulator::hasFled() const { return m_fled; }

SideState& Simulator::stateOf(const Pokemon& pokemon) {
    return &pokemon == &m_pokemon1 ? m_sides[0] : m_sides[1];
}

Pokemon& Simulator::opponentOf(const Pokemon& pokemon) {
    return &pokemon == &m_pokemon1 ? m_pokemon2 : m_pokemon1;
}

int Simulator::moveIndexOf(Pokemon& pokemon, const Move& move) {
    const int count = static_cast<int>(pokemon.getMoves().size());
    for (int i = 0; i < count; i++) {
        if (&pokemon.getMove(i) == &move) return i;
    }
    return -1;
}

int Simulator::roll(int min, int max) {
    static std::mt19937 generator{std::random_device{}()};
    std::uniform_int_distribution<int> distrib(min, max);
    return distrib(generator);
}

// 2 or 3 hits 3/8 of the time each, 4 or 5 hits 1/8 each (also used for how long Wrap & co. last)
int Simulator::rollHits() {
    const int value = roll(0, 7);
    if (value < 3) return 2;
    if (value < 6) return 3;
    return value == 6 ? 4 : 5;
}

bool Simulator::hasForcedMove(Pokemon& pokemon) {
    const SideState& state = stateOf(pokemon);
    return state.recharging || state.locked_move >= 0;
}

bool Simulator::canSelectMove(Pokemon& pokemon, int index) {
    if (index < 0 || index >= static_cast<int>(pokemon.getMoves().size())) return false;
    return pokemon.getMove(index).getCurrPP() > 0 && index != stateOf(pokemon).disabled_move;
}

void Simulator::switchedIn(Pokemon& pokemon) {
    SideState& state = stateOf(pokemon);
    SideState fresh;
    // these protect the side, not the Pokémon
    fresh.reflect_turns = state.reflect_turns;
    fresh.light_screen_turns = state.light_screen_turns;
    fresh.mist_turns = state.mist_turns;
    fresh.safeguard_turns = state.safeguard_turns;
    state = fresh;
    stateOf(opponentOf(pokemon)).trap_turns = 0; // the one holding it on is gone
}

void Simulator::undoTransform(Pokemon& pokemon) {
    SideState& state = stateOf(pokemon);
    if (!state.before_transform) return;
    pokemon.undoTransform(*state.before_transform);
    state.before_transform.reset();
}

int Simulator::movePower(const Move& move, Pokemon& attacker, Pokemon& defender, std::string& note) {
    int power = move.getPower();
    SideState& self = stateOf(attacker);

    switch (move.getSpecialEffect()) {
        case SpecialEffect::Flail: {
            // stronger the less HP the user has left
            const int left = 48 * attacker.getCurrHP() / std::max(1, attacker.getCalculatedStats().hp);
            power = left <= 1 ? 200 : left <= 4 ? 150 : left <= 9 ? 100 : left <= 16 ? 80 : left <= 32 ? 40 : 20;
            break;
        }
        case SpecialEffect::Magnitude: {
            const int value = roll(0, 99);
            int magnitude = 10;
            if (value < 5) magnitude = 4;
            else if (value < 15) magnitude = 5;
            else if (value < 35) magnitude = 6;
            else if (value < 65) magnitude = 7;
            else if (value < 85) magnitude = 8;
            else if (value < 95) magnitude = 9;
            static const int powers[] = {10, 30, 50, 70, 90, 110, 150}; // magnitude 4-10
            power = powers[magnitude - 4];
            note = "Styrke " + std::to_string(magnitude) + "!";
            break;
        }
        case SpecialEffect::LowKick: {
            // stronger against heavier targets
            const SpeciesData* species = findSpecies(defender.getSpecies());
            const double kg = species ? species->weight_kg : 0.0;
            if (kg <= 0.0) power = 60;
            else power = kg < 10 ? 20 : kg < 25 ? 40 : kg < 50 ? 60 : kg < 100 ? 80 : kg < 200 ? 100 : 120;
            break;
        }
        case SpecialEffect::Revenge:
            if (self.damaged_this_turn) power *= 2;
            break;
        case SpecialEffect::Explosion:
            power *= 2; // Fire Red halves the target's Defence instead
            break;
        default:
            break;
    }

    if (move.getCategory() != Category::Status) {
        if (self.charged && move.getType() == Type::Electric) {
            power *= 2;
            self.charged = false;
        }
        if ((m_sides[0].mud_sport || m_sides[1].mud_sport) && move.getType() == Type::Electric) power /= 2;
        if ((m_sides[0].water_sport || m_sides[1].water_sport) && move.getType() == Type::Fire) power /= 2;
    }
    return power;
}

bool Simulator::failsBeforeHitting(const Move& move, Pokemon& attacker, Pokemon& defender) {
    bool fails = false;
    std::string why = "Men det mislyktes!";

    switch (move.getSpecialEffect()) {
        case SpecialEffect::FakeOut:
            fails = stateOf(attacker).turns_out > 0; // only on its first turn
            break;
        case SpecialEffect::DreamEater:
            fails = defender.getStatus() != Status::Asleep;
            why = defender.getName() + " påvirkes ikke!";
            break;
        case SpecialEffect::OHKO:
            fails = attacker.getLevel() < defender.getLevel();
            why = defender.getName() + " påvirkes ikke!";
            break;
        case SpecialEffect::Endeavor:
            fails = attacker.getCurrHP() >= defender.getCurrHP();
            break;
        default:
            break;
    }
    if (!fails) return false;

    log(attacker.getName() + " brukte " + move.getName() + "!");
    log(why);
    return true;
}

bool Simulator::useStatusEffect(Move& move, Pokemon& attacker, Pokemon& defender, const MoveResult& result) {
    using SE = SpecialEffect;
    const SE effect = move.getSpecialEffect();
    switch (effect) {
        case SE::FocusEnergy: case SE::LeechSeed: case SE::Disable: case SE::Rest: case SE::Haze:
        case SE::LightScreen: case SE::Reflect: case SE::Mist: case SE::Safeguard: case SE::BellyDrum:
        case SE::Curse: case SE::Foresight: case SE::Yawn: case SE::Spite: case SE::ChargeUp:
        case SE::MudSport: case SE::WaterSport: case SE::Refresh: case SE::HealBell: case SE::Ingrain:
        case SE::Teleport: case SE::Roar: case SE::Transform: case SE::Splash: case SE::Fail:
            break;
        default:
            return false;
    }

    SideState& self = stateOf(attacker);
    SideState& other = stateOf(defender);
    const std::string user = attacker.getName();
    const std::string target = defender.getName();
    const std::string name = move.getName();
    const std::string failed = "Men det mislyktes!";
    const int max_hp = attacker.getCalculatedStats().hp;
    auto isType = [](const Pokemon& pokemon, Type type) { return pokemon.getType1() == type || pokemon.getType2() == type; };

    const bool targets_other = effect == SE::LeechSeed || effect == SE::Disable || effect == SE::Foresight
        || effect == SE::Yawn || effect == SE::Spite || effect == SE::Roar;
    if (targets_other && !result.hit) {
        log(user + " brukte " + name + ", men bommet!");
        return true;
    }
    log(user + " brukte " + name + "!");
    if (targets_other && defender.getIsProtected()) {
        log(target + " beskyttet seg!");
        return true;
    }

    // turns on a 5-turn effect for the user's side
    auto sideEffect = [&](int& turns, const std::string& message) {
        if (turns > 0) {
            log(failed);
        } else {
            turns = 5;
            log(message);
        }
    };

    switch (effect) {
        case SE::FocusEnergy:
            if (self.focus_energy) log(failed);
            else {
                self.focus_energy = true;
                log(user + " fyrer seg opp!");
            }
            break;
        case SE::LeechSeed:
            if (isType(defender, Type::Grass)) log(target + " påvirkes ikke!");
            else if (other.seeded) log(failed);
            else {
                other.seeded = true;
                log(target + " ble sådd!");
            }
            break;
        case SE::Disable:
            if (other.disable_turns > 0 || other.last_move < 1 || defender.getMove(other.last_move).getCurrPP() <= 0) log(failed);
            else {
                other.disabled_move = other.last_move;
                other.disable_turns = roll(2, 5);
                log(defender.getMove(other.last_move).getName() + " til " + target + " ble sperret!");
            }
            break;
        case SE::Rest:
            if (attacker.getStatus() == Status::Asleep || attacker.getCurrHP() >= max_hp) log(failed);
            else {
                attacker.setStatus(Status::Asleep);
                attacker.setSleepCounter(3); // sleeps for two turns, wakes up on the third
                attacker.setToxicCounter(0);
                attacker.healDamage(max_hp);
                log(user + " sovnet og ble frisk!");
            }
            break;
        case SE::Haze:
            attacker.resetBattleStage();
            defender.resetBattleStage();
            log("Alle statusendringer ble fjernet!");
            break;
        case SE::Reflect:
            sideEffect(self.reflect_turns, "Reflect beskytter mot fysiske angrep!");
            break;
        case SE::LightScreen:
            sideEffect(self.light_screen_turns, "Light Screen beskytter mot spesialangrep!");
            break;
        case SE::Mist:
            sideEffect(self.mist_turns, user + " ble omgitt av tåke!");
            break;
        case SE::Safeguard:
            sideEffect(self.safeguard_turns, user + " ble beskyttet av et slør!");
            break;
        case SE::BellyDrum:
            if (attacker.getCurrHP() <= max_hp / 2 || attacker.getBattleStages().attack >= 6) log(failed);
            else {
                attacker.tookDamage(max_hp / 2);
                attacker.applyStatChange(StatChange::Attack, 12);
                log(user + " ofret HP og maksimerte angrepet!");
            }
            break;
        case SE::Curse:
            if (isType(attacker, Type::Ghost)) {
                if (other.cursed) log(failed);
                else {
                    other.cursed = true;
                    log(user + " ofret HP og la en forbannelse på " + target + "!");
                    attacker.tookDamage(max_hp / 2);
                    if (attacker.hasFainted()) log(user + " besvimte!");
                }
            } else {
                changeStat(attacker, StatChange::Speed, -1);
                changeStat(attacker, StatChange::Attack, 1);
                changeStat(attacker, StatChange::Defense, 1);
            }
            break;
        case SE::Foresight:
            other.identified = true;
            log(user + " identifiserte " + target + "!");
            break;
        case SE::Yawn:
            if (defender.getStatus() != Status::None || other.yawn_turns > 0 || other.safeguard_turns > 0) log(failed);
            else {
                other.yawn_turns = 2; // falls asleep at the end of the next turn
                log(user + " gjorde " + target + " døsig!");
            }
            break;
        case SE::Spite: {
            if (other.last_move < 1 || defender.getMove(other.last_move).getCurrPP() <= 0) {
                log(failed);
                break;
            }
            Move& last = defender.getMove(other.last_move);
            const int lost = std::min(roll(2, 5), last.getCurrPP());
            for (int i = 0; i < lost; i++) last.use();
            log(last.getName() + " til " + target + " mistet " + std::to_string(lost) + " PP!");
            break;
        }
        case SE::ChargeUp:
            self.charged = true;
            log(user + " begynte å lade opp strøm!");
            break;
        case SE::MudSport:
            if (self.mud_sport) log(failed);
            else {
                self.mud_sport = true;
                log("Elektriske angrep ble svekket!");
            }
            break;
        case SE::WaterSport:
            if (self.water_sport) log(failed);
            else {
                self.water_sport = true;
                log("Ildangrep ble svekket!");
            }
            break;
        case SE::Refresh: {
            const Status status = attacker.getStatus();
            if (status == Status::Burned || status == Status::Poisoned || status == Status::Toxic || status == Status::Paralyzed) {
                attacker.setStatus(Status::None);
                attacker.setToxicCounter(0);
                log(user + " ble frisk igjen!");
            } else {
                log(failed);
            }
            break;
        }
        case SE::HealBell:
            log("En beroligende duft spredte seg!");
            attacker.setStatus(Status::None);
            attacker.setSleepCounter(0);
            attacker.setToxicCounter(0);
            break;
        case SE::Ingrain:
            if (self.ingrain) log(failed);
            else {
                self.ingrain = true;
                log(user + " slo rot!");
            }
            break;
        case SE::Teleport:
            if (!m_wild) log(failed);
            else {
                m_fled = true;
                log(user + " teleporterte seg bort!");
            }
            break;
        case SE::Roar:
            if (!m_wild || attacker.getLevel() < defender.getLevel()) log(failed);
            else {
                m_fled = true;
                log(name == "Whirlwind" ? target + " ble blåst bort!" : target + " flyktet i redsel!");
            }
            break;
        case SE::Transform:
            if (self.before_transform || other.before_transform || other.semi_invulnerable) log(failed);
            else {
                self.before_transform = attacker;
                attacker.transformInto(defender); // replaces the moves: `move` is gone from here on
                self.last_move = -1;
                log(user + " forvandlet seg til " + target + "!");
            }
            break;
        case SE::Splash:
            log("Men ingenting skjedde!");
            break;
        default: // Fail
            log(failed);
            break;
    }
    return true;
}

void Simulator::afterHit(Move& move, Pokemon& attacker, Pokemon& defender, MoveResult& result) {
    if (defender.getIsProtected()) return;
    SideState& self = stateOf(attacker);
    SideState& other = stateOf(defender);
    const SpecialEffect effect = move.getSpecialEffect();

    if (effect == SpecialEffect::MultiHit || effect == SpecialEffect::DoubleHit) {
        const int hits = effect == SpecialEffect::DoubleHit ? 2 : rollHits();
        int landed = 1;
        while (landed < hits && !defender.hasFainted() && !attacker.hasFainted()) {
            MoveResult next = applyMove(move, attacker, defender);
            next.hit = true;
            next.followup = true;
            next.note.clear();
            applyDamage(next, attacker, defender);
            ++landed;
        }
        log("Traff " + std::to_string(landed) + (landed == 1 ? " gang!" : " ganger!"));
    }

    if (effect == SpecialEffect::Trap && !defender.hasFainted() && other.trap_turns == 0) {
        other.trap_turns = rollHits();
        other.trap_move = move.getName();
        log(defender.getName() + " ble fanget av " + move.getName() + "!");
    }

    if (effect == SpecialEffect::Recharge) self.recharging = true;

    if (effect == SpecialEffect::TriAttack && !defender.hasFainted() && defender.getStatus() == Status::None
        && other.safeguard_turns == 0 && roll(0, 99) < move.getStatusChance()) {
        static const Status options[] = {Status::Burned, Status::Paralyzed, Status::Frozen};
        const Status status = options[roll(0, 2)];
        const bool ice = defender.getType1() == Type::Ice || defender.getType2() == Type::Ice;
        if (!(status == Status::Frozen && ice) && !isImmuneToStatus(defender, status)) {
            defender.setStatus(status);
            if (status == Status::Burned) log(defender.getName() + " ble brent!");
            else if (status == Status::Paralyzed) log(defender.getName() + " ble lammet!");
            else log(defender.getName() + " frøs til is!");
        }
    }
}

void Simulator::finishMove(const Move& move, int move_index, Pokemon& attacker, const MoveResult& result, bool continuing) {
    SideState& self = stateOf(attacker);

    switch (move.getSpecialEffect()) {
        case SpecialEffect::CrashOnMiss:
            if (!result.hit && !attacker.hasFainted()) {
                log(attacker.getName() + " fortsatte og krasjet!");
                attacker.tookDamage(std::max(1, result.damage / 2));
                if (attacker.hasFainted()) log(attacker.getName() + " besvimte!");
            }
            break;
        case SpecialEffect::Explosion:
            if (!attacker.hasFainted()) {
                attacker.tookDamage(attacker.getCurrHP());
                log(attacker.getName() + " besvimte!");
            }
            break;
        case SpecialEffect::Rampage:
            if (!result.hit) {
                // a miss stops it, without confusion
                self.locked_move = -1;
                self.locked_turns = 0;
            } else if (!continuing) {
                self.locked_move = move_index; // 2-3 turns in all
                self.locked_turns = roll(1, 2);
            } else if (--self.locked_turns <= 0) {
                self.locked_move = -1;
                self.locked_turns = 0;
                if (!attacker.getIsConfused() && !attacker.hasFainted()) {
                    attacker.setIsConfused(true);
                    attacker.setConfuisionCounter(2 + rand() % 4);
                    log(attacker.getName() + " ble forvirret av utmattelse!");
                }
            }
            break;
        case SpecialEffect::TwoTurn:
        case SpecialEffect::SkullBash:
        case SpecialEffect::SemiInvulnerable:
            if (continuing) {
                self.locked_move = -1;
                self.locked_turns = 0;
                self.semi_invulnerable = false;
            }
            break;
        default:
            break;
    }
}

void Simulator::hurt(Pokemon& pokemon, int amount, const std::string& message) {
    if (pokemon.hasFainted()) return;
    log(message);
    pokemon.tookDamage(std::max(1, amount));
    if (pokemon.hasFainted()) log(pokemon.getName() + " besvimte!");
}

void Simulator::applyEndOfTurnEffects(Pokemon& pokemon) {
    if (isOver()) return;
    SideState& self = stateOf(pokemon);
    Pokemon& other = opponentOf(pokemon);
    const std::string name = pokemon.getName();
    const int max_hp = pokemon.getCalculatedStats().hp;

    if (self.ingrain && !pokemon.hasFainted() && pokemon.getCurrHP() < max_hp) {
        log(name + " sugde næring med røttene!");
        pokemon.healDamage(std::max(1, max_hp / 16));
    }
    if (self.seeded && !pokemon.hasFainted() && !other.hasFainted()) {
        const int amount = std::min(pokemon.getCurrHP(), std::max(1, max_hp / 8));
        log("Leech Seed suger kraft fra " + name + "!");
        pokemon.tookDamage(amount);
        other.healDamage(amount);
        if (pokemon.hasFainted()) log(name + " besvimte!");
    }
    if (self.trap_turns > 0) {
        hurt(pokemon, max_hp / 16, name + " ble skadet av " + self.trap_move + "!");
        if (--self.trap_turns == 0 && !pokemon.hasFainted()) log(name + " ble fri fra " + self.trap_move + "!");
    }
    if (self.cursed) hurt(pokemon, max_hp / 4, name + " er rammet av forbannelsen!");
    if (self.yawn_turns > 0 && --self.yawn_turns == 0 && !pokemon.hasFainted()
        && pokemon.getStatus() == Status::None && self.safeguard_turns == 0) {
        pokemon.setStatus(Status::Asleep);
        pokemon.setSleepCounter(roll(2, 5));
        log(name + " sovnet!");
    }

    if (self.disable_turns > 0 && --self.disable_turns == 0) {
        if (self.disabled_move >= 0 && self.disabled_move < static_cast<int>(pokemon.getMoves().size())) {
            log(pokemon.getMove(self.disabled_move).getName() + " til " + name + " er ikke sperret lenger!");
        }
        self.disabled_move = -1;
    }
    auto wearOff = [this](int& turns, const std::string& what) {
        if (turns > 0 && --turns == 0) log(what + " sluttet å virke!");
    };
    wearOff(self.reflect_turns, "Reflect");
    wearOff(self.light_screen_turns, "Light Screen");
    wearOff(self.mist_turns, "Mist");
    wearOff(self.safeguard_turns, "Safeguard");

    ++self.turns_out;
}
//claude: more moves done

//claude: battle text
void Simulator::changeStat(Pokemon& pokemon, StatChange stat, int magnitude) {
    if (stat == StatChange::None || magnitude == 0 || pokemon.hasFainted()) return;
    if (stat == StatChange::AllStats) {
        for (StatChange one : {StatChange::Attack, StatChange::Defense, StatChange::SpAttack, StatChange::SpDefence, StatChange::Speed}) {
            changeStat(pokemon, one, magnitude);
        }
        return;
    }

    const BattleStages stages = pokemon.getBattleStages();
    int stage = 0;
    std::string name;
    switch (stat) {
        case StatChange::Attack:    stage = stages.attack;    name = "Angrepet";        break;
        case StatChange::Defense:   stage = stages.defence;   name = "Forsvaret";       break;
        case StatChange::SpAttack:  stage = stages.spAttack;  name = "Spesialangrepet"; break;
        case StatChange::SpDefence: stage = stages.spDefence; name = "Spesialforsvaret"; break;
        case StatChange::Speed:     stage = stages.speed;     name = "Hurtigheten";     break;
        case StatChange::Accuracy:  stage = stages.accuracy;  name = "Treffsikkerheten"; break;
        case StatChange::Evasion:   stage = stages.evasion;   name = "Unnvikelsen";     break;
        default: return;
    }
    const std::string whose = name + " til " + pokemon.getName();

    // already at +6 / -6: nothing changes (and Pokemon::applyStatChange isn't called, so it prints nothing)
    if ((magnitude > 0 && stage >= 6) || (magnitude < 0 && stage <= -6)) {
        log(whose + (magnitude > 0 ? " kan ikke bli høyere!" : " kan ikke bli lavere!"));
        return;
    }
    pokemon.applyStatChange(stat, magnitude);

    if (magnitude >= 2) log(whose + " steg kraftig!");
    else if (magnitude == 1) log(whose + " steg!");
    else if (magnitude == -1) log(whose + " sank!");
    else log(whose + " sank kraftig!");
}

void Simulator::logStatusInflicted(const Pokemon& pokemon, Status status) {
    const std::string name = pokemon.getName();
    switch (status) {
        case Status::Burned:    log(name + " ble brent!");             break;
        case Status::Paralyzed: log(name + " ble lammet!");            break;
        case Status::Frozen:    log(name + " frøs til is!");           break;
        case Status::Poisoned:  log(name + " ble forgiftet!");         break;
        case Status::Toxic:     log(name + " ble kraftig forgiftet!"); break;
        case Status::Asleep:    log(name + " sovnet!");                break;
        default: break;
    }
}
//claude: battle text done
