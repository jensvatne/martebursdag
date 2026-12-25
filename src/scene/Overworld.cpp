#include "scene/Overworld.h"
#include "scene/IntroScene.h" //claude: intro
#include "scene/DialogueScene.h" //claude: dialogue
#include "scene/NamingScene.h" //claude: naming
#include "battlescene/BattleScene.h" //claude: battle scene
#include "battlescene/BattleTransition.h" //claude: battle transition
#include "audio/Music.h" //claude: music
#include "pokemon/PokemonFactory.h" //claude: give pokemon
#include "scene/StartMenuScene.h" //claude: start menu
#include "game/Items.h" //claude: medicine
#include "scene/MartScene.h" //claude: mart
#include "scene/DebugMenuScene.h" //claude: debug menu
#include "scene/CreditsScene.h" //claude: credits
#include "scene/PCScene.h" //claude: pc
#include "world/Trainers.h" //claude: debug menu (beatenFlag)
#include <utility>
#include <iostream>
#include <optional> //claude: for std::optional, used to hold 'no direction pressed'
#include <cstdlib> //claude: scripts (std::abs)
#include <cmath> //claude: ledges (std::round)
#include <cctype> //claude: snorlax caught (std::tolower)
//claude solution for fade to black
#include <algorithm>
#include <cstdint>
//claude solution for fade to black done

Overworld::Overworld(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage, const std::string& filepath, sf::Vector2i start_tile, direction start_facing) : //claude: pc (added storage) //claude: intro (added start tile and facing), game flags (added flags), party (added party) //claude: inventory (added inventory)
    m_flags{flags}, //claude: game flags
    m_party{party}, //claude: party
    m_inventory{inventory}, //claude: inventory
    m_storage{storage}, //claude: pc
    m_player_texture{"assets/sprites/players/marte/walk.png"}, //claude to toggle outfits
    m_player_winter_texture{"assets/sprites/players/marte/walk_winter.png"}, //claude to toggle outfits
    m_player_run_texture{"assets/sprites/players/marte/run.png"}, //claude: running
    m_player_run_winter_texture{"assets/sprites/players/marte/run_winter.png"}, //claude: running
    m_player_bike_texture{"assets/sprites/players/marte/bike.png"}, //claude: bike
    m_player_bike_winter_texture{"assets/sprites/players/marte/bike_winter.png"}, //claude: bike
    m_player{start_tile, start_facing, 16, m_player_texture} //claude: intro (uses the start tile and facing)
{
    m_tilemap.loadFromFile(filepath);
    m_map_path = filepath; //claude: respawn point
    spawnNpcs();
    updateCamera();
}

void Overworld::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;
    if (m_player.isMoving() || m_changing_outfit || m_fade_phase != FadePhase::None) return;
    if (m_script) return; //claude: scripts (no input while a script runs)

    if (key->code == sf::Keyboard::Key::Tab) { //claude to toggle outfits 
        m_changing_outfit = true; //claude to toggle outfits
        m_outfit_swapped = false; //claude to toggle outfits
        m_outfit_timer = 0.f; //claude to toggle outfits
        m_facing_before_change = m_player.getFacing(); //claude to toggle outfits
        return;
    }

    //claude: bike
    // C (placeholder for a registered bike): get on or off, once Marte has a bike; not indoors
    if (key->code == sf::Keyboard::Key::C && m_flags.isSet("has_bike")) {
        if (m_biking) setBike(false);
        else if (m_tilemap.isIndoor()) m_pending_dialogue = std::vector<std::string>{"Du kan ikke sykle innendørs!"};
        else setBike(true);
        return;
    }
    //claude: bike done


    //claude: debug menu
    if ((key->code == sf::Keyboard::Key::F1 || key->code == sf::Keyboard::Key::Num1) && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M)) { //claude: debug menu (M + F1, or M + 1: F1 doesn't reach the game in most browsers / on Macs)
        m_debug_menu_to_open = 0;
        return;
    }
    //claude: debug menu done

    //claude: start menu
    if (key->code == sf::Keyboard::Key::Escape || key->code == sf::Keyboard::Key::X) {
        m_open_start_menu = true;
        return;
    }
    //claude: start menu done

    // A button: spacebar, with Enter and Space as extras  
    if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter) {
        interact();
    }
}

// spins the player in place and swaps the outfit halfway through //claude to toggle outfits
//claude: running
void Overworld::setRunning(bool running) {
    m_running = running && !m_biking; //claude: bike (no running on the bike)
    m_player.setSpeedFactor(m_biking ? bike_speed_factor : (m_running ? 2.f : 1.f)); //claude: bike (the bike keeps its own speed)
    refreshPlayerTexture();
}

//claude: bike
void Overworld::setBike(bool on) {
    m_biking = on;
    setRunning(false); // sets the speed factor and the sheet
}
//claude: bike done

void Overworld::refreshPlayerTexture() {
    if (m_biking) { m_player.setTexture(m_wearing_winter ? m_player_bike_winter_texture : m_player_bike_texture); return; } //claude: bike
    if (m_running) m_player.setTexture(m_wearing_winter ? m_player_run_winter_texture : m_player_run_texture);
    else m_player.setTexture(m_wearing_winter ? m_player_winter_texture : m_player_texture);
}
//claude: running done

void Overworld::updateOutfitChange(sf::Time dt) { //claude to toggle outfits
    static constexpr direction spin_order[4] = {DOWN, LEFT, UP, RIGHT}; //claude to toggle outfits
    m_outfit_timer += dt.asSeconds(); //claude to toggle outfits
    int step = static_cast<int>(m_outfit_timer / outfit_spin_step); //claude to toggle outfits

    if (!m_outfit_swapped && step >= outfit_spin_steps / 2) { //claude to toggle outfits
        m_wearing_winter = !m_wearing_winter; //claude to toggle outfits
        refreshPlayerTexture(); //claude: running (was: setTexture with the walk sheet for the outfit)
        m_outfit_swapped = true; //claude to toggle outfits
    } //claude to toggle outfits

    if (step >= outfit_spin_steps) { //claude to toggle outfits
        m_player.setFacing(m_facing_before_change); //claude to toggle outfits
        m_changing_outfit = false; //claude to toggle outfits
        m_turn_timer = 0.f; //claude to toggle outfits
        m_turned_this_press = false; //claude to toggle outfits
        return; //claude to toggle outfits
    } //claude to toggle outfits

    m_player.setFacing(spin_order[step % 4]); //claude to toggle outfits
} //claude to toggle outfits


// true if the arrow key or the WASD key for this direction is held
static bool isDirectionKeyHeld(direction dir) {
    using Key = sf::Keyboard::Key;
    switch (dir) {
        case UP:    return sf::Keyboard::isKeyPressed(Key::Up)    || sf::Keyboard::isKeyPressed(Key::W);
        case DOWN:  return sf::Keyboard::isKeyPressed(Key::Down)  || sf::Keyboard::isKeyPressed(Key::S);
        case LEFT:  return sf::Keyboard::isKeyPressed(Key::Left)  || sf::Keyboard::isKeyPressed(Key::A);
        case RIGHT: return sf::Keyboard::isKeyPressed(Key::Right) || sf::Keyboard::isKeyPressed(Key::D);
    }
    return false;
}

// adds newly pressed directions to the back, removes released ones
void Overworld::updateHeldDirections() {
    static constexpr direction all_directions[4] = {UP, DOWN, LEFT, RIGHT};
    for (direction dir : all_directions) {
        auto it = std::find(m_held_directions.begin(), m_held_directions.end(), dir);
        bool held = isDirectionKeyHeld(dir);
        if (held && it == m_held_directions.end()) m_held_directions.push_back(dir);
        else if (!held && it != m_held_directions.end()) m_held_directions.erase(it);
    }
}

void Overworld::spawnNpcs() {
    m_npcs.clear();
    m_hidden_npcs.clear(); //claude: npc conditions

    for (const auto& spawn : m_tilemap.getNpcSpawns()) {
        if (!m_flags.check(spawn.condition)) { m_hidden_npcs.insert(spawn.id); continue; } //claude: npc conditions (not there while the condition fails)
        auto it = m_npc_textures.find(spawn.sprite_path);

        if (it == m_npc_textures.end()) {
            sf::Texture texture;
            if (!texture.loadFromFile(spawn.sprite_path)) {
                std::cerr << "Overworld: failed to load npc sprite " << spawn.sprite_path << " for '" << spawn.id << "', skiping\n";
                continue;
            }
            it = m_npc_textures.emplace(spawn.sprite_path, std::move(texture)).first;
        }
        m_npcs.push_back(Npc{spawn.id, GridActor(spawn.tile, spawn.facing, m_tilemap.getTileSize(), it->second)});
    }
}

