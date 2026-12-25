//claude: battle scene
#include "battlescene/BattleScene.h"
#include "game/Items.h" //claude: medicine
#include "pokemon/Pokemon_loader.h"
#include "move/Move_loader.h"
#include <algorithm>
#include <cmath>
#include <iostream> //claude: party
#include <cctype> //claude: pokemon sprites
#include <filesystem> //claude: pokemon sprites
//claude: exp
#include "pokemon/Evolution.h"
#include "pokemon/Learnset.h"
#include "pokemon/Leveling.h"
#include "pokemon/Species.h"
#include "pokemon/PokemonFactory.h" //claude: more moves
#include "scene/EvolutionScene.h"
//claude: exp done
#include "scene/MoveLearnScene.h" //claude: forget move
#include "scene/PartyScene.h" //claude: switching
#include <random>
#include <string>
#include "audio/Music.h" //claude: music

namespace {
    // layout in the 240x160 view, measured from Fire Red's battle screen
    const sf::Vector2f enemy_box_position{13.f, 16.f};
    const sf::Vector2f player_box_position{126.f, 74.f};
    const sf::Vector2f enemy_sprite_position{144.f, 8.f};
    const sf::Vector2f player_sprite_position{40.f, 56.f}; //claude: back sprites lower (was 48; the sheets are bottom-aligned, so every Pokémon peeks 8 px over the menu)
    const sf::Vector2f bottom_box_position{0.f, 112.f};

    // HP bar inside each box: 48x3 pixels, top row darker
    const sf::Vector2f enemy_bar_offset{39.f, 17.f};
    const sf::Vector2f player_bar_offset{48.f, 17.f};
    constexpr float bar_width = 48.f;

    struct BarColors { sf::Color top; sf::Color bottom; };
    const BarColors hp_green{{88, 208, 128}, {112, 248, 168}};
    const BarColors hp_yellow{{200, 168, 8}, {248, 224, 56}};
    const BarColors hp_red{{168, 64, 72}, {248, 88, 56}};
    const sf::Color hp_empty{80, 104, 88};

    //claude: exp
    // EXP bar inside the player box: 64x2 pixels, blue on top of the art's empty bar
    const sf::Vector2f exp_bar_offset{32.f, 33.f};
    constexpr float exp_bar_width = 64.f;
    const sf::Color exp_top{64, 200, 248};
    const sf::Color exp_bottom{40, 168, 232};
    //claude: exp done

    // text colours: main, shadow
    const sf::Color info_text{64, 64, 64};
    const sf::Color info_shadow{216, 208, 176};
    const sf::Color menu_text{72, 72, 72};
    const sf::Color menu_shadow{208, 208, 200};

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    float textWidth(const sf::Font& font, const sf::String& text) {
        sf::Text measure(font, text, 12);
        return measure.getLocalBounds().size.x;
    }

    std::string typeName(Type type) {
        switch (type) {
            case Type::Normal:   return "Normal";
            case Type::Fire:     return "Ild";
            case Type::Water:    return "Vann";
            case Type::Electric: return "Elektrisk";
            case Type::Grass:    return "Gress";
            case Type::Ice:      return "Is";
            case Type::Fighting: return "Kamp";
            case Type::Poison:   return "Gift";
            case Type::Ground:   return "Bakke";
            case Type::Flying:   return "Flyvende";
            case Type::Psychic:  return "Psykisk";
            case Type::Bug:      return "Insekt";
            case Type::Rock:     return "Stein";
            case Type::Ghost:    return "Spøkelse";
            case Type::Dragon:   return "Drage";
            case Type::Dark:     return "Mørk";
            case Type::Steel:    return "Stål";
            default:             return "???";
        }
    }

    // moves the shown HP towards the target at a steady speed
    void slide(float& shown, int target, float max_hp, float dt) {
        const float speed = std::max(max_hp, 10.f); // a full bar empties in about a second
        if (shown < target) shown = std::min(shown + speed * dt, static_cast<float>(target));
        else if (shown > target) shown = std::max(shown - speed * dt, static_cast<float>(target));
    }

    void drawRect(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size, sf::Color color) {
        sf::RectangleShape rect(size);
        rect.setPosition(position);
        rect.setFillColor(color);
        target.draw(rect);
    }

    //claude: pokemon sprites
    // species name -> sprite file name: lowercase, spaces become '_', ♀/♂ become _f/_m,
    // other punctuation is dropped ("Mr. Mime" -> mr_mime, "Farfetch'd" -> farfetchd)
    std::string spriteFileName(const std::string& species) {
        std::string result;
        for (std::size_t i = 0; i < species.size(); ++i) {
            const unsigned char c = static_cast<unsigned char>(species[i]);
            if (std::isalnum(c)) result += static_cast<char>(std::tolower(c));
            else if (c == ' ' || c == '-') result += '_';
            else if (species.compare(i, 3, "\xE2\x99\x80") == 0) { result += "_f"; i += 2; } // ♀
            else if (species.compare(i, 3, "\xE2\x99\x82") == 0) { result += "_m"; i += 2; } // ♂
        }
        return result;
    }

    // assets/sprites/pokemon/<species>_<side>.png (side = "front" or "back"),
    // or the placeholder if that species has no sprite yet
    sf::Texture loadPokemonTexture(const std::string& species, const std::string& side, const std::string& placeholder) {
        const std::string path = "assets/sprites/pokemon/" + spriteFileName(species) + "_" + side + ".png";
        if (std::filesystem::exists(path)) return sf::Texture(path);

        std::cerr << "BattleScene: no sprite " << path << ", using the placeholder\n";
        return sf::Texture(placeholder);
    }
    //claude: pokemon sprites done
}

//claude: trainers
// a wild battle is a trainer battle with a team of one and no trainer
BattleScene::BattleScene(Party& party, std::size_t player_index, const Pokemon& enemy) :
    BattleScene(party, player_index, std::vector<Pokemon>{enemy}, "", nullptr)
{
}
//claude: trainers done

