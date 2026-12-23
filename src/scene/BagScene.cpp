//claude: bag
#include "scene/BagScene.h"
#include "scene/PartyScene.h"
#include "ui/MenuBox.h"
#include <algorithm>

namespace {
    constexpr float list_x = 98.f;
    constexpr float list_y = 2.f;
    constexpr float list_width = 140.f;
    constexpr float line_height = 16.f;
    constexpr int potion_healing = 20;

    const sf::Color background{24, 80, 88};     // the party screen's dark teal
    const sf::Color box_text{96, 96, 96};
    const sf::Color box_shadow{208, 208, 200};

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    float textWidth(const sf::Font& font, const sf::String& text) {
        sf::Text measure(font, text, 12);
        return measure.getLocalBounds().size.x;
    }
}

BagScene::BagScene(Party& party, Inventory& inventory) :
    m_party{party},
    m_inventory{inventory},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_textbox{m_font, m_shadow_font}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
}

void BagScene::showMessage(const std::string& text) {
    m_showing_message = true;
    m_textbox.setText({text});
}

void BagScene::useItem(const std::string& item) {
    if (item != potion_item) {
        showMessage("Dette kan ikke brukes her.");
        return;
    }
    if (m_party.isEmpty()) {
        showMessage("Du har ingen Pokémon.");
        return;
    }
    auto party_scene = std::make_unique<PartyScene>(m_party, PartyMode::Choose, [this](int index) {
        if (index < 0) return;
        Pokemon& pokemon = m_party.get(static_cast<std::size_t>(index));
        const int before = pokemon.getCurrHP();
        pokemon.healDamage(potion_healing);
        m_inventory.remove(potion_item);
        showMessage(pokemon.getName() + " fikk tilbake " + std::to_string(pokemon.getCurrHP() - before) + " HP.");
    });
    party_scene->setPrompt("Bruk på hvem?");
    party_scene->setPickCheck([this](int index) -> std::string {
        const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(index));
        if (pokemon.hasFainted()) return pokemon.getName() + " har ingen krefter igjen!";
        if (pokemon.getCurrHP() >= pokemon.getCalculatedStats().hp) return "Det vil ikke ha noen virkning.";
        return "";
    });
    m_push = std::move(party_scene);
}

void BagScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_close) return;
    using Key = sf::Keyboard::Key;
    const bool a = key->code == Key::Space || key->code == Key::Enter;
    const bool b = key->code == Key::LShift || key->code == Key::RShift;

    if (m_showing_message) {
        if (a || b) m_textbox.advance();
        return;
    }

    const auto& items = m_inventory.items();
    const int count = static_cast<int>(items.size()) + 1;
    m_cursor = std::min(m_cursor, count - 1); // an item may have run out
    if (key->code == Key::Up || key->code == Key::W) m_cursor = (m_cursor + count - 1) % count;
    else if (key->code == Key::Down || key->code == Key::S) m_cursor = (m_cursor + 1) % count;
    else if (b) m_close = true;
    else if (a) {
        if (m_cursor == count - 1) m_close = true;
        else useItem(std::next(items.begin(), m_cursor)->first);
    }
}

SceneTransition BagScene::update(sf::Time dt) {
    if (m_close) return {SceneAction::Pop, nullptr};
    if (m_push) return {SceneAction::Push, std::move(m_push)};
    m_textbox.update(dt);
    if (m_showing_message && m_textbox.isFinished()) m_showing_message = false;
    return {SceneAction::None, nullptr};
}

void BagScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    sf::RectangleShape back({240.f, 160.f});
    back.setFillColor(background);
    target.draw(back);
    drawGameText(target, m_font, m_shadow_font, utf8("SEKK"), {12.f, 8.f}, {248, 248, 248}, {80, 80, 88});

    const auto& items = m_inventory.items();
    const int cursor = std::min(m_cursor, static_cast<int>(items.size()));
    const float height = line_height * static_cast<float>(items.size() + 1) + 14.f;
    drawMenuBox(target, {list_x, list_y}, {list_width, std::max(height, 28.f)});

    float y = list_y + 6.f;
    int i = 0;
    for (const auto& [item, count] : items) {
        drawGameText(target, m_font, m_shadow_font, utf8(item), {list_x + 16.f, y}, box_text, box_shadow);
        const sf::String amount = utf8("×" + std::to_string(count));
        drawGameText(target, m_font, m_shadow_font, amount, {list_x + list_width - 8.f - textWidth(m_font, amount), y}, box_text, box_shadow);
        if (i == cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), {list_x + 7.f, y}, box_text, box_shadow);
        y += line_height;
        i++;
    }
    drawGameText(target, m_font, m_shadow_font, utf8("AVBRYT"), {list_x + 16.f, y}, box_text, box_shadow);
    if (i == cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), {list_x + 7.f, y}, box_text, box_shadow);

    if (m_showing_message) m_textbox.draw(target);
}
//claude: bag done