//claude: npc conditions
void Overworld::refreshNpcs() {
    // only reacts when a condition flips, so NPCs moved or despawned by a script are left alone
    for (const auto& spawn : m_tilemap.getNpcSpawns()) {
        const bool should_be_there = m_flags.check(spawn.condition);
        const bool hidden = m_hidden_npcs.count(spawn.id) > 0;

        if (!should_be_there && !hidden) {
            m_hidden_npcs.insert(spawn.id);
            std::erase_if(m_npcs, [&](const Npc& npc) { return npc.id == spawn.id; });
        }
        else if (should_be_there && hidden) {
            m_hidden_npcs.erase(spawn.id);
            auto it = m_npc_textures.find(spawn.sprite_path);
            if (it == m_npc_textures.end()) {
                sf::Texture texture;
                if (!texture.loadFromFile(spawn.sprite_path)) {
                    std::cerr << "Overworld: failed to load npc sprite " << spawn.sprite_path << " for '" << spawn.id << "', skipping\n";
                    continue;
                }
                it = m_npc_textures.emplace(spawn.sprite_path, std::move(texture)).first;
            }
            m_npcs.push_back(Npc{spawn.id, GridActor(spawn.tile, spawn.facing, m_tilemap.getTileSize(), it->second)});
        }
    }
}
//claude: npc conditions done

void Overworld::interact() {
    sf::Vector2i facing_tile = m_player.getPosition() + directionToOffset(m_player.getFacing()); //claude: counters (not const, see below)

    //claude: counters
    // talking across a counter: if nobody stands on the faced counter tile, look one tile further
    if (m_tilemap.isCounter(facing_tile)) {
        bool npc_on_counter = false;
        for (const auto& npc : m_npcs) {
            if (npc.actor.getPosition() == facing_tile) npc_on_counter = true;
        }
        if (!npc_on_counter) facing_tile += directionToOffset(m_player.getFacing());
    }
    //claude: counters done

    for (auto& npc: m_npcs) {
        if (npc.actor.getPosition() == facing_tile) {
            npc.actor.setFacing(oppositeDirection(m_player.getFacing()));
            //claude: trainers (an unbeaten trainer challenges you instead of just talking)
            const NpcSpawn* spawn = findSpawn(npc.id);
            if (spawn != nullptr && canChallenge(*spawn)) {
                startTrainerScript(npc.id, spawn->trainer, false);
                return;
            }
            //claude: trainers done
            //claude: npc dialogue (this NPC's lines, or a placeholder if it has none)
            if (!startDialogue(npc.id)) { //claude: game flags (picks the version that fits the flags)
                m_pending_dialogue = std::vector<std::string>{"Hei! Jeg er " + npc.id + "."};
            }
            //claude: npc dialogue done
            return;
        }
    }

    //claude: pc
    // a PC tile (tile property "pc") straight ahead: switch it on
    if (m_tilemap.isPC(m_player.getPosition() + directionToOffset(m_player.getFacing()))) m_open_pc = true;
    //claude: pc done
};

//claude: game flags
bool Overworld::startDialogue(const std::string& id) {
    const DialogueVariant* variant = pickDialogue(m_dialogue, id, m_flags);
    if (variant == nullptr) return false;

    for (const auto& change : variant->changes) {
        if (change.value) m_flags.set(change.flag);
        else m_flags.clear(change.flag);
    }

    //claude: starter selection
    // "> script id": this version runs a script (not from inside another script, that would cut it off)
    if (!variant->script.empty()) {
        if (m_script) {
            std::cerr << "dialogue '" << id << "': can't start script '" << variant->script << "' while a script runs\n";
        } else {
            startScript(variant->script);
            if (variant->lines.empty()) return true;
        }
    }
    //claude: starter selection done

    if (variant->lines.empty()) return false;
    m_pending_dialogue = variant->lines;
    return true;
}

void Overworld::onResume() {
    // a trigger's dialogue just closed: now do its warp, with the usual fade
    if (!m_warp_after_dialogue) return;

    m_pending_warp = m_warp_after_dialogue;
    m_warp_after_dialogue.reset();
    m_fade_phase = FadePhase::FadingOut;
    m_fade_timer = 0.f;
}
//claude: game flags done