BattleScene::BattleScene(Party& party, std::size_t player_index, std::vector<Pokemon> enemy_team, //claude: trainers (was: const Pokemon& enemy)
                         std::string trainer_name, std::function<void(bool won)> on_end) : //claude: trainers
    m_party{party}, //claude: party
    m_player_index{player_index}, //claude: party
    m_player{party.get(player_index)}, //claude: party (a copy; written back in saveToParty)
    m_enemy{enemy_team.at(0)}, //claude: trainers (the first team member)
    m_simulator{m_player, m_enemy},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_textbox{m_font, m_shadow_font},
    m_background_texture{"assets/sprites/battle/background_grass.png"},
    m_enemy_box_texture{"assets/sprites/battle/hp_box_enemy.png"},
    m_player_box_texture{"assets/sprites/battle/hp_box_player.png"},
    m_menu_texture{"assets/sprites/battle/move_menu.png"},
    m_text_box_texture{"assets/sprites/battle/text_box.png"},
    m_action_menu_texture{"assets/sprites/battle/action_menu.png"}, //claude: action menu
    m_pokemon_front_texture{loadPokemonTexture(m_enemy.getSpecies(), "front", "assets/sprites/intro/pokemon.png")}, //claude: pokemon sprites, nickname (species, not the shown name)
    m_pokemon_back_texture{loadPokemonTexture(m_player.getSpecies(), "back", "assets/sprites/intro/pokemon_back.png")}, //claude: pokemon sprites, nickname (species, not the shown name)
    m_enemy_team{std::move(enemy_team)}, //claude: trainers
    m_trainer_name{std::move(trainer_name)}, //claude: trainers
    m_on_end{std::move(on_end)} //claude: trainers
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    m_simulator.setWildBattle(m_trainer_name.empty()); //claude: more moves, run from script battles (every wild battle; grass battles have an on_end now)

    // Fire Red's battle text: white with a purple-grey shadow on the dark blue box
    TextBoxStyle style;
    style.box = &m_text_box_texture;
    style.box_position = bottom_box_position;
    style.text_start = {11.f, 117.f};
    style.max_width = 210.f;
    style.text_color = sf::Color(248, 248, 248);
    style.shadow_color = sf::Color(104, 88, 112);
    m_textbox.setStyle(style);

    m_shown_hp_player = static_cast<float>(m_player.getCurrHP());
    m_shown_hp_enemy = static_cast<float>(m_enemy.getCurrHP());
    m_target_hp_player = m_player.getCurrHP();
    m_target_hp_enemy = m_enemy.getCurrHP();
    m_shown_exp = expProgress(m_player); //claude: exp
    //claude: level-up display
    m_exp_target = m_shown_exp;
    m_shown_level = m_player.getLevel();
    m_shown_max_hp = m_player.getCalculatedStats().hp;
    //claude: level-up display done
    m_participants.push_back(m_player_index); //claude: switching

    //claude: trainers
    if (!m_trainer_name.empty()) {
        queueText(m_trainer_name + " vil kjempe!");
        queueText(m_trainer_name + " sendte ut " + m_enemy.getName() + "!");
    } else {
        queueText("En vill " + m_enemy.getName() + " dukket opp!"); //claude: trainers (moved into the else)
    }
    //claude: trainers done
    queueText("Kom igjen, " + m_player.getName() + "!");
    showNextMessage();
}

void BattleScene::queueMessages(const std::vector<BattleMessage>& messages) {
    for (const BattleMessage& message : messages) m_queue.push_back(message);
    m_queue_display.resize(m_queue.size()); //claude: level-up display (no display change for these)
}

void BattleScene::queueText(const std::string& text) {
    m_queue.push_back(BattleMessage{text, m_player.getCurrHP(), m_enemy.getCurrHP()});
    m_queue_display.resize(m_queue.size()); //claude: level-up display (no display change unless awardExp sets one)
}

void BattleScene::showNextMessage() {
    if (m_queue.empty()) return;

    const BattleMessage message = m_queue.front();
    m_queue.pop_front();
    //claude: level-up display
    if (!m_queue_display.empty()) {
        const std::optional<PlayerDisplay> display = m_queue_display.front();
        m_queue_display.pop_front();
        if (display) {
            m_shown_level = display->level;
            m_shown_max_hp = display->max_hp;
            m_exp_target = display->exp_target;
            if (display->level_up) {
                m_shown_exp = 0.f;
                m_shown_hp_player = static_cast<float>(display->hp);
            }
        }
    }
    //claude: level-up display done

    //claude: forget move
    // the marker for a move that didn't fit: the forget-a-move flow opens on top, then the queue goes on
    if (message.text.empty() && !m_learn_moves.empty()) {
        m_learn_scene = std::make_unique<MoveLearnScene>(m_player, std::vector<std::string>{m_learn_moves.front()});
        m_learn_moves.pop_front();
        m_phase = Phase::Messages;
        m_textbox.setText({});
        return;
    }
    //claude: forget move done

    // the bars slide to the HP at the next message (what this message's events led to),
    // or to the real HP after the last one
    if (!m_queue.empty()) {
        m_target_hp_player = m_queue.front().hp1;
        m_target_hp_enemy = m_queue.front().hp2;
    } else {
        m_target_hp_player = m_player.getCurrHP();
        m_target_hp_enemy = m_enemy.getCurrHP();
    }

    m_phase = Phase::Messages;
    m_textbox.setText({message.text});
}

void BattleScene::afterMessages() {
    //claude: switching
    // "Kom tilbake, X!" was shown: the new one comes out, and the enemy gets a free turn
    if (m_pending_switch) {
        const std::size_t index = *m_pending_switch;
        m_pending_switch.reset();
        sendInPlayer(index);
        m_simulator.runEnemyOnlyTurn(pickEnemyMove());
        queueMessages(m_simulator.takeBattleMessages());
        showNextMessage();
        return;
    }
    //claude: switching done
    //claude: catching (the wild Pokémon was caught: the battle ends, without EXP)
    if (m_caught) {
        saveToParty();
        if (m_on_caught) m_on_caught(); //claude: snorlax caught
        if (m_on_end) m_on_end(true);
        m_leave = true;
        return;
    }
    //claude: catching done
    //claude: run away (got away: no EXP, no win or loss; HP, PP and status go back to the party)
    if (m_escaped) {
        saveToParty();
        if (m_on_run) m_on_run(); //claude: run from script battles
        m_leave = true;
        return;
    }
    //claude: run away done
    if (m_simulator.isOver()) {
        if (!m_end_queued && !m_simulator.hasFled()) { //claude: more moves (fled: its message was shown, leave right away)
            //claude: exp (the enemy fainted: first EXP, level-ups and new moves, then the rest as before)
            if (m_enemy.hasFainted() && !m_exp_given) { //claude: switching (was: getWinner() == 1; the others share the EXP even if yours fainted too)
                m_exp_given = true;
                if (awardExp()) {
                    showNextMessage();
                    return;
                }
            }
            //claude: exp done
            //claude: switching
            // your Pokémon fainted but someone else can fight: pick the next one instead of losing
            if (m_player.hasFainted() && hasOtherAblePokemon()) {
                openPartyScreen(true);
                return;
            }
            //claude: switching done
            m_end_queued = true;
            const int winner = m_simulator.getWinner();
            if (winner == 1 && sendOutNextEnemy()) { m_end_queued = false; return; } //claude: trainers (the trainer has more Pokémon)
            if (winner == 1) music::playNow("victory"); //claude: music
            if (winner == 1 && !m_trainer_name.empty()) queueText("Du beseiret " + m_trainer_name + "!"); //claude: trainers
            //claude: money (prize for beating a trainer: 40 kr per level of their last Pokémon)
            if (winner == 1 && !m_trainer_name.empty() && m_inventory) {
                const int prize = 40 * m_enemy.getLevel();
                m_inventory->addMoney(prize);
                queueText("Marte fikk " + std::to_string(prize) + " kr for seieren!");
            }
            //claude: money done
            else if (winner == 1) queueText("Du vant kampen!"); //claude: trainers (added 'else')
            else if (winner == 2) queueText("Du tapte kampen...");
            else queueText("Begge Pokémonene besvimte!");
            showNextMessage();
        } else {
            saveToParty(); //claude: party
            if (m_simulator.hasFled()) { if (m_on_run) m_on_run(); } //claude: run from script battles (fled is neither a win nor a loss)
            else if (m_on_end) m_on_end(m_simulator.getWinner() == 1); //claude: trainers, run from script battles (added 'else')
            //claude: exp (like Fire Red, a Pokémon that leveled up in a won battle evolves right after it)
            if (m_simulator.getWinner() == 1 && m_leveled_up && !m_player.hasFainted()) {
                if (std::optional<std::string> into = levelEvolution(m_player.getSpecies(), m_player.getLevel())) {
                    m_next_scene = std::make_unique<EvolutionScene>(m_party, m_player_index, *into);
                }
            }
            //claude: exp done
            m_leave = true;
        }
        return;
    }

    //claude: more moves
    // recharging after Hyper Beam, or in the middle of Thrash / a two-turn move: no menu, the Simulator picks the move
    if (m_simulator.hasForcedMove(m_player)) {
        playTurn(0);
        return;
    }
    //claude: more moves done

    //claude: action menu (the Struggle check moved to chooseAction)
    // an out-of-PP pick goes back to the move menu, everything else to the action menu
    if (m_back_to_moves) {
        m_back_to_moves = false;
        m_phase = Phase::ChooseMove;
        return;
    }
    m_phase = Phase::ChooseAction;
}

