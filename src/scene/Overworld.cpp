#include "scene/Overworld.h"
#include <utility>
#include <iostream>
#include <optional> //claude: for std::optional, used to hold 'no direction pressed'
//claude solution for fade to black
#include <algorithm>
#include <cstdint>
//claude solution for fade to black done

Overworld::Overworld(const std::string& filepath) :
    m_player_texture{"assets/sprites/players/marte/walk.png"}, //claude to toggle outfits
    m_player_winter_texture{"assets/sprites/players/marte/walk_winter.png"}, //claude to toggle outfits
    m_player{sf::Vector2i(12, 10), DOWN, 16, m_player_texture}
{
    m_tilemap.loadFromFile(filepath);
    updateCamera();
}

void Overworld::handleEvent(const sf::Event& event) { //claude to toggle outfits
    const auto* key = event.getIf<sf::Event::KeyPressed>(); //claude to toggle outfits
    if (!key || key->code != sf::Keyboard::Key::Tab) return; //claude to toggle outfits
    if (m_player.isMoving() || m_changing_outfit || m_fade_phase != FadePhase::None) return; //claude to toggle outfits //claude: fade to black (added the fade check)
    m_changing_outfit = true; //claude to toggle outfits
    m_outfit_swapped = false; //claude to toggle outfits
    m_outfit_timer = 0.f; //claude to toggle outfits
    m_facing_before_change = m_player.getFacing(); //claude to toggle outfits
};

// spins the player in place and swaps the outfit halfway through //claude to toggle outfits
void Overworld::updateOutfitChange(sf::Time dt) { //claude to toggle outfits
    static constexpr direction spin_order[4] = {DOWN, LEFT, UP, RIGHT}; //claude to toggle outfits
    m_outfit_timer += dt.asSeconds(); //claude to toggle outfits
    int step = static_cast<int>(m_outfit_timer / outfit_spin_step); //claude to toggle outfits

    if (!m_outfit_swapped && step >= outfit_spin_steps / 2) { //claude to toggle outfits
        m_wearing_winter = !m_wearing_winter; //claude to toggle outfits
        m_player.setTexture(m_wearing_winter ? m_player_winter_texture : m_player_texture); //claude to toggle outfits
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

// claude løsning under -----------------------------------------------------------------------
SceneTransition Overworld::update(sf::Time dt) {
    updateHeldDirections(); // every frame, so presses during a step are tracked in order
    if (m_fade_phase != FadePhase::None) updateFade(dt); //claude: fade to black
    else if (m_changing_outfit) updateOutfitChange(dt); //claude to toggle outfits //claude: fade to black (added 'else')
    else if (!m_player.isMoving()) { //claude to toggle outfits
        std::optional<direction> held; //claude: which direction is held this frame, empty if none
        if (!m_held_directions.empty()) held = m_held_directions.back(); // the most recently pressed key wins

        if (!held) { //claude: case 1: no arrow key held
            //claude: no key: reset so the next press starts fresh
            m_turn_timer = 0.f; //claude: reset the hold timer
            m_turned_this_press = false; //claude: the next press hasn't turned yet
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
                tryMoveActor(m_player, *held); //claude: try to step one tile (collision checked inside)
                m_turned_this_press = false; //claude: keep walking without pausing between tiles
            } //claude: end of walk check
        } //claude: end of facing case
    }
// claude løsning ferdig ----------------------------------------------------------------------

    bool was_moving = m_player.isMoving();
    m_player.update(dt);
    if (was_moving && !m_player.isMoving()) checkForWrap();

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

    //claude solution for above-layer rows
    // the player's row; while walking, the smaller of current and target row,
    // so walking into a bed or chair is covered during the step, not just on arrival
    int playerRow = m_player.getPosition().y;
    if (m_player.isMoving()) {
        playerRow = std::min(playerRow, m_player.getTargetTile().y);
    }
    const int mapRows = static_cast<int>(m_tilemap.getHeightInTiles());
    //claude solution for above-layer rows done

    m_tilemap.drawBelow(target);
    m_tilemap.drawAboveRows(target, 0, playerRow);        // above tiles north of the player: behind them //claude: above-layer rows
    target.draw(m_player);
    m_tilemap.drawAboveRows(target, playerRow, mapRows);  // same row or further south: over them //claude: above-layer rows (replaced drawAbove)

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
    if (isBlocked(target)) return;

    actor.startMove(dir);
};

bool Overworld::isBlocked(sf::Vector2i tile) const {
    return m_tilemap.isSolid(tile); // later: also check NPC positions and target tiles
};

void Overworld::updateCamera() {
    float tile_size = static_cast<float>(m_tilemap.getTileSize());

    sf::Vector2f map_size(static_cast<float>(m_tilemap.getWidthInTiles()) * tile_size, 
        static_cast<float>(m_tilemap.getHeightInTiles()) * tile_size);
        
    m_camera.update(m_player.getPixelPosition(), tile_size, map_size);
}

// only starts the fade; the actual warp happens in performWarp once the screen is black //claude: fade to black
void Overworld::checkForWrap() {
    const Warp* found = m_tilemap.findWarpAt(m_player.getPosition());
    if (found == nullptr) return;

    //claude solution for fade to black
    m_pending_warp = *found;   // copy: 'found' points into the map we're about to replace
    m_fade_phase = FadePhase::FadingOut;
    m_fade_timer = 0.f;
    //claude solution for fade to black done
}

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