// claude løsning under -----------------------------------------------------------------------
SceneTransition Overworld::update(sf::Time dt) {
    //claude: music (the map's song, or a challenging trainer's battle song / a script's "music" song)
    const std::string song = m_music_override.empty() ? music::songForMap(m_map_path) : m_music_override;
    if (!song.empty()) music::play(song);
    //claude: music done
    //claude: intro
    // debug: the debug menu's "Spill introen" plays the intro (was: holding 1, 2 and 3) //claude: debug menu
    using Key = sf::Keyboard::Key;
    if (m_debug_play_intro) { //claude: debug menu (was: the 1+2+3 keys)
        m_debug_play_intro = false; //claude: debug menu
        return {SceneAction::Replace, std::make_unique<IntroScene>(m_flags, m_party, m_inventory, m_storage)}; //claude: game flags (passes the flags on), party (passes the party on) //claude: inventory (passes the inventory on) //claude: pc (and the storage)
    }
    //claude: intro done

    //claude: battle scene
    // debug: holding 4, 5 and 6 together starts a test battle (once per press, not again while still held)
    const bool start_battle = m_debug_test_battle && !m_script && m_fade_phase == FadePhase::None && !m_player.isMoving(); //claude: debug menu (was: the 4+5+6 keys)
    m_debug_test_battle = false; //claude: debug menu
    if (start_battle) {
        std::unique_ptr<BattleScene> battle = makeTestBattle(m_party); //claude: party
        if (battle) battle->setInventory(&m_inventory); //claude: catching
        if (battle) battle->setStorage(&m_storage); //claude: pc
        if (battle) return {SceneAction::Push, std::make_unique<BattleTransitionScene>(std::move(battle))}; //claude: party (nullptr: nobody can fight) //claude: battle transition
    }
    //claude: battle scene done


    //claude: encounters (a wild Pokémon jumped out of the grass on the last step)
    //claude: wild whiteout
    // the last wild battle was lost: heal and send Marte home, like losing to a trainer
    if (m_wild_lost) {
        m_wild_lost = false;
        whiteOut();
    }
    //claude: wild whiteout done
    if (m_pending_wild) {
        Pokemon wild = std::move(*m_pending_wild);
        m_pending_wild.reset();
        const int lead = m_party.firstAbleIndex();
        if (lead >= 0) {
            setRunning(false);
            //claude: catching (the battle gets the inventory, for throwing Pokéballs)
            auto battle = std::make_unique<BattleScene>(m_party, static_cast<std::size_t>(lead), std::vector<Pokemon>{wild}, "", //claude: wild whiteout (the constructor that takes on_end; "" = wild)
                [this](bool won) { if (!won) m_wild_lost = true; }); //claude: wild whiteout
            battle->setInventory(&m_inventory);
            battle->setStorage(&m_storage); //claude: pc
            return {SceneAction::Push, std::make_unique<BattleTransitionScene>(std::move(battle))}; //claude: battle transition
            //claude: catching done
        }
    }
    //claude: encounters done

    //claude: trainers (the battle command of a running script started a trainer battle)
    if (m_pending_battle) {
        setRunning(false);
        m_music_override.clear(); //claude: music (the battle plays its own song; the map's comes back after it)
        if (auto* battle = dynamic_cast<BattleScene*>(m_pending_battle.get())) { battle->setInventory(&m_inventory); battle->setStorage(&m_storage); } //claude: catching //claude: pc (and the storage)
        return {SceneAction::Push, std::make_unique<BattleTransitionScene>(std::move(m_pending_battle))}; //claude: battle transition
    }
    //claude: trainers done

    //claude: debug menu
    if (m_debug_pick) {
        const auto [menu, index] = *m_debug_pick;
        m_debug_pick.reset();
        applyDebugPick(menu, index);
    }
    if (m_debug_menu_to_open >= 0 && !m_script && m_fade_phase == FadePhase::None && !m_player.isMoving()) {
        const int menu = m_debug_menu_to_open;
        m_debug_menu_to_open = -1;
        setRunning(false);
        return {SceneAction::Push, makeDebugMenu(menu)};
    }
    //claude: debug menu done

    //claude: start menu
    if (m_open_start_menu) {
        m_open_start_menu = false;
        if (!m_script && !m_pending_dialogue && m_fade_phase == FadePhase::None && !m_player.isMoving()) {
            setRunning(false);
            return {SceneAction::Push, std::make_unique<StartMenuScene>(m_party, m_inventory, [this] { m_pending_save = true; })}; //claude: bag (start menu gets the inventory) //claude: save game (LAGRE)
        }
    }
    //claude: pc
    if (m_open_pc) {
        m_open_pc = false;
        setRunning(false);
        return {SceneAction::Push, std::make_unique<PCScene>(m_party, m_storage)};
    }
    //claude: pc done
    //claude: save game
    if (m_pending_save) {
        m_pending_save = false;
        m_pending_dialogue = std::vector<std::string>{saveGame() ? "Marte lagret spillet!" : "Spillet kunne ikke lagres."};
    }
    //claude: save game done
    //claude: start menu done

    //claude: dialogue (open the text box asked for by interact)
    if (m_pending_dialogue) {
        std::vector<std::string> lines = std::move(*m_pending_dialogue);
        m_pending_dialogue.reset();
        //claude: starter selection (an ask command: the last page is a JA/NEI question, the answer goes to m_script_answer)
        if (m_pending_question) {
            m_pending_question = false;
            return {SceneAction::Push, std::make_unique<DialogueScene>(lines, [this](bool yes) { m_script_answer = yes; })};
        }
        //claude: starter selection done
        return {SceneAction::Push, std::make_unique<DialogueScene>(lines)};
    }
    //claude: dialogue done
    //claude: naming (a name_pokemon command: open the naming screen for that party member)
    if (m_pending_naming) {
        const std::size_t index = *m_pending_naming;
        m_pending_naming.reset();
        if (index < m_party.size()) return {SceneAction::Push, std::make_unique<NamingScene>(m_party.get(index))};
    }
    //claude: naming done
    //claude: mart (a "mart" command: open the buy screen)
    if (m_pending_mart) {
        m_pending_mart = false;
        m_mart_open = true;
        //claude: medicine (Pokéball + every medicine)
        std::vector<std::string> wares;
        if (m_flags.isSet("has_pokeballs")) wares.push_back(pokeball_item); //claude: Pokéballs only for sale once Jens has given Marte some
        wares.insert(wares.end(), medicineItems().begin(), medicineItems().end());
        return {SceneAction::Push, std::make_unique<MartScene>(m_inventory, std::move(wares))};
        //claude: medicine done
    }
    m_mart_open = false; // updating again: the buy screen has closed
    //claude: mart done
    //claude: credits (a "credits" command: show the end credits)
    if (m_pending_credits) {
        m_pending_credits = false;
        m_credits_open = true;
        return {SceneAction::Push, std::make_unique<CreditsScene>(m_party)};
    }
    m_credits_open = false;
    //claude: credits done
    refreshNpcs(); // flags may have changed (dialogue, script) //claude: npc conditions
    updateHeldDirections(); // every frame, so presses during a step are tracked in order
    if (m_script) updateScript(dt); //claude: scripts
    if (m_fade_phase != FadePhase::None) updateFade(dt); //claude: fade to black
    else if (m_changing_outfit) updateOutfitChange(dt); //claude to toggle outfits //claude: fade to black (added 'else')
    else if (!m_script && !m_player.isMoving()) { //claude to toggle outfits //claude: scripts (no player input while a script runs)
        std::optional<direction> held; //claude: which direction is held this frame, empty if none
        if (!m_held_directions.empty()) held = m_held_directions.back(); // the most recently pressed key wins

        if (!held) { //claude: case 1: no arrow key held
            //claude: no key: reset so the next press starts fresh
            m_turn_timer = 0.f; //claude: reset the hold timer
            m_turned_this_press = false; //claude: the next press hasn't turned yet
            m_locked_door_message_shown = false; //claude: game flags (the next push into a locked door shows the message again)
        } //claude: end of no-key case
        else if (*held != m_player.getFacing()) { //claude: case 2: key for a direction the player isn't facing
            //claude: new direction: only turn, walking needs the key held a bit longer
            m_player.setFacing(*held); //claude: turn the player without moving
            m_turn_timer = 0.f; //claude: start counting the hold from zero
            m_turned_this_press = true; //claude: remember this press began with a turn
        } //claude: end of turn case
        else { //claude: case 3: key for the direction the player is already facing
            //claude: already facing: walk now, or after the delay if this press began with a turn
            m_turn_timer += dt.asSeconds(); //claude: count how long the key has been held
            if (!m_turned_this_press || m_turn_timer >= m_turn_delay) { //claude: walk if no turn this press, or the turn delay has passed
                //claude: running
                // holding Shift (the B button) runs: each step is taken at twice the walking speed
                const bool run_held = sf::Keyboard::isKeyPressed(Key::LShift) || sf::Keyboard::isKeyPressed(Key::RShift);
                setRunning(run_held);
                //claude: running done
                tryMoveActor(m_player, *held); //claude: try to step one tile (collision checked inside)
                if (m_running && !m_player.isMoving()) setRunning(false); //claude: running (blocked: stand in the walk pose)
                m_turned_this_press = false; //claude: keep walking without pausing between tiles
            } //claude: end of walk check
        } //claude: end of facing case
    }
// claude løsning ferdig ----------------------------------------------------------------------

    bool was_moving = m_player.isMoving();
    m_player.update(dt);
    for (auto& npc : m_npcs) {
        npc.actor.update(dt);
    }
    //claude: encounters (was one line: only checkForWrap)
    if (was_moving && !m_player.isMoving()) {
        checkForWrap();
        checkForTrainers(); // after warps/triggers, before wild Pokémon //claude: trainers
        checkForEncounter(); // after warps/triggers, which win
    }
    //claude: encounters done
    else if (!m_player.isMoving()) updateTrainerLooks(dt); //claude: trainers look around
    //claude: running
    // a run ends when the step is over and the next frame won't start another run step
    // (Shift or the direction let go, a turn coming, or a warp/trigger/script/outfit change taking over)
    if (m_running && !m_player.isMoving()) {
        const bool run_held = sf::Keyboard::isKeyPressed(Key::LShift) || sf::Keyboard::isKeyPressed(Key::RShift);
        const bool keeps_going = run_held && !m_script && m_fade_phase == FadePhase::None && !m_changing_outfit
                              && !m_held_directions.empty() && m_held_directions.back() == m_player.getFacing();
        if (!keeps_going) setRunning(false);
    }
    //claude: running done

    updateCamera();
    return {SceneAction::None, nullptr};
};

/*void Overworld::draw(sf::RenderTarget& target) const {
    target.setView(m_camera.getView());
    target.draw(m_tilemap);
    target.draw(m_player);
};*/ // måtte bytte ut med ny

void Overworld::draw(sf::RenderTarget& target) const {
    target.setView(m_camera.getView());

    // y-sorting: an actor's row is its tile row; while walking, the smaller of
    // current and target row (same rule the player used before)
    const float tile_size = static_cast<float>(m_tilemap.getTileSize()); //claude: ledges (for the hop row below)
    auto sortRow = [tile_size](const GridActor& actor) { //claude: ledges (captures the tile size)
        //claude: ledges
        // a hop crosses two rows: use the row the actor is closest to, so the rows it passes
        // are drawn in the right order around it (pixel position stays on the ground during a hop)
        if (actor.isJumping() && tile_size > 0.f) {
            return static_cast<int>(std::round(actor.getPixelPosition().y / tile_size));
        }
        //claude: ledges done
        int row = actor.getPosition().y;
        if (actor.isMoving()) {
            row = std::min(row, actor.getTargetTile().y);
        }
        return row;
    };

    // every actor to draw, sorted by feet position: further south is drawn later
    std::vector<const GridActor*> actors;
    actors.push_back(&m_player);
    for (const auto& npc : m_npcs) {
        actors.push_back(&npc.actor);
    }
    std::stable_sort(actors.begin(), actors.end(), [](const GridActor* a, const GridActor* b) {
        return a->getPixelPosition().y < b->getPixelPosition().y;
    });

    m_tilemap.drawBelow(target);

    // row by row, north to south: the row's actors, then the row's above tiles
    const int mapRows = static_cast<int>(m_tilemap.getHeightInTiles());
    for (int row = 0; row < mapRows; ++row) {
        for (const GridActor* actor : actors) {
            if (sortRow(*actor) == row) {
                target.draw(*actor);
                if (!actor->isJumping()) m_tilemap.drawGrassOverlay(target, actor->getPixelPosition()); //claude: grass overlay
            }
        }
        m_tilemap.drawAboveRows(target, row, row + 1);
    }

    //claude: trainers (the "!" over a trainer who just spotted the player)
    if (!m_emote_actor.empty()) {
        const GridActor* actor = (m_emote_actor == "player") ? &m_player : nullptr;
        for (const auto& npc : m_npcs) {
            if (npc.id == m_emote_actor) actor = &npc.actor;
        }
        if (actor != nullptr) {
            sf::Sprite emote(m_emote_texture);
            emote.setPosition({std::round(actor->getPixelPosition().x), std::round(actor->getPixelPosition().y) - 30.f});
            target.draw(emote);
        }
    }
    //claude: trainers done

    //claude solution for fade to black
    if (m_fade_phase != FadePhase::None) {
        float progress = std::min(m_fade_timer / fade_duration, 1.f);
        float darkness = (m_fade_phase == FadePhase::FadingOut) ? progress : 1.f - progress;

        const sf::View view = m_camera.getView();
        sf::RectangleShape black(view.getSize());
        black.setPosition(view.getCenter() - view.getSize() / 2.f);
        black.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(darkness * 255.f)));
        target.draw(black);
    }
    //claude solution for fade to black done
    //claude: pokemon preview (on the fixed screen view, under any text box pushed on top)
    if (m_preview.isShown()) {
        target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
        m_preview.draw(target);
    }
    //claude: pokemon preview done
}

