#include "scene/Overworld.h"
#include <optional> //claude: for std::optional, used to hold 'no direction pressed'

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
    if (m_player.isMoving() || m_changing_outfit) return; //claude to toggle outfits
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


// claude løsning under -----------------------------------------------------------------------
SceneTransition Overworld::update(sf::Time dt) {
    if (m_changing_outfit) updateOutfitChange(dt); //claude to toggle outfits
    else if (!m_player.isMoving()) { //claude to toggle outfits
        std::optional<direction> held; //claude: which direction is held this frame, empty if none
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up)) held = UP; //claude: up arrow held
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down)) held = DOWN; //claude: down arrow held
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left)) held = LEFT; //claude: left arrow held
        else if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) held = RIGHT; //claude: right arrow held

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

    m_player.update(dt);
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
    m_tilemap.drawBelow(target);
    target.draw(m_player);
    m_tilemap.drawAbove(target);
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