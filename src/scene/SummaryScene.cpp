//claude: summary
#include "scene/SummaryScene.h"
#include "pokemon/Leveling.h"
#include "ui/MenuBox.h"
#include "ui/PokemonPreview.h"
#include "ui/TextBox.h"
#include <filesystem>
#include <string>
#include <vector>

namespace {
    const sf::Color background{24, 80, 88};
    const sf::Color header{32, 96, 104};
    const sf::Color light_text{248, 248, 248};
    const sf::Color light_shadow{80, 80, 88};
    const sf::Color box_text{96, 96, 96};
    const sf::Color box_shadow{208, 208, 200};

    const sf::Vector2f info_position{94.f, 18.f};
    const sf::Vector2f info_size{144.f, 140.f};
    constexpr float row_height = 14.f;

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

    // in the order of the Nature enum
    const char* const nature_names[nature_count] = {
        "Robust", "Ensom", "Modig", "Sta", "Slem",
        "Dristig", "Føyelig", "Avslappet", "Rampete", "Slapp",
        "Sky", "Forhastet", "Seriøs", "Munter", "Naiv",
        "Beskjeden", "Mild", "Stille", "Sjenert", "Ubesindig",
        "Rolig", "Snill", "Frekk", "Forsiktig", "Snodig"};
}

SummaryScene::SummaryScene(Party& party, int index) :
    m_party{party},
    m_index{index},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    loadSprite();
}

void SummaryScene::loadSprite() {
    const std::string path = pokemonSpritePath(m_party.get(static_cast<std::size_t>(m_index)).getSpecies(), "front");
    if (std::filesystem::exists(path)) m_sprite.emplace(path);
    else m_sprite.reset();
}

void SummaryScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;
    using Key = sf::Keyboard::Key;
    const int count = static_cast<int>(m_party.size());

    if (key->code == Key::LShift || key->code == Key::RShift || key->code == Key::Escape) m_close = true;
    else if (key->code == Key::Left || key->code == Key::A) m_page = 0;
    else if (key->code == Key::Right || key->code == Key::D) m_page = 1;
    else if (count > 1 && (key->code == Key::Up || key->code == Key::W)) {
        m_index = (m_index + count - 1) % count;
        loadSprite();
    } else if (count > 1 && (key->code == Key::Down || key->code == Key::S)) {
        m_index = (m_index + 1) % count;
        loadSprite();
    }
}

SceneTransition SummaryScene::update(sf::Time) {
    if (m_close) return {SceneAction::Pop, nullptr};
    return {SceneAction::None, nullptr};
}

void SummaryScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(m_index));

    sf::RectangleShape back({240.f, 160.f});
    back.setFillColor(background);
    target.draw(back);
    sf::RectangleShape bar({240.f, 16.f});
    bar.setFillColor(header);
    target.draw(bar);
    drawGameText(target, m_font, m_shadow_font, utf8(m_page == 0 ? "POKéMON-INFO" : "KJENTE TREKK"), {6.f, 1.f}, light_text, light_shadow);
    drawGameText(target, m_font, m_shadow_font, utf8(m_page == 0 ? "1/2" : "2/2"),
                 {234.f - textWidth(m_font, utf8("1/2")), 1.f}, light_text, light_shadow);

    // left column: name, level, picture, species, types
    drawGameText(target, m_font, m_shadow_font, utf8(pokemon.getName()), {6.f, 18.f}, light_text, light_shadow);
    drawGameText(target, m_font, m_shadow_font, utf8("Nv." + std::to_string(pokemon.getLevel())), {6.f, 32.f}, light_text, light_shadow);
    if (m_sprite) {
        sf::Sprite sprite(*m_sprite);
        sprite.setPosition({14.f, 46.f});
        target.draw(sprite);
    }
    drawGameText(target, m_font, m_shadow_font, utf8(pokemon.getSpecies()), {6.f, 110.f}, light_text, light_shadow);
    drawGameText(target, m_font, m_shadow_font, utf8(typeName(pokemon.getType1())), {6.f, 126.f}, light_text, light_shadow);
    if (pokemon.getType2() != Type::None && pokemon.getType2() != pokemon.getType1()) {
        drawGameText(target, m_font, m_shadow_font, utf8(typeName(pokemon.getType2())), {6.f, 140.f}, light_text, light_shadow);
    }

    drawMenuBox(target, info_position, info_size);
    if (m_page == 0) drawInfoPage(target);
    else drawMovesPage(target);
}