// the only place actors should start moving from, so collision is never skipped
void Overworld::tryMoveActor(GridActor& actor, direction dir) {
    if (actor.isMoving()) return;

    actor.setFacing(dir);
    sf::Vector2i target = actor.getPosition() + directionToOffset(dir);
    //claude: ledges
    // a ledge that faces the way we're going is hopped over, if the tile behind it is free.
    // from any other side the ledge is just a solid tile, so isBlocked below stops the move
    const std::optional<direction> ledge = m_tilemap.getLedge(target);
    if (ledge && *ledge == dir) {
        const sf::Vector2i landing = target + directionToOffset(dir);
        if (isBlocked(landing)) return;
        if (&actor == &m_player) setRunning(false); // hops are never run (walk sheet, normal speed)
        actor.startJump(dir);
        return;
    }
    //claude: ledges done
    //claude: debug menu (walking through walls: only the map edge stops the player)
    const bool inside_map = target.x >= 0 && target.y >= 0
        && target.x < static_cast<int>(m_tilemap.getWidthInTiles()) && target.y < static_cast<int>(m_tilemap.getHeightInTiles());
    if (m_debug_noclip && &actor == &m_player && inside_map) {
        actor.startMove(dir);
        return;
    }
    //claude: debug menu done
    if (isBlocked(target)) return;

    //claude: game flags (a locked door blocks the player and says why, once per key press)
    if (&actor == &m_player) {
        const Warp* door = m_tilemap.findWarpAt(target);
        if (door != nullptr && !m_flags.check(door->condition)) {
            if (!m_locked_door_message_shown && !door->locked_dialogue.empty()) {
                startDialogue(door->locked_dialogue);
                m_locked_door_message_shown = true;
            }
            return;
        }
    }
    //claude: game flags done

    actor.startMove(dir);
};

bool Overworld::isBlocked(sf::Vector2i tile) const {
    if (m_tilemap.isSolid(tile)) return true;

    for (const auto& npc : m_npcs) {
        if (npc.actor.getPosition() == tile || npc.actor.getTargetTile() == tile) {
            return true;
        }
    }
    return false;
}

void Overworld::updateCamera() {
    float tile_size = static_cast<float>(m_tilemap.getTileSize());

    sf::Vector2f map_size(static_cast<float>(m_tilemap.getWidthInTiles()) * tile_size, 
        static_cast<float>(m_tilemap.getHeightInTiles()) * tile_size);
        
    m_camera.update(m_player.getPixelPosition(), tile_size, map_size);
}

// only starts the fade; the actual warp happens in performWarp once the screen is black //claude: fade to black
void Overworld::checkForWrap() {
    if (m_script) return; //claude: scripts (a script moves the player itself; no triggers or warps meanwhile)

    //claude: game flags (a story trigger on this tile goes before any warp)
    const Trigger* trigger = m_tilemap.findTriggerAt(m_player.getPosition());
    if (trigger != nullptr && m_flags.check(trigger->condition)) {
        //claude: scripts
        if (!trigger->script.empty()) {
            startScript(trigger->script);
            return;
        }
        //claude: scripts done
        const bool shown = !trigger->dialogue.empty() && startDialogue(trigger->dialogue);
        if (trigger->warp_after) {
            if (shown) {
                m_warp_after_dialogue = trigger->warp_after; // done in onResume when the text box closes
            } else {
                m_pending_warp = trigger->warp_after;
                m_fade_phase = FadePhase::FadingOut;
                m_fade_timer = 0.f;
            }
        }
        return;
    }
    //claude: game flags done

    const Warp* found = m_tilemap.findWarpAt(m_player.getPosition());
    if (found == nullptr) return;
    if (!m_flags.check(found->condition)) return; //claude: game flags (locked door)

    //claude solution for fade to black
    m_pending_warp = *found;   // copy: 'found' points into the map we're about to replace
    m_fade_phase = FadePhase::FadingOut;
    m_fade_timer = 0.f;
    //claude solution for fade to black done
}

//claude: trainers
const NpcSpawn* Overworld::findSpawn(const std::string& npc_id) const {
    for (const auto& spawn : m_tilemap.getNpcSpawns()) {
        if (spawn.id == npc_id) return &spawn;
    }
    return nullptr;
}

bool Overworld::canChallenge(const NpcSpawn& spawn) const {
    return !spawn.trainer.empty() && !m_flags.isSet(beatenFlag(spawn.trainer)) && m_party.firstAbleIndex() >= 0;
}

// a step just ended: an unbeaten trainer who looks straight at the player, with nothing in between
// and within its sight, stops the player, walks up and starts a battle
void Overworld::checkForTrainers() {
    if (m_debug_no_trainers) return; //claude: debug menu
    if (m_script || m_fade_phase != FadePhase::None || m_pending_dialogue || m_pending_warp) return; // something else took over this step

    for (const auto& spawn : m_tilemap.getNpcSpawns()) {
        if (spawn.sight <= 0 || !canChallenge(spawn)) continue;
        const GridActor* trainer = findActor(spawn.id);
        if (trainer == nullptr || trainer->isMoving()) continue;

        const sf::Vector2i step = directionToOffset(trainer->getFacing());
        for (int distance = 1; distance <= spawn.sight; ++distance) {
            const sf::Vector2i tile = trainer->getPosition() + step * distance;
            if (tile == m_player.getPosition()) {
                setRunning(false);
                startTrainerScript(spawn.id, spawn.trainer, true);
                return;
            }
            if (isBlocked(tile)) break; // a wall or another NPC blocks the view
        }
    }
}

//claude: trainers look around
// unbeaten trainers turn to a random direction every 1-2.5 s; if that turn puts the player in sight, they are spotted
void Overworld::updateTrainerLooks(sf::Time dt) {
    if (m_debug_no_trainers) return; //claude: debug menu
    if (m_script || m_fade_phase != FadePhase::None || m_pending_dialogue || m_pending_warp) return;

    bool turned = false;
    for (auto& npc : m_npcs) {
        const NpcSpawn* spawn = findSpawn(npc.id);
        if (spawn == nullptr || spawn->sight <= 0 || spawn->stationary || !canChallenge(*spawn) || npc.actor.isMoving()) continue; //claude: stationary trainer (added stationary)

        npc.look_timer -= dt.asSeconds();
        if (npc.look_timer > 0.f) continue;
        npc.look_timer = std::uniform_real_distribution<float>(1.f, 2.5f)(m_random);

        const direction dirs[] = {UP, DOWN, LEFT, RIGHT};
        direction next = dirs[std::uniform_int_distribution<int>(0, 3)(m_random)];
        if (next == npc.actor.getFacing()) next = dirs[std::uniform_int_distribution<int>(0, 3)(m_random)];
        npc.actor.setFacing(next);
        turned = true;
    }
    if (turned) checkForTrainers();
}
//claude: trainers look around done

// the trainer's challenge as a script: ["!", walk up,] say its lines, battle
void Overworld::startTrainerScript(const std::string& npc_id, const std::string& trainer_id, bool spotted) {
    m_trainer_script.clear();
    //claude: music (cut to the battle song the moment the trainer challenges Marte)
    const auto trainer = m_trainers.find(trainer_id);
    m_music_override = trainer != m_trainers.end() ? trainer->second.music : "battle";
    music::playNow(m_music_override);
    //claude: music done
    if (spotted) {
        m_trainer_script.push_back({"emote", {npc_id}});
        m_trainer_script.push_back({"approach", {npc_id, "player"}});
        m_trainer_script.push_back({"face", {"player", npc_id}});
    }
    if (pickDialogue(m_dialogue, npc_id, m_flags) != nullptr) m_trainer_script.push_back({"say", {npc_id}});
    m_trainer_script.push_back({"battle", {trainer_id}});

    m_script = &m_trainer_script;
    m_script_step = 0;
    m_command_started = false;
}
//claude: trainers done