void BattleScene::chooseAction(Action action) {
    switch (action) {
        case Action::Fight: {
            // no PP left on any move: Struggle is used without asking
            if (m_simulator.mustStruggle(m_player)) {
                playTurn(0);
                return;
            }
            m_phase = Phase::ChooseMove;
            const int move_count = static_cast<int>(menuMoves().size());
            if (m_cursor >= move_count) m_cursor = 0;
            return;
        }
        // placeholders until the bag, switching and running away exist; then back to this menu
        case Action::Bag:
            openBag(); //claude: catching (was: the "Sekken din er tom!" placeholder)
            return; //claude: catching
        case Action::Pokemon:
            openPartyScreen(false); //claude: switching (was: the "Du kan ikke bytte Pokémon ennå." placeholder)
            return; //claude: switching
        case Action::Run:
            if (!m_trainer_name.empty()) queueText("Nei! Du kan ikke flykte fra en trenerkamp!");
            //claude: run away
            // a script's wild battle (Snorlax) waits for a win or a loss, so there is no running from it
            else if (tryToRun()) {
                m_escaped = true;
                queueText("Du kom deg unna!");
            } else {
                // the enemy gets a free turn
                queueText("Du kom deg ikke unna!");
                m_simulator.runEnemyOnlyTurn(pickEnemyMove());
                queueMessages(m_simulator.takeBattleMessages());
            }
            //claude: run away done
            break;
    }
    showNextMessage();
}
//claude: action menu done

//claude: catching
namespace {
    // where the thrown ball starts and where it lands (its centre), in the 240x160 view
    const sf::Vector2f ball_start{24.f, 100.f};
    const sf::Vector2f ball_rest{176.f, 55.f};
    constexpr float ball_flight_time = 0.5f;
    constexpr float ball_settle_time = 0.4f;   // before the first shake, and after the last
    constexpr float ball_shake_time = 0.6f;    // one wobble (0.4 s) and a pause

    // Fire Red's text after a ball that broke free, by how many times it shook
    const char* const broke_free_text[4] = {
        "Å nei! Pokémonen brøt seg løs!",
        "Æsj! Det så ut som den var fanget!",
        "Argh! Så nær!",
        "Pokker! Det var så nære på!",
    };

    // Gen 3 catch check: how many of the 4 shake checks pass (4 = caught)
    int rollShakes(const Pokemon& pokemon, double ball_bonus) {
        const SpeciesData* species = findSpecies(pokemon.getSpecies());
        const double catch_rate = species ? species->catch_rate : 45.0;
        const double eased_rate = std::max(60.0, 60.0 + (catch_rate - 45.0) * 0.6); //claude: catch balance (only Pokéballs exist: common ones a bit harder, rare ones possible; 255 -> 186, 45 -> 60)
        const double max_hp = std::max(pokemon.getCalculatedStats().hp, 1);
        const double hp = pokemon.getCurrHP();

        double status_bonus = 1.0;
        switch (pokemon.getStatus()) {
            case Status::Asleep: case Status::Frozen: status_bonus = 2.0; break;
            case Status::Paralyzed: case Status::Poisoned: case Status::Toxic: case Status::Burned: status_bonus = 1.5; break;
            default: break;
        }

        const double a = std::floor(std::floor((3.0 * max_hp - 2.0 * hp) * eased_rate * ball_bonus / (3.0 * max_hp)) * status_bonus); //claude: catch balance (eased_rate instead of catch_rate)
        if (a >= 255.0) return 4;

        const double b = std::floor(1048560.0 / std::sqrt(std::sqrt(16711680.0 / std::max(a, 1.0))));
        static std::mt19937 generator{std::random_device{}()};
        std::uniform_int_distribution<int> roll(0, 65535);
        int shakes = 0;
        while (shakes < 4 && roll(generator) < b) ++shakes;
        return shakes;
    }
}

void BattleScene::setInventory(Inventory* inventory) {
    m_inventory = inventory;
}

std::vector<std::string> BattleScene::bagItems() const {
    std::vector<std::string> items;
    if (!m_inventory) return items;
    //claude: medicine (Pokéballs + every medicine except Revive, which only works on fainted Pokémon)
    if (m_inventory->count(pokeball_item) > 0) items.push_back(pokeball_item);
    for (const std::string& item : medicineItems()) {
        if (m_inventory->count(item) > 0) items.push_back(item); //claude: revive (Revive too, on a fainted benched Pokémon)
    }
    //claude: medicine done
    return items;
}

void BattleScene::openBag() {
    const std::vector<std::string> items = bagItems();
    if (items.empty()) {
        queueText("Sekken din er tom!");
        showNextMessage();
        return;
    }
    m_item_cursor = std::min(m_item_cursor, static_cast<int>(items.size()) - 1);
    m_phase = Phase::ChooseItem;
}

