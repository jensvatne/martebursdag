//claude: evolutions
#include "scene/EvolutionScene.h"
#include "pokemon/Learnset.h"
#include "pokemon/Species.h"
#include "scene/MoveLearnScene.h" //claude: forget move
#include "ui/PokemonPreview.h"
#include <filesystem>
#include <iostream>
#include <vector>
#include "audio/Music.h" //claude: music

namespace {
    constexpr float morph_duration = 3.f;           // seconds of flicker before it evolves
    const sf::Vector2f sprite_position{88.f, 32.f}; // the 64x64 sprite, in the middle above the text box

    // the species' front sprite, or the placeholder if it has none
    sf::Texture loadFront(const std::string& species) {
        const std::string path = pokemonSpritePath(species, "front");
        if (std::filesystem::exists(path)) return sf::Texture(path);
        std::cerr << "EvolutionScene: no sprite " << path << ", using the placeholder\n";
        return sf::Texture("assets/sprites/intro/pokemon.png");
    }
}

EvolutionScene::EvolutionScene(Party& party, std::size_t index, std::string into) :
    m_party{party},
    m_index{index},
    m_into{std::move(into)},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_textbox{m_font, m_shadow_font},
    m_text_box_texture{"assets/sprites/battle/text_box.png"},
    m_before_texture{loadFront(party.get(index).getSpecies())},
    m_after_texture{loadFront(m_into)}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);

    // the battle's dark blue text box with white text
    TextBoxStyle style;
    style.box = &m_text_box_texture;
    style.box_position = {0.f, 112.f};
    style.text_start = {11.f, 117.f};
    style.max_width = 210.f;
    style.text_color = sf::Color(248, 248, 248);
    style.shadow_color = sf::Color(104, 88, 112);
    m_textbox.setStyle(style);

    m_textbox.setText({"Hva? " + m_party.get(m_index).getName() + " utvikler seg!"});
    music::play("evolution"); //claude: music
}

void EvolutionScene::finish(bool cancelled) {
    Pokemon& pokemon = m_party.get(m_index);
    const std::string old_name = pokemon.getName();
    std::vector<std::string> lines;

    const SpeciesData* species = findSpecies(m_into);
    if (cancelled || !species) {
        if (!species) std::cerr << "EvolutionScene: species '" << m_into << "' is not in the data file\n";
        lines.push_back("Hva? " + old_name + " sluttet å utvikle seg!");
    } else {
        pokemon.evolveInto(species->name, species->type1, species->type2, species->base);
        m_evolved = true;
        music::jingle("evolved"); //claude: music
        lines.push_back("Gratulerer! " + old_name + " utviklet seg til " + species->name + "!");
        // like Fire Red, the new species learns its moves for the level it is at now
        for (const std::string& line : learnLevelUpMoves(pokemon, pokemon.getLevel(), &m_waiting_moves)) lines.push_back(line); //claude: forget move (moves that don't fit wait for MoveLearnScene)
    }

    m_phase = Phase::Outro;
    m_textbox.setText(lines);
}

bool EvolutionScene::showingNewSprite() const {
    if (m_evolved) return true;
    if (m_phase != Phase::Morph) return false;
    // switches between the two, faster and faster: the number of switches grows with the square of the time
    const int switches = static_cast<int>(m_timer * 2.f + m_timer * m_timer * 2.f);
    return switches % 2 == 1;
}

void EvolutionScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    using Key = sf::Keyboard::Key;
    const bool a_button = key->code == Key::Space || key->code == Key::Enter;
    const bool b_button = key->code == Key::LShift || key->code == Key::RShift;

    if (m_phase == Phase::Morph) {
        if (b_button) finish(true);
        return;
    }
    if (a_button || b_button) m_textbox.advance();
}

SceneTransition EvolutionScene::update(sf::Time dt) {
    if (m_leave) return {SceneAction::Pop, nullptr};

    m_textbox.update(dt);

    if (m_phase == Phase::Intro && m_textbox.isFinished()) {
        m_phase = Phase::Morph;
        m_timer = 0.f;
    } else if (m_phase == Phase::Morph) {
        m_timer += dt.asSeconds();
        if (m_timer >= morph_duration) finish(false);
    } else if (m_phase == Phase::Outro && m_textbox.isFinished()) {
        //claude: forget move
        if (!m_waiting_moves.empty()) {
            std::vector<std::string> moves = std::move(m_waiting_moves);
            m_waiting_moves.clear();
            return {SceneAction::Push, std::make_unique<MoveLearnScene>(m_party.get(m_index), moves)};
        }
        //claude: forget move done
        m_leave = true;
    }

    return {SceneAction::None, nullptr};
}

void EvolutionScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    sf::RectangleShape background({240.f, 160.f});
    background.setFillColor(sf::Color(24, 24, 32));
    target.draw(background);

    sf::Sprite sprite(showingNewSprite() ? m_after_texture : m_before_texture);
    sprite.setPosition(sprite_position);
    target.draw(sprite);

    if (m_phase != Phase::Morph) m_textbox.draw(target);
}
//claude: evolutions done