//claude: encounters
// a step just ended: in tall grass, maybe a wild Pokémon jumps out (the battle starts on the next update)
void Overworld::checkForEncounter() {
    if (m_script || m_fade_phase != FadePhase::None || m_pending_dialogue || m_pending_warp) return; // something else took over this step
    if (m_debug_no_wild) return; //claude: debug menu
    if (!m_tilemap.isGrass(m_player.getPosition()) && !m_tilemap.isCave()) return; //claude: cave encounters (caves: every step)
    if (m_party.firstAbleIndex() < 0) return; // nobody who can fight (or no Pokémon yet)

    const auto table = m_encounters.find(m_tilemap.getEncounterTable());
    if (table == m_encounters.end()) return; // no table: grass without wild Pokémon

    m_pending_wild = rollEncounter(table->second, m_random);
}
//claude: encounters done

// the rest of your old checkForWrap moved here; only the marked lines are new
//claude solution for fade to black
void Overworld::performWarp() {
    if (!m_pending_warp) return;
    const Warp warp = *m_pending_warp;
    m_pending_warp.reset();
    //claude solution for fade to black done

    TileMap new_map;
    if (!new_map.loadFromFile(warp.target_map)) {
        std::cerr << "Overworld: warp target failed to load: " << warp.target_map << "\n";
        return; // fade back in on the old map //claude: fade to black (comment only)
    }
    m_tilemap = std::move(new_map);
    m_map_path = warp.target_map; //claude: respawn point
    spawnNpcs();
    if (m_biking && m_tilemap.isIndoor()) setBike(false); //claude: bike (no biking indoors)

    m_player.setTilePosition(warp.target_tile);
    m_player.setFacing(warp.facing);

    m_turn_timer = 0.f;
    m_turned_this_press = false;
    m_step_out_after_fade = warp.step_out; //claude: fade to black

    updateCamera();
    if (!m_script) saveGame(); //claude: save game (autosave on every map change Marte walks into herself, not in the middle of a cutscene)
}

//claude: save game
bool Overworld::saveGame() {
    return writeSaveGame(m_flags, m_party, m_inventory, m_storage, {m_map_path, m_player.getPosition(), m_player.getFacing(), m_wearing_winter, m_respawn}); //claude: pc (saves the PC boxes too)
}

void Overworld::restoreSaved(const SaveLocation& location) {
    m_respawn = location.respawn;
    m_wearing_winter = location.winter;
    refreshPlayerTexture();
}
//claude: save game done

//claude solution for fade to black
void Overworld::updateFade(sf::Time dt) {
    // cap dt so the frame that loaded the map doesn't skip most of the fade-in
    m_fade_timer += std::min(dt.asSeconds(), 1.f / 30.f);
    if (m_fade_timer < fade_duration) return;

    if (m_fade_phase == FadePhase::FadingOut) {
        performWarp();
        m_fade_phase = FadePhase::FadingIn;
        m_fade_timer = 0.f;
        return;
    }

    // fade-in finished
    m_fade_phase = FadePhase::None;
    m_fade_timer = 0.f;
    if (m_step_out_after_fade) {
        m_step_out_after_fade = false;
        tryMoveActor(m_player, m_player.getFacing());
    }
    //claude: whiteout at home (arrived home after losing: Mom talks to Marte straight away and heals the party)
    if (m_mom_after_whiteout) {
        m_mom_after_whiteout = false;
        if (!m_script) startScript("whiteout_home");
    }
    //claude: whiteout at home done
}
//claude solution for fade to black done
//claude: scripts
namespace {
    std::optional<direction> parseDirection(const std::string& text) {
        if (text == "up") return UP;
        if (text == "down") return DOWN;
        if (text == "left") return LEFT;
        if (text == "right") return RIGHT;
        return std::nullopt;
    }

    // the direction of a one-tile offset, or of the longer axis for longer ones
    direction offsetToDirection(sf::Vector2i offset) {
        if (std::abs(offset.x) >= std::abs(offset.y)) return offset.x < 0 ? LEFT : RIGHT;
        return offset.y < 0 ? UP : DOWN;
    }

    int toInt(const std::string& text) {
        try { return std::stoi(text); } catch (...) { return 0; }
    }

    float toFloat(const std::string& text) {
        try { return std::stof(text); } catch (...) { return 1.f; }
    }
}

void Overworld::startScript(const std::string& id) {
    const auto found = m_scripts.find(id);
    if (found == m_scripts.end()) {
        std::cerr << "Overworld: no script '" << id << "' in data/scripts.txt\n";
        return;
    }

    m_script = &found->second;
    m_script_step = 0;
    m_command_started = false;
}

void Overworld::endScript() {
    m_script = nullptr;
    m_script_step = 0;
    m_command_started = false;
    m_walk_path.clear();
    m_walker_id.clear();
    m_face_after_walk.clear();
    m_follower_id.clear();
    m_leader_id.clear();
    m_preview.hide(); //claude: pokemon preview (a picture never outlives its script)
    m_music_override.clear(); //claude: music (a script's song never outlives its script)

    // the next key press starts fresh
    m_turn_timer = 0.f;
    m_turned_this_press = false;
}

void Overworld::updateScript(sf::Time dt) {
    // instant commands run in the same frame; stop at the first one that has to wait
    while (m_script && m_script_step < m_script->size()) {
        const ScriptCommand& command = (*m_script)[m_script_step];

        if (!m_command_started) {
            m_command_started = true;
            startCommand(command);
        }
        if (!isCommandDone(command, dt)) break;

        m_command_started = false;
        m_script_step++;

        //claude: starter selection (an ask command picked the script to go on with)
        if (!m_branch_script.empty()) {
            const std::string next = std::exchange(m_branch_script, "");
            if (m_scripts.count(next)) {
                startScript(next);
            } else {
                std::cerr << "script: no script '" << next << "' to go on with, stopping\n";
                endScript();
            }
        }
        //claude: starter selection done
    }

    updateScriptWalk();
    updateFollower();

    if (m_script && m_script_step >= m_script->size()) endScript();
}

GridActor* Overworld::findActor(const std::string& id) {
    if (id == "player") return &m_player;
    for (auto& npc : m_npcs) {
        if (npc.id == id) return &npc.actor;
    }
    return nullptr;
}