//claude: revive
// a Revive goes to a fainted Pokémon on the bench (the active one can't be fainted while you pick from the bag)
void BattleScene::openReviveScreen(const std::string& item) {
    m_party.get(m_player_index) = m_player; // so the screen shows its HP now; saveToParty cleans it up later
    m_revive_item = item;
    auto scene = std::make_unique<PartyScene>(m_party, PartyMode::Choose, [this](int picked) { m_switch_pick = picked; });
    scene->setPrompt("Bruk på hvilken Pokémon?");
    scene->setPickCheck([this](int index) -> std::string {
        if (static_cast<std::size_t>(index) == m_player_index) return no_effect_text;
        if (!itemHasEffect(m_revive_item, m_party.get(static_cast<std::size_t>(index)))) return no_effect_text;
        return "";
    });
    m_party_scene = std::move(scene);
    m_phase = Phase::Messages;
    m_textbox.setText({});
}

void BattleScene::useRevive(int index) {
    const std::string item = m_revive_item;
    m_revive_item.clear();
    if (index < 0) {
        m_phase = Phase::ChooseItem;
        return;
    }
    // only the benched member changes; m_player (the active one, which the Simulator holds) is left alone
    const std::optional<std::string> result = applyItem(item, m_party.get(static_cast<std::size_t>(index)));
    if (!result) { // the pick check should have stopped this
        m_phase = Phase::ChooseItem;
        return;
    }
    m_inventory->remove(item);
    queueText("Marte brukte " + item + "!");
    queueText(*result);
    m_simulator.runEnemyOnlyTurn(pickEnemyMove());
    queueMessages(m_simulator.takeBattleMessages());
    showNextMessage();
}
//claude: revive done

//claude: medicine
// a medicine on your active Pokémon (game/Items.h decides what it does); using it takes your turn, so the enemy gets a free one
void BattleScene::useMedicine(const std::string& item, int move_index) {
    const std::optional<std::string> result = applyItem(item, m_player, move_index);
    if (!result) {
        queueText(no_effect_text);
        showNextMessage();
        return;
    }
    m_inventory->remove(item);
    queueText("Marte brukte " + item + "!");
    queueText(*result);
    m_simulator.runEnemyOnlyTurn(pickEnemyMove());
    queueMessages(m_simulator.takeBattleMessages());
    showNextMessage();
}
//claude: medicine done

void BattleScene::throwBall() {
    // like Fire Red: a trainer's Pokémon can't be caught, and the ball isn't used up
    if (!m_trainer_name.empty()) {
        queueText("Treneren blokkerte ballen!");
        queueText("Ikke vær en tyv!");
        showNextMessage();
        return;
    }

    m_inventory->remove(pokeball_item);
    m_ball_shakes = rollShakes(m_enemy, m_catch_bonus); //claude: catch bonus (was 1.0; set by a script's wild_battle)
    m_ball_phase = BallPhase::Thrown;
    m_ball_timer = 0.f;
    queueText("Marte kastet en Pokéball!");
    showNextMessage();
}

bool BattleScene::updateBall(float dt) {
    switch (m_ball_phase) {
        case BallPhase::Thrown:
            // the throw text was dismissed: off it goes
            m_ball_phase = BallPhase::Flying;
            m_ball_timer = 0.f;
            return true;
        case BallPhase::Flying:
            m_ball_timer += dt;
            if (m_ball_timer >= ball_flight_time) {
                m_ball_phase = BallPhase::Wobbling;
                m_ball_timer = 0.f;
            }
            return true;
        case BallPhase::Wobbling: {
            m_ball_timer += dt;
            const int shown_shakes = std::min(m_ball_shakes, 3);
            if (m_ball_timer >= 2.f * ball_settle_time + shown_shakes * ball_shake_time) finishThrow();
            return true;
        }
        default:
            return false;
    }
}

void BattleScene::finishThrow() {
    if (m_ball_shakes < 4) {
        // it broke free, and the throw used the turn: the enemy attacks
        m_ball_phase = BallPhase::None;
        queueText(broke_free_text[m_ball_shakes]);
        m_simulator.runEnemyOnlyTurn(pickEnemyMove());
        queueMessages(m_simulator.takeBattleMessages());
        showNextMessage();
        return;
    }

    m_ball_phase = BallPhase::Caught;
    m_caught = true;
    queueText("Topp! " + m_enemy.getName() + " ble fanget!");
    //claude: music (the catch fanfare, then the victory song)
    music::jingle("caught");
    music::play("victory");
    //claude: music done

    // it joins the party as it is (HP and status stay), without the battle-only state
    Pokemon caught = m_enemy;
    m_simulator.undoTransform(caught);
    caught.resetBattleStage();
    caught.setIsConfused(false);
    caught.setConfuisionCounter(0);
    caught.setIsFlinched(false);
    caught.setIsProtected(false);
    caught.resetConsecutiveProtect();
    caught.setToxicCounter(0);
    //claude: pc (a full party: it goes to the PC, like Fire Red)
    if (!m_party.add(caught)) {
        const int box = m_storage ? m_storage->deposit(caught, m_storage->currentBox()) : -1;
        if (box >= 0) {
            queueText(caught.getName() + " ble sendt til PC-en!");
            queueText("Den ble lagt i " + m_storage->boxName(box) + ".");
        } else {
            queueText("PC-en er full! " + caught.getName() + " ble sluppet fri.");
        }
    }
    //claude: pc done
    showNextMessage();
}

void BattleScene::drawBall(sf::RenderTarget& target) const {
    if (m_ball_phase == BallPhase::None || m_ball_phase == BallPhase::Thrown) return;

    // the text box stays up (empty) while the ball is in the air or shaking
    if (m_ball_phase == BallPhase::Flying || m_ball_phase == BallPhase::Wobbling) {
        sf::Sprite box(m_text_box_texture);
        box.setPosition(bottom_box_position);
        target.draw(box);
    }

    sf::Sprite ball(m_ball_texture);
    const sf::Vector2f size = ball.getLocalBounds().size;
    ball.setOrigin(size / 2.f);

    if (m_ball_phase == BallPhase::Flying) {
        // a straight line with an arc on top
        const float t = std::min(m_ball_timer / ball_flight_time, 1.f);
        const sf::Vector2f line = ball_start + (ball_rest - ball_start) * t;
        ball.setPosition({std::round(line.x), std::round(line.y - 40.f * std::sin(t * 3.14159265f))});
        ball.setRotation(sf::degrees(720.f * t));
    } else {
        ball.setPosition(ball_rest);
        // each shake: a quick left-right wobble, then a pause
        const float shaking = m_ball_timer - ball_settle_time;
        if (m_ball_phase == BallPhase::Wobbling && shaking > 0.f && shaking < std::min(m_ball_shakes, 3) * ball_shake_time) {
            const float local = std::fmod(shaking, ball_shake_time);
            if (local < 0.4f) ball.setRotation(sf::degrees(25.f * std::sin(local / 0.4f * 2.f * 3.14159265f)));
        }
    }
    target.draw(ball);
}