void SummaryScene::drawInfoPage(sf::RenderTarget& target) const {
    const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(m_index));
    const CalculatedStats stats = pokemon.getCalculatedStats();

    std::string to_next = "-";
    if (pokemon.getLevel() < max_level) {
        to_next = std::to_string(expForLevel(growthRateOf(pokemon), pokemon.getLevel() + 1) - pokemon.getExp());
    }

    const std::vector<std::pair<std::string, std::string>> rows{
        {"Natur", nature_names[static_cast<int>(pokemon.getNature())]},
        {"HP", std::to_string(pokemon.getCurrHP()) + "/" + std::to_string(stats.hp)},
        {"Angrep", std::to_string(stats.attack)},
        {"Forsvar", std::to_string(stats.defence)},
        {"Sp. angrep", std::to_string(stats.spAttack)},
        {"Sp. forsvar", std::to_string(stats.spDefence)},
        {"Fart", std::to_string(stats.speed)},
        {"EXP", std::to_string(pokemon.getExp())},
        {"Til neste nv.", to_next}};

    const float left = info_position.x + 8.f;
    const float right = info_position.x + info_size.x - 8.f;
    float y = info_position.y + 5.f;
    for (const auto& [label, value] : rows) {
        drawGameText(target, m_font, m_shadow_font, utf8(label), {left, y}, box_text, box_shadow);
        const sf::String text = utf8(value);
        drawGameText(target, m_font, m_shadow_font, text, {right - textWidth(m_font, text), y}, box_text, box_shadow);
        y += row_height;
    }
}

void SummaryScene::drawMovesPage(sf::RenderTarget& target) const {
    const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(m_index));
    const std::vector<Move> moves = pokemon.getMoves();   // index 0 is Struggle, the real moves are 1-4

    const float left = info_position.x + 8.f;
    const float right = info_position.x + info_size.x - 8.f;
    float y = info_position.y + 4.f;
    for (std::size_t i = 1; i <= 4; i++) {
        if (i < moves.size()) {
            const Move& move = moves[i];
            drawGameText(target, m_font, m_shadow_font, utf8(move.getName()), {left, y}, box_text, box_shadow);
            const sf::String type = utf8(typeName(move.getType()));
            drawGameText(target, m_font, m_shadow_font, type, {right - textWidth(m_font, type), y}, box_text, box_shadow);

            const std::string power = move.getPower() > 0 ? std::to_string(move.getPower()) : "-";
            const std::string accuracy = move.getAlwaysHits() || move.getAccuracy() <= 0 ? "-" : std::to_string(move.getAccuracy());
            const std::string pp = "PP " + std::to_string(move.getCurrPP()) + "/" + std::to_string(move.getMaxPP());
            drawGameText(target, m_font, m_shadow_font, utf8(pp), {left + 4.f, y + 13.f}, box_text, box_shadow);
            const sf::String details = utf8("Kr. " + power + " Tr. " + accuracy);   // power and accuracy
            drawGameText(target, m_font, m_shadow_font, details, {right - textWidth(m_font, details), y + 13.f}, box_text, box_shadow);
        } else {
            drawGameText(target, m_font, m_shadow_font, utf8("-"), {left, y}, box_text, box_shadow);
        }
        y += 34.f;
    }
}
//claude: summary done