void Overworld::startCommand(const ScriptCommand& command) {
    const std::string& verb = command.verb;
    const std::vector<std::string>& args = command.args;

    // every command needs a certain number of words after it
    auto needs = [&](std::size_t count) {
        if (args.size() >= count) return true;
        std::cerr << "script: '" << verb << "' needs " << count << " arguments, skipping\n";
        return false;
    };
    auto actorOrWarn = [&](const std::string& id) {
        GridActor* actor = findActor(id);
        if (actor == nullptr) std::cerr << "script: no actor '" << id << "' on this map, skipping " << verb << "\n";
        return actor;
    };

    if (verb == "say") {
        if (!needs(1)) return;
        if (!startDialogue(args[0])) std::cerr << "script: no dialogue '" << args[0] << "' to say\n";
    }
    else if (verb == "set") {
        if (needs(1)) m_flags.set(args[0]);
    }
    else if (verb == "clear") {
        if (needs(1)) m_flags.clear(args[0]);
    }
    else if (verb == "wait") {
        if (needs(1)) m_wait_timer = toFloat(args[0]);
    }
    else if (verb == "face") {
        // face <actor> <direction or other actor>
        if (!needs(2)) return;
        GridActor* actor = actorOrWarn(args[0]);
        if (actor == nullptr) return;

        if (auto dir = parseDirection(args[1])) {
            actor->setFacing(*dir);
        } else if (GridActor* other = actorOrWarn(args[1])) {
            actor->setFacing(offsetToDirection(other->getPosition() - actor->getPosition()));
        }
    }
    else if (verb == "spawn") {
        // spawn <id> <sprite> <x> <y> <facing>: a temporary NPC, gone when the map changes
        if (!needs(5)) return;
        auto it = m_npc_textures.find(args[1]);
        if (it == m_npc_textures.end()) {
            sf::Texture texture;
            if (!texture.loadFromFile(args[1])) {
                std::cerr << "script: failed to load sprite " << args[1] << "\n";
                return;
            }
            it = m_npc_textures.emplace(args[1], std::move(texture)).first;
        }
        const sf::Vector2i tile{toInt(args[2]), toInt(args[3])};
        m_npcs.push_back(Npc{args[0], GridActor(tile, parseDirection(args[4]).value_or(DOWN), m_tilemap.getTileSize(), it->second)});
    }
    else if (verb == "despawn") {
        if (!needs(1)) return;
        std::erase_if(m_npcs, [&](const Npc& npc) { return npc.id == args[0]; });
    }
    else if (verb == "place") {
        // place <actor> <x> <y> [facing]: teleport
        if (!needs(3)) return;
        GridActor* actor = actorOrWarn(args[0]);
        if (actor == nullptr) return;
        actor->setTilePosition({toInt(args[1]), toInt(args[2])});
        if (args.size() >= 4) {
            if (auto dir = parseDirection(args[3])) actor->setFacing(*dir);
        }
    }
    else if (verb == "speed") {
        // speed <actor> <factor>: 1 = normal, 2 = running
        if (!needs(2)) return;
        if (GridActor* actor = actorOrWarn(args[0])) actor->setSpeedFactor(toFloat(args[1]));
    }
    else if (verb == "follow") {
        // follow <follower> <leader>: from now on the follower steps into every tile the leader leaves
        if (!needs(2)) return;
        m_follower_id = args[0];
        m_leader_id = args[1];
    }
    else if (verb == "unfollow") {
        m_follower_id.clear();
        m_leader_id.clear();
    }
    else if (verb == "walk") {
        // walk <actor> <direction> <tiles>: straight line, no collision check
        if (!needs(3)) return;
        auto dir = parseDirection(args[1]);
        if (!dir) {
            std::cerr << "script: unknown direction '" << args[1] << "'\n";
            return;
        }
        m_walker_id = args[0];
        m_walk_path.assign(static_cast<std::size_t>(std::max(0, toInt(args[2]))), *dir);
    }
    else if (verb == "walk_to") {
        // walk_to <actor> <x> <y>: finds a way around walls, NPCs and doors
        if (!needs(3)) return;
        GridActor* actor = actorOrWarn(args[0]);
        if (actor == nullptr) return;
        const sf::Vector2i goal{toInt(args[1]), toInt(args[2])};
        const std::vector<direction> path = findPath(*actor, [goal](sf::Vector2i tile) { return tile == goal; });
        m_walker_id = args[0];
        m_walk_path.assign(path.begin(), path.end());
    }
    else if (verb == "approach") {
        // approach <actor> <target>: walks up next to the target and faces it
        if (!needs(2)) return;
        GridActor* actor = actorOrWarn(args[0]);
        GridActor* target = actorOrWarn(args[1]);
        if (actor == nullptr || target == nullptr) return;
        const sf::Vector2i target_tile = target->getPosition();
        const std::vector<direction> path = findPath(*actor, [target_tile](sf::Vector2i tile) {
            const sf::Vector2i gap = tile - target_tile;
            return std::abs(gap.x) + std::abs(gap.y) == 1;
        });
        m_walker_id = args[0];
        m_walk_path.assign(path.begin(), path.end());
        m_face_after_walk = args[1];
    }
    else if (verb == "warp") {
        // warp <map> <x> <y> <facing>: fade out, load the map, fade in
        if (!needs(4)) return;
        Warp warp;
        warp.target_map = args[0];
        warp.target_tile = {toInt(args[1]), toInt(args[2])};
        warp.facing = parseDirection(args[3]).value_or(DOWN);
        m_pending_warp = warp;
        m_fade_phase = FadePhase::FadingOut;
        m_fade_timer = 0.f;
    }
    //claude: give pokemon
    else if (verb == "give_pokemon") {
        // give_pokemon <species> <level>: adds a new Pokémon to the party and says so
        if (!needs(2)) return;
        std::optional<Pokemon> pokemon = makePokemon(args[0], toInt(args[1]));
        if (!pokemon) return;

        if (m_party.add(*pokemon)) {
            m_pending_dialogue = std::vector<std::string>{"Marte fikk " + pokemon->getName() + "!"};
            music::jingle("obtained_pokemon"); //claude: music
        } else {
            m_pending_dialogue = std::vector<std::string>{"Det er ikke plass til flere Pokémon!"};
        }
    }
    //claude: give pokemon done
    //claude: inventory
    else if (verb == "give_item") {
        // give_item <item> <count>: puts items in Marte's inventory, without any text (the script's dialogue says it)
        if (!needs(2)) return;
        m_inventory.add(args[0], toInt(args[1]));
        music::jingle("obtained_item"); //claude: music
    }
    //claude: inventory done
    //claude: pokemon preview
    else if (verb == "show_pokemon") {
        // show_pokemon <species>: its picture in a box above the text box, until hide_pokemon or the script ends
        if (needs(1)) m_preview.show(args[0]);
    }
    else if (verb == "hide_pokemon") {
        m_preview.hide();
    }
    else if (verb == "name_pokemon") {
        // name_pokemon: the naming screen for the newest party member (the one give_pokemon just added)
        if (m_party.isEmpty()) {
            std::cerr << "script: name_pokemon with an empty party, skipping\n";
            return;
        }
        m_pending_naming = m_party.size() - 1;
    }
    //claude: pokemon preview done
    //claude: heal
    else if (verb == "heal") {
        // heal: the whole party gets full HP and PP, and status is cleared
        m_party.healAll();
        music::jingle("healed"); //claude: music
    }
    //claude: heal done
    //claude: music
    else if (verb == "music") {
        // music <song>: play this song instead of the map's until the script ends ("-" = the map's song again)
        if (needs(1)) m_music_override = args[0] == "-" ? "" : args[0];
    }
    else if (verb == "jingle") {
        // jingle <song>: pause the music, play this once, then the music goes on
        if (needs(1)) music::jingle(args[0]);
    }
    //claude: music done
    //claude: respawn point
    else if (verb == "set_respawn") {
        // set_respawn: losing a battle from now on brings Marte back here (where she stands, facing the way she faces)
        Warp here;
        here.target_map = m_map_path;
        here.target_tile = m_player.getPosition();
        here.facing = m_player.getFacing();
        m_respawn = here;
    }
    //claude: mart
    else if (verb == "mart") {
        m_pending_mart = true;
    }
    //claude: credits
    else if (verb == "credits") {
        m_pending_credits = true;
    }
    //claude: credits done
    //claude: mart done
    else if (verb == "clear_respawn") {
        m_respawn.reset();
    }
    //claude: respawn point done
    //claude: starter selection
    else if (verb == "ask") {
        // ask <dialogue_id> <yes_script> <no_script>: the dialogue's last page is a JA/NEI question,
        // then the script goes on with the yes or no script ("-" = just go on with the next command)
        if (!needs(3)) return;
        m_script_answer.reset();
        if (startDialogue(args[0])) {
            m_pending_question = true;
        } else {
            std::cerr << "script: no dialogue '" << args[0] << "' to ask, counting it as NEI\n";
            m_script_answer = false;
        }
    }
    //claude: starter selection done
    //claude: trainers
    else if (verb == "emote") {
        // emote <actor>: a "!" over the actor's head for a moment
        if (!needs(1)) return;
        m_emote_actor = args[0];
        m_emote_timer = 0.6f;
    }
    else if (verb == "battle") {
        // battle <trainer_id>: a battle against that trainer's team from data/trainers.txt.
        // Won: the flag beat_<trainer_id> is set and the script goes on. Lost: the party is healed,
        // Marte is sent home and the script stops.
        if (!needs(1)) return;
        m_battle_won.reset();
        m_battle_skipped = true; // until the battle really starts

        const auto found = m_trainers.find(args[0]);
        if (found == m_trainers.end()) {
            std::cerr << "script: no trainer '" << args[0] << "' in data/trainers.txt\n";
            return;
        }
        std::vector<Pokemon> team;
        for (const TrainerPokemon& member : found->second.team) {
            if (std::optional<Pokemon> pokemon = makePokemon(member.species, member.level)) team.push_back(*pokemon);
        }
        const int lead = m_party.firstAbleIndex();
        if (team.empty() || lead < 0) {
            std::cerr << "script: trainer '" << args[0] << "' has no team, or the player has no Pokémon that can fight\n";
            return;
        }

        m_battle_skipped = false;
        m_pending_battle = std::make_unique<BattleScene>(m_party, static_cast<std::size_t>(lead), std::move(team),
            found->second.name, [this](bool won) { m_battle_won = won; });
        if (auto* battle = dynamic_cast<BattleScene*>(m_pending_battle.get())) battle->setMusic(found->second.music); //claude: music
    }
    //claude: trainers done
    //claude: wild battle command
    else if (verb == "wild_battle") {
        // wild_battle <species> <level>: a battle against one wild Pokémon (e.g. Snorlax).
        // Won: the script goes on. Lost: like "battle", the party is healed and Marte is sent home.
        if (!needs(2)) return;
        m_battle_won.reset();
        m_battle_skipped = true; // until the battle really starts

        std::optional<Pokemon> wild = makePokemon(args[0], toInt(args[1]));
        const int lead = m_party.firstAbleIndex();
        if (!wild || lead < 0) {
            std::cerr << "script: no wild '" << args[0] << "', or the player has no Pokémon that can fight\n";
            return;
        }

        m_battle_skipped = false;
        m_pending_battle = std::make_unique<BattleScene>(m_party, static_cast<std::size_t>(lead),
            std::vector<Pokemon>{*wild}, "", [this](bool won) { m_battle_won = won; });
        //claude: run from script battles
        m_battle_fled = false;
        if (auto* battle = dynamic_cast<BattleScene*>(m_pending_battle.get())) battle->setOnRun([this] { m_battle_fled = true; });
        //claude: run from script battles done
        //claude: snorlax caught (sets caught_<species, lowercase>, so later dialogue can tell a catch from a win)
        std::string caught_flag = "caught_" + args[0];
        for (char& c : caught_flag) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (auto* battle = dynamic_cast<BattleScene*>(m_pending_battle.get()))
            battle->setOnCaught([this, caught_flag] { m_flags.set(caught_flag); });
        //claude: snorlax caught done
        //claude: catch bonus (optional 3rd argument: every Pokéball counts this many times, e.g. "wild_battle Snorlax 10 3")
        if (args.size() >= 3)
            if (auto* battle = dynamic_cast<BattleScene*>(m_pending_battle.get())) battle->setCatchBonus(std::stod(args[2]));
        //claude: catch bonus done
    }
    //claude: wild battle command done
    else {
        std::cerr << "script: unknown command '" << verb << "', skipping\n";
    }
}