void BattleScene::drawItemMenu(sf::RenderTarget& target) const {
    sf::Sprite box(m_text_box_texture);
    box.setPosition(bottom_box_position);
    target.draw(box);

    // two rows fit; the list scrolls with the cursor
    const sf::Color text_color{248, 248, 248};
    const sf::Color shadow_color{104, 88, 112};
    const std::vector<std::string> items = bagItems();
    const int first = std::max(0, m_item_cursor - 1);
    for (int row = 0; row < 2 && first + row < static_cast<int>(items.size()); row++) {
        const int index = first + row;
        const std::string& item = items[static_cast<std::size_t>(index)];
        const float y = 117.f + 16.f * static_cast<float>(row);
        drawGameText(target, m_font, m_shadow_font, utf8(item), {19.f, y}, text_color, shadow_color);
        const sf::String count = utf8("x" + std::to_string(m_inventory->count(item)));
        drawGameText(target, m_font, m_shadow_font, count, {221.f - textWidth(m_font, count), y}, text_color, shadow_color);
        if (index == m_item_cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), {11.f, y}, text_color, shadow_color);
    }
}
//claude: catching done

//claude: trainers
bool BattleScene::sendOutNextEnemy() {
    if (m_enemy_index + 1 >= m_enemy_team.size()) return false;

    ++m_enemy_index;
    m_enemy = m_enemy_team[m_enemy_index]; // same object, so the Simulator's reference stays valid
    m_simulator.switchedIn(m_enemy); //claude: more moves (clears Leech Seed, Disable, ... from the last one)
    m_exp_given = false; //claude: exp (the next one gives EXP too)
    m_participants = {m_player_index}; //claude: switching (only the one that sees it come out has fought it so far)
    m_pokemon_front_texture = loadPokemonTexture(m_enemy.getSpecies(), "front", "assets/sprites/intro/pokemon.png"); //claude: nickname (species, not the shown name)
    m_shown_hp_enemy = static_cast<float>(m_enemy.getCurrHP());
    m_target_hp_enemy = m_enemy.getCurrHP();

    queueText(m_trainer_name + " sendte ut " + m_enemy.getName() + "!");
    showNextMessage();
    return true;
}
//claude: trainers done

//claude: run away
// Gen 3: a faster (or equally fast) Pokémon always gets away; otherwise
// F = (your speed * 128 / enemy speed + 30 * tries) mod 256, and you get away if a roll 0-255 is below F
bool BattleScene::tryToRun() {
    ++m_run_attempts; // like Fire Red, this try counts too
    const int player_speed = m_player.getCalculatedStats().speed;
    const int enemy_speed = m_enemy.getCalculatedStats().speed;
    if (player_speed >= enemy_speed) return true;

    const int odds = (player_speed * 128 / enemy_speed + 30 * m_run_attempts) % 256;
    static std::mt19937 generator{std::random_device{}()};
    std::uniform_int_distribution<int> roll(0, 255);
    return roll(generator) < odds;
}
//claude: run away done

//claude: switching
// Gen 3: every participant that hasn't fainted gets an equal share of the EXP (at least 1) and the full EVs
bool BattleScene::awardExp() {
    std::vector<std::size_t> receivers;
    for (std::size_t index : m_participants) {
        const Pokemon& pokemon = index == m_player_index ? m_player : m_party.get(index);
        if (!pokemon.hasFainted()) receivers.push_back(index);
    }
    if (receivers.empty()) return false;

    const int share = std::max(1, expReward(m_enemy, !m_trainer_name.empty()) / static_cast<int>(receivers.size()));
    bool queued = false;
    for (std::size_t index : receivers) {
        if (index == m_player_index) queued = awardActiveExp(share) || queued;
        else queued = awardBenchedExp(index, share) || queued;
    }
    return queued;
}

// a switched-out participant: no box to update and no forget-a-move flow (a move that doesn't fit only gets the message)
bool BattleScene::awardBenchedExp(std::size_t index, int exp) {
    Pokemon& member = m_party.get(index);
    if (const SpeciesData* species = findSpecies(member.getSpecies())) member.addEVs(species->ev_yield);
    if (member.getLevel() >= max_level) return false;

    queueText(member.getName() + " fikk " + std::to_string(exp) + " EXP.-poeng!");
    for (int level : gainExp(member, exp)) {
        queueText(member.getName() + " steg til nivå " + std::to_string(level) + "!");
        for (const std::string& line : learnLevelUpMoves(member, level)) queueText(line);
    }
    return true;
}

bool BattleScene::hasOtherAblePokemon() const {
    for (std::size_t i = 0; i < m_party.size(); i++) {
        if (i != m_player_index && !m_party.get(i).hasFainted()) return true;
    }
    return false;
}

void BattleScene::openPartyScreen(bool forced) {
    m_party.get(m_player_index) = m_player; // so the screen shows its HP now; saveToParty cleans it up later
    m_forced_switch = forced;
    auto scene = std::make_unique<PartyScene>(m_party, PartyMode::Choose, [this](int picked) { m_switch_pick = picked; }, !forced);
    scene->setPickCheck([this](int index) -> std::string {
        const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(index));
        if (pokemon.hasFainted()) return pokemon.getName() + " har ingen krefter igjen!";
        if (static_cast<std::size_t>(index) == m_player_index) return pokemon.getName() + " kjemper allerede!";
        return "";
    });
    m_party_scene = std::move(scene);
    m_phase = Phase::Messages;
    m_textbox.setText({});
}

void BattleScene::handleSwitchPick(int index) {
    if (index < 0) {
        m_phase = Phase::ChooseAction;
        return;
    }
    const std::size_t picked = static_cast<std::size_t>(index);
    if (m_forced_switch) {
        // after a faint the new one just comes out, without a free enemy turn
        sendInPlayer(picked);
        showNextMessage();
        return;
    }
    m_pending_switch = picked; // sent in by afterMessages once this is shown
    queueText("Kom tilbake, " + m_player.getName() + "!");
    showNextMessage();
}

