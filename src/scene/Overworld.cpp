#include "scene/Overworld.h"
#include "scene/IntroScene.h" //claude: intro
#include "scene/DialogueScene.h" //claude: dialogue
#include "battlescene/BattleScene.h" //claude: battle scene
#include <utility>
#include <iostream>
#include <optional> //claude: for std::optional, used to hold 'no direction pressed'
#include <cstdlib> //claude: scripts (std::abs)
//claude solution for fade to black
#include <algorithm>
#include <cstdint>
//claude solution for fade to black done

Overworld::Overworld(GameFlags& flags, Party& party, const std::string& filepath, sf::Vector2i start_tile, direction start_facing) : //claude: intro (added start tile and facing), game flags (added flags), party (added party)
    m_flags{flags}, //claude: game flags
    m_party{party}, //claude: party
    m_player_texture{"assets/sprites/players/marte/walk.png"}, //claude to toggle outfits
    m_player_winter_texture{"assets/sprites/players/marte/walk_winter.png"}, //claude to toggle outfits
    m_player_run_texture{"assets/sprites/players/marte/run.png"}, //claude: running
    m_player_run_winter_texture{"assets/sprites/players/marte/run_winter.png"}, //claude: running
    m_player{start_tile, start_facing, 16, m_player_texture} //claude: intro (uses the start tile and facing)
{
    m_tilemap.loadFromFile(filepath);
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

    // A button: spacebar, with Enter and Space as extras  
    if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter) {
        interact();
    }
}

// spins the player in place and swaps the outfit halfway through //claude to toggle outfits
//claude: running
void Overworld::setRunning(bool running) {
    m_running = running;
    m_player.setSpeedFactor(running ? 2.f : 1.f);
    refreshPlayerTexture();
}

void Overworld::refreshPlayerTexture() {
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
    const sf::Vector2i facing_tile = m_player.getPosition() + directionToOffset(m_player.getFacing());

    for (auto& npc: m_npcs) {
        if (npc.actor.getPosition() == facing_tile) {
            npc.actor.setFacing(oppositeDirection(m_player.getFacing()));
            //claude: npc dialogue (this NPC's lines, or a placeholder if it has none)
            if (!startDialogue(npc.id)) { //claude: game flags (picks the version that fits the flags)
                m_pending_dialogue = std::vector<std::string>{"Hei! Jeg er " + npc.id + "."};
            }
            //claude: npc dialogue done
            return;
        }
    }
};

//claude: game flags
bool Overworld::startDialogue(const std::string& id) {
    const DialogueVariant* variant = pickDialogue(m_dialogue, id, m_flags);
    if (variant == nullptr) return false;

    for (const auto& change : variant->changes) {
        if (change.value) m_flags.set(change.flag);
        else m_flags.clear(change.flag);
    }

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
    //claude: intro
    // debug: holding 1, 2 and 3 together plays the intro
    using Key = sf::Keyboard::Key;
    if (sf::Keyboard::isKeyPressed(Key::Num1) && sf::Keyboard::isKeyPressed(Key::Num2) && sf::Keyboard::isKeyPressed(Key::Num3)) {
        return {SceneAction::Replace, std::make_unique<IntroScene>(m_flags, m_party)}; //claude: game flags (passes the flags on), party (passes the party on)
    }
    //claude: intro done

    //claude: battle scene
    // debug: holding 4, 5 and 6 together starts a test battle (once per press, not again while still held)
    const bool battle_keys = sf::Keyboard::isKeyPressed(Key::Num4) && sf::Keyboard::isKeyPressed(Key::Num5) && sf::Keyboard::isKeyPressed(Key::Num6);
    const bool start_battle = battle_keys && !m_battle_keys_down && !m_script && m_fade_phase == FadePhase::None && !m_player.isMoving();
    m_battle_keys_down = battle_keys;
    if (start_battle) {
        std::unique_ptr<BattleScene> battle = makeTestBattle(m_party); //claude: party
        if (battle) return {SceneAction::Push, std::move(battle)}; //claude: party (nullptr: nobody can fight)
    }
    //claude: battle scene done

    //claude: encounters (a wild Pokémon jumped out of the grass on the last step)
    if (m_pending_wild) {
        Pokemon wild = std::move(*m_pending_wild);
        m_pending_wild.reset();
        const int lead = m_party.firstAbleIndex();
        if (lead >= 0) {
            setRunning(false);
            return {SceneAction::Push, std::make_unique<BattleScene>(m_party, static_cast<std::size_t>(lead), wild)};
        }
    }
    //claude: encounters done

    //claude: dialogue (open the text box asked for by interact)
    if (m_pending_dialogue) {
        std::vector<std::string> lines = std::move(*m_pending_dialogue);
        m_pending_dialogue.reset();
        return {SceneAction::Push, std::make_unique<DialogueScene>(lines)};
    }
    //claude: dialogue done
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
        checkForEncounter(); // after warps/triggers, which win
    }
    //claude: encounters done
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
    auto sortRow = [](const GridActor& actor) {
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
            }
        }
        m_tilemap.drawAboveRows(target, row, row + 1);
    }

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

//claude: encounters
// a step just ended: in tall grass, maybe a wild Pokémon jumps out (the battle starts on the next update)
void Overworld::checkForEncounter() {
    if (m_script || m_fade_phase != FadePhase::None || m_pending_dialogue || m_pending_warp) return; // something else took over this step
    if (!m_tilemap.isGrass(m_player.getPosition())) return;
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
    spawnNpcs();

    m_player.setTilePosition(warp.target_tile);
    m_player.setFacing(warp.facing);

    m_turn_timer = 0.f;
    m_turned_this_press = false;
    m_step_out_after_fade = warp.step_out; //claude: fade to black

    updateCamera();
}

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
    else {
        std::cerr << "script: unknown command '" << verb << "', skipping\n";
    }
}

bool Overworld::isCommandDone(const ScriptCommand& command, sf::Time dt) {
    const std::string& verb = command.verb;

    if (verb == "say") {
        // the dialogue scene was pushed and has closed again (Overworld only updates while it's on top)
        return !m_pending_dialogue;
    }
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
    return true; // everything else is instant
}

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