bool Overworld::isCommandDone(const ScriptCommand& command, sf::Time dt) {
    const std::string& verb = command.verb;

    if (verb == "say" || verb == "give_pokemon") { //claude: give pokemon (waits for its text box like say)
        // the dialogue scene was pushed and has closed again (Overworld only updates while it's on top)
        return !m_pending_dialogue;
    }
    if (verb == "credits") return !m_pending_credits && !m_credits_open; //claude: credits
    if (verb == "mart") return !m_pending_mart && !m_mart_open; //claude: mart (pushed, and closed again once Overworld updates)
    if (verb == "name_pokemon") return !m_pending_naming; //claude: naming (pushed, and closed again once Overworld updates)
    //claude: starter selection
    if (verb == "ask") {
        if (m_pending_dialogue || !m_script_answer) return false; // the question is still open
        const std::string& branch = *m_script_answer ? command.args[1] : command.args[2];
        if (branch != "-") m_branch_script = branch; // switched to in updateScript
        m_script_answer.reset();
        return true;
    }
    //claude: starter selection done
    if (verb == "wait") {
        m_wait_timer -= dt.asSeconds();
        return m_wait_timer <= 0.f;
    }
    if (verb == "walk" || verb == "walk_to" || verb == "approach") {
        if (!m_walk_path.empty()) return false;
        GridActor* walker = findActor(m_walker_id);
        if (walker != nullptr && walker->isMoving()) return false;
        GridActor* follower = findActor(m_follower_id);
        if (follower != nullptr && follower->isMoving()) return false;

        if (!m_face_after_walk.empty()) {
            GridActor* target = findActor(m_face_after_walk);
            if (walker != nullptr && target != nullptr) {
                walker->setFacing(offsetToDirection(target->getPosition() - walker->getPosition()));
            }
            m_face_after_walk.clear();
        }
        m_walker_id.clear();
        return true;
    }
    if (verb == "warp") {
        // continue once the new map is loaded, so the next commands run while it fades in
        return m_fade_phase != FadePhase::FadingOut;
    }
    //claude: trainers
    if (verb == "emote") {
        m_emote_timer -= dt.asSeconds();
        if (m_emote_timer > 0.f) return false;
        m_emote_actor.clear();
        return true;
    }
    if (verb == "battle" || verb == "wild_battle") { //claude: wild battle command (waits the same way)
        if (m_battle_skipped) {
            m_battle_skipped = false;
            return true;
        }
        //claude: run from script battles
        // ran away (e.g. from Snorlax): no win, no loss, the script just stops here, so nothing after it happens
        if (!m_pending_battle && m_battle_fled) {
            m_battle_fled = false;
            m_script_step = m_script->size() - 1;
            return true;
        }
        //claude: run from script battles done
        if (m_pending_battle || !m_battle_won) return false; // not started yet, or still going

        const bool won = *m_battle_won;
        m_battle_won.reset();
        if (won) {
            if (verb == "battle") m_flags.set(beatenFlag(command.args[0])); //claude: wild battle command (no flag for wild ones)
            return true;
        }

        whiteOut(); //claude: wild whiteout (moved into whiteOut, shared with wild battles)
        m_script_step = m_script->size() - 1; // this is the last command: the script stops here
        return true;
    }
    //claude: trainers done
    return true; // everything else is instant
}

//claude: wild whiteout
// a battle was lost: like Fire Red, the party is healed and Marte goes home (to mom) once the text closes
void Overworld::whiteOut() {
    m_party.healAll(); // healed already, so an autosave on the way home never keeps a fainted party
    //claude: whiteout at home (always home, never the Pokémon Center: Mom talks and heals once the fade-in ends)
    m_respawn.reset();
    m_mom_after_whiteout = true;
    //claude: whiteout at home done
    m_pending_dialogue = std::vector<std::string>{
        "Marte har ingen Pokémon som kan kjempe!",
        "Marte skyndte seg hjem..."};
    Warp home;
    home.target_map = "maps/player_house_1f.tmx";
    home.target_tile = {8, 5};
    home.facing = UP;
    m_warp_after_dialogue = home; // done in onResume
}
//claude: wild whiteout done

void Overworld::updateScriptWalk() {
    if (m_walk_path.empty()) return;

    GridActor* walker = findActor(m_walker_id);
    if (walker == nullptr) {
        m_walk_path.clear();
        return;
    }
    if (walker->isMoving()) return;

    const direction dir = m_walk_path.front();
    m_walk_path.pop_front();
    walker->setFacing(dir);
    walker->startMove(dir);
}

void Overworld::updateFollower() {
    if (m_follower_id.empty()) return;

    GridActor* follower = findActor(m_follower_id);
    GridActor* leader = findActor(m_leader_id);
    if (follower == nullptr || leader == nullptr) return;
    if (!leader->isMoving() || follower->isMoving()) return;

    // while the leader steps, getPosition() is still the tile it is leaving
    const sf::Vector2i gap = leader->getPosition() - follower->getPosition();
    if (std::abs(gap.x) + std::abs(gap.y) != 1) return;

    const direction dir = offsetToDirection(gap);
    follower->setFacing(dir);
    follower->startMove(dir);
}

// breadth-first search over the map: the shortest way to a tile where is_goal is true.
// Walls, NPCs and warp tiles (unless the warp is the goal) are avoided, and so is the player,
// unless the player is the one walking or is following.
std::vector<direction> Overworld::findPath(const GridActor& mover, const std::function<bool(sf::Vector2i)>& is_goal) const {
    const int width = static_cast<int>(m_tilemap.getWidthInTiles());
    const int height = static_cast<int>(m_tilemap.getHeightInTiles());
    const sf::Vector2i start = mover.getPosition();
    const bool avoid_player = (&mover != &m_player) && (m_follower_id != "player");

    auto index = [width](sf::Vector2i tile) { return static_cast<std::size_t>(tile.y * width + tile.x); };
    auto passable = [&](sf::Vector2i tile) {
        if (isBlocked(tile)) return false; // walls, NPCs, out of bounds
        if (avoid_player && tile == m_player.getPosition()) return false;
        if (m_tilemap.findWarpAt(tile) != nullptr && !is_goal(tile)) return false;
        return true;
    };

    std::vector<int> came_from(static_cast<std::size_t>(width * height), -1); // direction taken into each tile, -1 = unvisited
    std::deque<sf::Vector2i> queue{start};
    came_from[index(start)] = 4; // start marker
    static constexpr direction all_directions[4] = {UP, DOWN, LEFT, RIGHT};

    while (!queue.empty()) {
        const sf::Vector2i tile = queue.front();
        queue.pop_front();

        if (is_goal(tile)) {
            // walk back to the start to read off the path
            std::vector<direction> path;
            sf::Vector2i at = tile;
            while (at != start) {
                const direction dir = static_cast<direction>(came_from[index(at)]);
                path.push_back(dir);
                at -= directionToOffset(dir);
            }
            std::reverse(path.begin(), path.end());
            return path;
        }

        for (direction dir : all_directions) {
            const sf::Vector2i next = tile + directionToOffset(dir);
            if (next.x < 0 || next.y < 0 || next.x >= width || next.y >= height) continue;
            if (came_from[index(next)] != -1 || !passable(next)) continue;
            came_from[index(next)] = static_cast<int>(dir);
            queue.push_back(next);
        }
    }

    std::cerr << "script: no path found\n";
    return {};
}
//claude: scripts done