void BattleScene::sendInPlayer(std::size_t index) {
    saveToParty();
    m_player_index = index;
    m_player = m_party.get(index); // same object, so the Simulator's reference stays valid
    m_simulator.switchedIn(m_player);
    m_pokemon_back_texture = loadPokemonTexture(m_player.getSpecies(), "back", "assets/sprites/intro/pokemon_back.png");

    m_shown_hp_player = static_cast<float>(m_player.getCurrHP());
    m_target_hp_player = m_player.getCurrHP();
    m_shown_exp = expProgress(m_player);
    m_exp_target = m_shown_exp;
    m_shown_level = m_player.getLevel();
    m_shown_max_hp = m_player.getCalculatedStats().hp;
    m_leveled_up = false; // only the one fighting at the end may evolve
    m_cursor = 0;
    if (!m_enemy.hasFainted() && std::find(m_participants.begin(), m_participants.end(), index) == m_participants.end()) {
        m_participants.push_back(index);
    }
    queueText("Kom igjen, " + m_player.getName() + "!");
}
//claude: switching done

//claude: exp
bool BattleScene::awardActiveExp(int exp) { //claude: switching (was: awardExp(), which worked out the EXP itself)
    if (m_player.hasFainted()) return false;

    // EVs come even at level 100
    if (const SpeciesData* species = findSpecies(m_enemy.getSpecies())) m_player.addEVs(species->ev_yield);
    if (m_player.getLevel() >= max_level) return false;

    //claude: level-up display
    // the EXP is given one level at a time, so every "steg til nivå" message carries the box values for its level:
    // the bar fills up to full, then the level and HP change and it starts again from empty
    gainExp(m_player, 0); // only lifts EXP made without it to the bottom of the level
    const GrowthRate rate = growthRateOf(m_player);
    queueText(m_player.getName() + " fikk " + std::to_string(exp) + " EXP.-poeng!");
    m_queue_display.back() = PlayerDisplay{m_player.getLevel(), m_player.getCalculatedStats().hp, m_player.getCurrHP(), 0.f, false};
    std::size_t last_display = m_queue_display.size() - 1; // gets its bar target once we know if another level-up follows

    int remaining = exp;
    while (remaining > 0 && m_player.getLevel() < max_level) {
        const int hp_before = m_player.getCurrHP();
        const int chunk = std::min(remaining, expForLevel(rate, m_player.getLevel() + 1) - m_player.getExp());
        remaining -= chunk;
        const std::vector<int> levels = gainExp(m_player, chunk);
        if (levels.empty()) break;

        const int level = levels.back();
        m_leveled_up = true;
        m_queue_display[last_display]->exp_target = 1.f; // fill up before the level-up
        queueText(m_player.getName() + " steg til nivå " + std::to_string(level) + "!");
        m_queue.back().hp1 = hp_before; // the HP jumps when this is shown instead of sliding up during the EXP message
        m_queue_display.back() = PlayerDisplay{level, m_player.getCalculatedStats().hp, m_player.getCurrHP(), 0.f, true};
        last_display = m_queue_display.size() - 1;
        std::vector<std::string> waiting; //claude: forget move
        for (const std::string& line : learnLevelUpMoves(m_player, level, &waiting)) queueText(line); //claude: forget move (moves that don't fit go to waiting)
        //claude: forget move
        for (const std::string& move : waiting) {
            m_learn_moves.push_back(move);
            queueText(""); // marker, see showNextMessage
        }
        //claude: forget move done
    }
    m_queue_display[last_display]->exp_target = expProgress(m_player);
    return true;
    //claude: level-up display done
}
//claude: exp done

std::vector<int> BattleScene::menuMoves() const {
    std::vector<int> indexes;
    const int count = static_cast<int>(m_player.getMoves().size());
    for (int i = 1; i < count && indexes.size() < 4; i++) indexes.push_back(i);
    return indexes;
}

int BattleScene::pickEnemyMove() {
    const std::vector<Move> moves = m_enemy.getMoves();
    std::vector<int> usable;
    for (int i = 1; i < static_cast<int>(moves.size()); i++) {
        if (m_simulator.canSelectMove(m_enemy, i)) usable.push_back(i); //claude: more moves (was: has PP; now also not disabled)
    }
    if (usable.empty()) return 0; // Struggle

    static std::mt19937 generator{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> pick(0, usable.size() - 1);
    return usable[pick(generator)];
}

//claude: party
void BattleScene::saveToParty() {
    // stat stages, confusion, flinch, protect and the toxic count only last for one battle;
    // HP, PP and status (burn, poison, sleep, ...) stay, like in Fire Red
    m_simulator.undoTransform(m_player); //claude: more moves (a Ditto that used Transform turns back)
    m_player.resetBattleStage();
    m_player.setIsConfused(false);
    m_player.setConfuisionCounter(0);
    m_player.setIsFlinched(false);
    m_player.setIsProtected(false);
    m_player.resetConsecutiveProtect();
    m_player.setToxicCounter(0);

    m_party.get(m_player_index) = m_player;
}
//claude: party done

void BattleScene::playTurn(int player_move) {
    m_simulator.runTurn(player_move, pickEnemyMove());
    queueMessages(m_simulator.takeBattleMessages());
    showNextMessage();
}

constexpr float battle_fade_in = 0.3f; // seconds //claude: battle transition

void BattleScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;
    if (m_fade_in_timer < battle_fade_in) return; // still fading in from black //claude: battle transition

    using Key = sf::Keyboard::Key;
    const bool a_button = key->code == Key::Space || key->code == Key::Enter;
    const bool b_button = key->code == Key::LShift || key->code == Key::RShift; //claude: b button

    if (m_phase == Phase::Messages) {
        if (a_button || b_button) m_textbox.advance(); //claude: b button (like Fire Red, B also moves the text on)
        return;
    }

    //claude: catching
    // the bag: up/down picks an item, A uses it, B goes back to the action menu
    if (m_phase == Phase::ChooseItem) {
        const std::vector<std::string> items = bagItems();
        const int count = static_cast<int>(items.size());
        if (key->code == Key::Up || key->code == Key::W) m_item_cursor = std::max(m_item_cursor - 1, 0);
        else if (key->code == Key::Down || key->code == Key::S) m_item_cursor = std::min(m_item_cursor + 1, count - 1);
        else if (b_button) m_phase = Phase::ChooseAction;
        else if (a_button && m_item_cursor < count && items[static_cast<std::size_t>(m_item_cursor)] == pokeball_item) throwBall();
        //claude: medicine
        else if (a_button && m_item_cursor < count) {
            const std::string& item = items[static_cast<std::size_t>(m_item_cursor)];
            if (isReviveItem(item)) { //claude: revive
                openReviveScreen(item); //claude: revive
            } else if (itemNeedsMove(item)) { //claude: revive (was: if)
                m_ether_item = item;
                m_cursor = 0;
                m_phase = Phase::ChooseMove;
            } else {
                useMedicine(item, -1);
            }
        }
        //claude: medicine done
        return;
    }
    //claude: catching done

    //claude: action menu
    // 0 1 / 2 3 like the move menu; all four options are always there
    if (m_phase == Phase::ChooseAction) {
        if (key->code == Key::Left || key->code == Key::A || key->code == Key::Right || key->code == Key::D) m_action_cursor ^= 1;
        else if (key->code == Key::Up || key->code == Key::W || key->code == Key::Down || key->code == Key::S) m_action_cursor ^= 2;
        else if (a_button) chooseAction(static_cast<Action>(m_action_cursor));
        return;
    }

    //claude: medicine
    // the move menu is picking which move an Ether goes to: B goes back to the bag, A uses it
    if (!m_ether_item.empty() && b_button) {
        m_ether_item.clear();
        m_phase = Phase::ChooseItem;
        return;
    }
    //claude: medicine done
    // B in the move menu goes back to the action menu
    if (b_button) {
        m_phase = Phase::ChooseAction;
        return;
    }
    //claude: action menu done

    // move menu: 0 1 / 2 3; flipping bit 0 goes left/right, bit 1 up/down
    const std::vector<int> moves = menuMoves();
    const int count = static_cast<int>(moves.size());
    int next = m_cursor;
    if (key->code == Key::Left || key->code == Key::A || key->code == Key::Right || key->code == Key::D) next = m_cursor ^ 1;
    if (key->code == Key::Up || key->code == Key::W || key->code == Key::Down || key->code == Key::S) next = m_cursor ^ 2;
    if (next != m_cursor && next < count) {
        m_cursor = next;
        return;
    }

    if (a_button && m_cursor < count) {
        const int move_index = moves[static_cast<std::size_t>(m_cursor)];
        //claude: medicine
        if (!m_ether_item.empty()) {
            const std::string item = m_ether_item;
            m_ether_item.clear();
            useMedicine(item, move_index);
            return;
        }
        //claude: medicine done
        if (!m_simulator.isValidMoveCheck(m_player, move_index)) {
            // out of PP: show why, then back to the menu
            m_back_to_moves = true; //claude: action menu
            queueMessages(m_simulator.takeBattleMessages());
            showNextMessage();
            return;
        }
        playTurn(move_index);
    }
}

SceneTransition BattleScene::update(sf::Time dt) {
    //claude: battle transition
    if (m_fade_in_timer < battle_fade_in) {
        m_fade_in_timer += std::min(dt.asSeconds(), 1.f / 30.f);
        return {SceneAction::None, nullptr};
    }
    //claude: battle transition done
    if (m_learn_scene) return {SceneAction::Push, std::move(m_learn_scene)}; //claude: forget move
    //claude: switching
    if (m_party_scene) return {SceneAction::Push, std::move(m_party_scene)};
    if (m_switch_pick) {
        const int picked = *m_switch_pick;
        m_switch_pick.reset();
        if (!m_revive_item.empty()) useRevive(picked); //claude: revive
        else handleSwitchPick(picked); //claude: revive (was without else)
    }
    //claude: switching done
    if (m_leave && m_next_scene) return {SceneAction::Replace, std::move(m_next_scene)}; //claude: exp (evolution)
    if (m_leave) return {SceneAction::Pop, nullptr};

    const float step = std::min(dt.asSeconds(), 1.f / 30.f);
    slide(m_shown_hp_player, m_target_hp_player, static_cast<float>(m_player.getCalculatedStats().hp), step);
    slide(m_shown_hp_enemy, m_target_hp_enemy, static_cast<float>(m_enemy.getCalculatedStats().hp), step);
    //claude: exp
    // the EXP bar fills up over about a second; after a level-up it starts again from empty
    m_shown_exp = std::min(m_shown_exp + step, m_exp_target); //claude: level-up display (target comes from the shown message)
    //claude: exp done
    m_textbox.update(dt);

    // next message once this one is dismissed and the bars have stopped
    const bool bars_still = m_shown_hp_player == static_cast<float>(m_target_hp_player)
                         && m_shown_hp_enemy == static_cast<float>(m_target_hp_enemy)
                         && m_shown_exp >= m_exp_target; //claude: level-up display (wait for the EXP bar too)
    if (m_phase == Phase::Messages && m_textbox.isFinished() && bars_still && updateBall(step)) return {SceneAction::None, nullptr}; //claude: catching (the ball animation holds up the messages)
    if (m_phase == Phase::Messages && m_textbox.isFinished() && bars_still) {
        if (!m_queue.empty()) showNextMessage();
        else afterMessages();
    }

    return {SceneAction::None, nullptr};
}

void BattleScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    target.draw(sf::Sprite(m_background_texture));

    // a fainted Pokémon disappears once its bar has run out
    const bool enemy_in_ball = m_ball_phase == BallPhase::Wobbling || m_ball_phase == BallPhase::Caught; //claude: catching
    if ((m_enemy.getCurrHP() > 0 || m_shown_hp_enemy > 0.f) && !enemy_in_ball) { //claude: catching (hidden while inside the ball)
        sf::Sprite enemy(m_pokemon_front_texture);
        enemy.setPosition(enemy_sprite_position);
        target.draw(enemy);
    }
    if (m_player.getCurrHP() > 0 || m_shown_hp_player > 0.f) {
        sf::Sprite player(m_pokemon_back_texture);
        player.setPosition(player_sprite_position);
        target.draw(player);
    }

    drawPokemonInfo(target, m_enemy, m_shown_hp_enemy, false);
    drawPokemonInfo(target, m_player, m_shown_hp_player, true);
    drawBall(target); //claude: catching

    if (m_phase == Phase::ChooseMove) drawMoveMenu(target);
    else if (m_phase == Phase::ChooseItem) drawItemMenu(target); //claude: catching
    else if (m_phase == Phase::ChooseAction) drawActionMenu(target); //claude: action menu
    else m_textbox.draw(target);

    //claude: battle transition
    if (m_fade_in_timer < battle_fade_in) {
        sf::RectangleShape black({240.f, 160.f});
        black.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(255.f * (1.f - m_fade_in_timer / battle_fade_in))));
        target.draw(black);
    }
    //claude: battle transition done
}

//claude: action menu
void BattleScene::drawActionMenu(sf::RenderTarget& target) const {
    sf::Sprite menu(m_action_menu_texture);
    menu.setPosition(bottom_box_position);
    target.draw(menu);

    // the question in the narrow box, in the battle text's colours
    const sf::Color text_color{248, 248, 248};
    const sf::Color shadow_color{104, 88, 112};
    drawGameText(target, m_font, m_shadow_font, utf8("Hva vil"), {11.f, 117.f}, text_color, shadow_color);
    drawGameText(target, m_font, m_shadow_font, utf8(m_player.getName() + " gjøre?"), {11.f, 133.f}, text_color, shadow_color);

    static const char* labels[4] = {"KAMP", "SEKK", "POKéMON", "LØP"};
    static constexpr float column_x[2] = {136.f, 192.f};
    static constexpr float row_y[2] = {121.f, 137.f};
    for (int i = 0; i < 4; i++) {
        const sf::Vector2f position{column_x[i % 2], row_y[i / 2]};
        drawGameText(target, m_font, m_shadow_font, utf8(labels[i]), position, menu_text, menu_shadow);
        if (i == m_action_cursor) {
            drawGameText(target, m_font, m_shadow_font, utf8("▶"), position - sf::Vector2f{8.f, 0.f}, menu_text, menu_shadow);
        }
    }
}
//claude: action menu done