//claude: debug menu
namespace {
    struct DebugStep {
        std::string label;
        int flags;                  // how many of debug_story_flags are set (in story order)
        int level;
        std::string map;
        sf::Vector2i tile;
        direction facing;
    };

    const std::vector<std::string> debug_story_flags = {
        "met_professor", "talked_to_professor", "has_starter", "took_ball_2", "route_1_helper_talked",
        "met_jens", "has_pokeflute", "has_pokeballs", "snorlax_gone", "has_gym_key"};

    const std::vector<DebugStep> debug_steps = {
        {"1 Pallet, med starter (nv. 6)",     5,  6, "maps/pallet_town.tmx",   {12, 10}, DOWN},
        {"2 Venstre by 1, til Jens (nv. 10)", 5, 10, "maps/venstre_by_1.tmx",  {70, 6},  LEFT},
        {"3 By 1 med fløyta (nv. 12)",        8, 12, "maps/by_1.tmx",          {22, 38}, UP},
        {"4 Route 2, Snorlax borte (nv. 14)", 9, 14, "maps/route_2.tmx",       {7, 78},  UP},
        {"5 By 2 (nv. 16)",                   9, 16, "maps/by_2.tmx",          {20, 38}, UP},
        {"6 Gruve (nv. 18)",                  9, 18, "maps/gruve.tmx",         {3, 3},   DOWN},
        {"7 Route 4 (nv. 25)",                9, 25, "maps/route_4.tmx",       {94, 7},  LEFT},
        {"8 Gullskogen (nv. 30)",             9, 30, "maps/gullskogen.tmx",    {42, 45}, UP},
        {"9 Gymmen i By 2 (nv. 36)",         10, 36, "maps/gym_by_2.tmx",      {6, 13},  UP},
    };

    struct DebugPlace { std::string label; std::string map; sf::Vector2i tile; direction facing; };
    const std::vector<DebugPlace> debug_places = {
        {"Pallet town", "maps/pallet_town.tmx", {12, 10}, DOWN},
        {"Lab", "maps/lab.tmx", {6, 11}, UP},
        {"Route 1", "maps/route_1.tmx", {12, 38}, UP},
        {"By 1", "maps/by_1.tmx", {22, 38}, UP},
        {"Venstre by 1", "maps/venstre_by_1.tmx", {70, 6}, LEFT},
        {"Huset til Jens", "maps/bill_house.tmx", {7, 8}, UP},
        {"Route 2", "maps/route_2.tmx", {7, 78}, UP},
        {"Skogen", "maps/skogen.tmx", {28, 61}, UP},
        {"By 2", "maps/by_2.tmx", {20, 38}, UP},
        {"Route 3", "maps/route_3.tmx", {68, 1}, DOWN},
        {"Inngang gruve", "maps/inngang_gruve.tmx", {8, 18}, UP},
        {"Gruve", "maps/gruve.tmx", {3, 3}, DOWN},
        {"Utgang gruve", "maps/utgang_gruve.tmx", {1, 8}, RIGHT},
        {"Route 4", "maps/route_4.tmx", {94, 7}, LEFT},
        {"Gullskogen", "maps/gullskogen.tmx", {42, 45}, UP},
        {"Gymmen i By 2", "maps/gym_by_2.tmx", {6, 13}, UP},
    };

    std::string onOff(bool on) { return on ? "PÅ" : "AV"; }
}

std::unique_ptr<IScene> Overworld::makeDebugMenu(int menu) {
    std::vector<std::string> options;
    std::string title;
    if (menu == 1) {
        title = "HOPP TIL HISTORIESTEG";
        for (const DebugStep& step : debug_steps) options.push_back(step.label);
    } else if (menu == 2) {
        title = "REIS TIL KART";
        for (const DebugPlace& place : debug_places) options.push_back(place.label);
    } else {
        title = "DEBUG (M + 1)"; //claude: debug menu (M + 1 works everywhere)
        options = {
            "Hopp til historiesteg...",
            "Reis til kart...",
            "Alle Pokémon +5 nivåer",
            "Baller, Potions, penger, sykkel",
            "Helbred alle",
            "Ville Pokémon: " + onOff(!m_debug_no_wild),
            "Trenere: " + onOff(!m_debug_no_trainers),
            "Gå gjennom vegger: " + onOff(m_debug_noclip),
            "Slå alle trenere på kartet",
            "Vis rulleteksten",
            "Testkamp",
            "Spill introen",
            "Åpne PC", //claude: pc
        };
    }
    return std::make_unique<DebugMenuScene>(title, options, [this, menu](int index) { m_debug_pick = std::make_pair(menu, index); });
}

void Overworld::applyDebugPick(int menu, int index) {
    if (menu == 1) {
        const DebugStep& step = debug_steps.at(static_cast<std::size_t>(index));
        for (int i = 0; i < step.flags; i++) m_flags.set(debug_story_flags[static_cast<std::size_t>(i)]);
        if (m_inventory.count(pokeball_item) < 10) m_inventory.add(pokeball_item, 10);
        debugRaiseParty(step.level);
        m_party.healAll();
        debugWarp(step.map, step.tile, step.facing);
        return;
    }
    if (menu == 2) {
        const DebugPlace& place = debug_places.at(static_cast<std::size_t>(index));
        debugWarp(place.map, place.tile, place.facing);
        return;
    }
    switch (index) {
        case 0: m_debug_menu_to_open = 1; break;
        case 1: m_debug_menu_to_open = 2; break;
        case 2: {
            int lowest = 100;
            for (std::size_t i = 0; i < m_party.size(); i++) lowest = std::min(lowest, m_party.get(i).getLevel());
            debugRaiseParty(m_party.isEmpty() ? 5 : std::min(lowest + 5, 100));
            break;
        }
        case 3:
            m_inventory.add(pokeball_item, 99);
            m_inventory.add(potion_item, 20);
            m_inventory.addMoney(10000);
            m_flags.set("has_bike");
            break;
        case 4: m_party.healAll(); break;
        case 5: m_debug_no_wild = !m_debug_no_wild; m_debug_menu_to_open = 0; break;
        case 6: m_debug_no_trainers = !m_debug_no_trainers; m_debug_menu_to_open = 0; break;
        case 7: m_debug_noclip = !m_debug_noclip; m_debug_menu_to_open = 0; break;
        case 8:
            for (const auto& spawn : m_tilemap.getNpcSpawns()) {
                if (!spawn.trainer.empty()) m_flags.set(beatenFlag(spawn.trainer));
            }
            break;
        case 9: m_pending_credits = true; break;
        case 10: m_debug_test_battle = true; break;
        case 11: m_debug_play_intro = true; break;
        case 12: m_open_pc = true; break; //claude: pc
        default: break;
    }
}

void Overworld::debugRaiseParty(int level) {
    if (m_party.isEmpty()) {
        if (std::optional<Pokemon> starter = makePokemon("Charmander", level)) m_party.add(*starter);
        m_flags.set("has_starter");
    }
    for (std::size_t i = 0; i < m_party.size(); i++) {
        Pokemon& member = m_party.get(i);
        if (member.getLevel() >= level) continue;
        std::optional<Pokemon> remade = makePokemon(member.getSpecies(), level);
        if (!remade) continue;
        if (member.getName() != member.getSpecies()) remade->setNickname(member.getName());
        member = *remade;
    }
}

void Overworld::debugWarp(const std::string& map, sf::Vector2i tile, direction facing) {
    Warp warp;
    warp.target_map = map;
    warp.target_tile = tile;
    warp.facing = facing;
    m_pending_warp = warp;
    m_fade_phase = FadePhase::FadingOut;
    m_fade_timer = 0.f;
}
//claude: debug menu done