void BattleScene::drawPokemonInfo(sf::RenderTarget& target, const Pokemon& pokemon, float shown_hp, bool is_player) const {
    const sf::Vector2f box = is_player ? player_box_position : enemy_box_position;
    sf::Sprite box_sprite(is_player ? m_player_box_texture : m_enemy_box_texture);
    box_sprite.setPosition(box);
    target.draw(box_sprite);

    // name, and the level after the box's own "Lv"
    const float name_x = is_player ? 16.f : 7.f;
    const float level_x = is_player ? 90.f : 81.f;
    drawGameText(target, m_font, m_shadow_font, utf8(pokemon.getName()), box + sf::Vector2f{name_x, 0.f}, info_text, info_shadow);
    drawGameText(target, m_font, m_shadow_font, utf8(std::to_string(is_player ? m_shown_level : pokemon.getLevel())), box + sf::Vector2f{level_x, 2.f}, info_text, info_shadow); //claude: level-up display

    // HP bar: coloured part for the HP left, the rest dark
    const float max_hp = static_cast<float>(std::max(is_player ? m_shown_max_hp : pokemon.getCalculatedStats().hp, 1)); //claude: level-up display
    const float ratio = std::clamp(shown_hp / max_hp, 0.f, 1.f);
    float filled = std::round(bar_width * ratio);
    if (shown_hp > 0.f && filled < 1.f) filled = 1.f; // never look empty while there is HP left
    const BarColors& colors = ratio > 0.5f ? hp_green : ratio > 0.2f ? hp_yellow : hp_red;
    const sf::Vector2f bar = box + (is_player ? player_bar_offset : enemy_bar_offset);

    drawRect(target, bar, {bar_width, 3.f}, hp_empty);
    drawRect(target, bar, {filled, 1.f}, colors.top);
    drawRect(target, bar + sf::Vector2f{0.f, 1.f}, {filled, 2.f}, colors.bottom);

    // your own Pokémon also shows the numbers, right-aligned under the bar
    if (is_player) {
        const int hp = static_cast<int>(std::ceil(shown_hp));
        const sf::String numbers = utf8(std::to_string(hp) + "/" + std::to_string(m_shown_max_hp)); //claude: level-up display
        const float right_edge = box.x + 96.f;
        drawGameText(target, m_font, m_shadow_font, numbers, {right_edge - textWidth(m_font, numbers), box.y + 20.f}, info_text, info_shadow);

        //claude: exp
        const float exp_filled = std::round(exp_bar_width * m_shown_exp);
        const sf::Vector2f exp_bar = box + exp_bar_offset;
        drawRect(target, exp_bar, {exp_filled, 1.f}, exp_top);
        drawRect(target, exp_bar + sf::Vector2f{0.f, 1.f}, {exp_filled, 1.f}, exp_bottom);
        //claude: exp done
    }
}

void BattleScene::drawMoveMenu(sf::RenderTarget& target) const {
    sf::Sprite menu(m_menu_texture);
    menu.setPosition(bottom_box_position);
    target.draw(menu);

    const std::vector<Move> all_moves = m_player.getMoves();
    const std::vector<int> moves = menuMoves();
    static constexpr float column_x[2] = {16.f, 88.f};
    static constexpr float row_y[2] = {121.f, 137.f};

    for (std::size_t i = 0; i < moves.size(); i++) {
        const sf::Vector2f position{column_x[i % 2], row_y[i / 2]};
        drawGameText(target, m_font, m_shadow_font, utf8(all_moves[static_cast<std::size_t>(moves[i])].getName()), position, menu_text, menu_shadow);
        if (static_cast<int>(i) == m_cursor) {
            drawGameText(target, m_font, m_shadow_font, utf8("▶"), position - sf::Vector2f{8.f, 0.f}, menu_text, menu_shadow);
        }
    }

    // PP panel: "PP" and "/" are in the art, the numbers go around the slash; the type goes below
    if (m_cursor < static_cast<int>(moves.size())) {
        const Move& move = all_moves[static_cast<std::size_t>(moves[static_cast<std::size_t>(m_cursor)])];
        const sf::String current = utf8(std::to_string(move.getCurrPP()));
        const sf::String maximum = utf8(std::to_string(move.getMaxPP()));
        drawGameText(target, m_font, m_shadow_font, current, {212.f - textWidth(m_font, current), row_y[0]}, menu_text, menu_shadow);
        drawGameText(target, m_font, m_shadow_font, maximum, {233.f - textWidth(m_font, maximum), row_y[0]}, menu_text, menu_shadow);
        drawGameText(target, m_font, m_shadow_font, utf8(typeName(move.getType())), {168.f, row_y[1]}, menu_text, menu_shadow);
    }
}

//claude: party
std::unique_ptr<BattleScene> makeTestBattle(Party& party) {
    static const std::vector<Pokemon> dex = loadPokemon();
    static std::mt19937 generator{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> pick(0, dex.size() - 1);

    //claude: more moves (real learnset moves for their level, instead of Tackle/Flamethrower/Thunderbolt/Shadow Ball)
    constexpr int stand_in_level = 10;

    // stand-in until the starter can be picked in the lab
    if (party.isEmpty()) {
        if (std::optional<Pokemon> pokemon = makePokemon(dex[pick(generator)].getName(), stand_in_level)) party.add(*pokemon);
    }
    //claude: more moves done

    const int lead = party.firstAbleIndex();
    if (lead < 0) {
        std::cerr << "Test battle: nobody in the party can fight\n";
        return nullptr;
    }
    const std::size_t player_index = static_cast<std::size_t>(lead);

    // a different species than yours, if there is one
    std::size_t enemy_species = pick(generator);
    while (dex.size() > 1 && dex[enemy_species].getName() == party.get(player_index).getSpecies()) enemy_species = pick(generator); //claude: more moves (getSpecies, so a nickname doesn't matter)

    //claude: more moves (the enemy is at your level, with its own moves for that level)
    std::optional<Pokemon> enemy = makePokemon(dex[enemy_species].getName(), party.get(player_index).getLevel());
    if (!enemy) return nullptr;
    return std::make_unique<BattleScene>(party, player_index, *enemy);
    //claude: more moves done
}
//claude: party done
//claude: battle scene done
