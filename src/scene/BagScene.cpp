//claude: bag
#include "scene/BagScene.h"
#include "scene/PartyScene.h"
#include "ui/MenuBox.h"
#include "game/Items.h" //claude: medicine
#include <algorithm>

namespace {
    constexpr float list_x = 90.f; //claude: medicine (wider for the long names)
    constexpr float list_y = 2.f;
    constexpr float list_width = 148.f; //claude: medicine
    constexpr float line_height = 16.f;
    //claude: medicine
    constexpr int visible_rows = 6;
    const sf::Vector2f icon_box_position{2.f, 80.f};
    const sf::Vector2f icon_box_size{36.f, 36.f};
    const sf::Vector2f move_box_position{90.f, 22.f};
    const sf::Vector2f move_box_size{148.f, 94.f};
    //claude: medicine done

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
    showDescription(); //claude: medicine
}

void BagScene::showMessage(const std::string& text) {
    m_showing_message = true;
    m_textbox.setShowArrow(true); //claude: medicine
    m_textbox.setText({text});
}

//claude: medicine
void BagScene::showDescription() {
    const auto& items = m_inventory.items();
    const int cursor = std::min(m_cursor, static_cast<int>(items.size()));
    std::string text = "Lukk sekken.";
    if (cursor < static_cast<int>(items.size())) text = itemDescription(std::next(items.begin(), cursor)->first);
    m_textbox.setShowArrow(false);
    m_textbox.setText({text.empty() ? " " : text});
    m_textbox.advance(); // shown at once, not typed
}

void BagScene::useOn(const std::string& item, int party_index, int move_index) {
    Pokemon& pokemon = m_party.get(static_cast<std::size_t>(party_index));
    const std::optional<std::string> result = applyItem(item, pokemon, move_index);
    if (!result) {
        showMessage(no_effect_text);
        return;
    }
    m_inventory.remove(item);
    showMessage(*result);
}
//claude: medicine done

void BagScene::useItem(const std::string& item) {
    //claude: medicine (every medicine from game/Items.h, not only the Potion)
    if (!isMedicine(item)) {
        showMessage("Dette kan ikke brukes her.");
        return;
    }
    if (m_party.isEmpty()) {
        showMessage("Du har ingen Pokémon.");
        return;
    }
    auto party_scene = std::make_unique<PartyScene>(m_party, PartyMode::Choose, [this, item](int index) {
        if (index < 0) return;
        if (itemNeedsMove(item)) {
            m_move_item = item;
            m_move_pokemon = index;
            m_move_cursor = 0;
            return;
        }
        useOn(item, index, -1);
    });
    party_scene->setPrompt("Bruk på hvem?");
    party_scene->setPickCheck([this, item](int index) -> std::string {
        const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(index));
        if (pokemon.hasFainted() && !isReviveItem(item)) return pokemon.getName() + " har ingen krefter igjen!";
        if (!itemHasEffect(item, pokemon)) return no_effect_text;
        return "";
    });
    m_push = std::move(party_scene);
    //claude: medicine done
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

    //claude: medicine
    // Ether / Max Ether: which move gets the PP
    if (!m_move_item.empty()) {
        const int moves = static_cast<int>(m_party.get(static_cast<std::size_t>(m_move_pokemon)).getMoves().size()) - 1;
        const int rows = moves + 1;
        if (key->code == Key::Up || key->code == Key::W) m_move_cursor = (m_move_cursor + rows - 1) % rows;
        else if (key->code == Key::Down || key->code == Key::S) m_move_cursor = (m_move_cursor + 1) % rows;
        else if (b || (a && m_move_cursor == moves)) m_move_item.clear();
        else if (a) {
            const std::string item = m_move_item;
            m_move_item.clear();
            useOn(item, m_move_pokemon, m_move_cursor + 1);
        }
        return;
    }
    //claude: medicine done

    const auto& items = m_inventory.items();
    const int count = static_cast<int>(items.size()) + 1;
    m_cursor = std::min(m_cursor, count - 1); // an item may have run out
    if (key->code == Key::Up || key->code == Key::W) { m_cursor = (m_cursor + count - 1) % count; showDescription(); } //claude: medicine (+ description)
    else if (key->code == Key::Down || key->code == Key::S) { m_cursor = (m_cursor + 1) % count; showDescription(); } //claude: medicine (+ description)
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
    //claude: medicine
    if (m_showing_message && m_textbox.isFinished()) {
        m_showing_message = false;
        showDescription();
    }
    //claude: medicine done
    return {SceneAction::None, nullptr};
}

void BagScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    sf::RectangleShape back({240.f, 160.f});
    back.setFillColor(background);
    target.draw(back);
    drawGameText(target, m_font, m_shadow_font, utf8("SEKK"), {12.f, 8.f}, {248, 248, 248}, {80, 80, 88});

    //claude: medicine
    // the list, visible_rows at a time (scrolled so the cursor shows)
    const auto& items = m_inventory.items();
    const int rows = static_cast<int>(items.size()) + 1;
    const int cursor = std::min(m_cursor, rows - 1);
    int& scroll = m_scroll;
    if (cursor < scroll) scroll = cursor;
    if (cursor >= scroll + visible_rows) scroll = cursor - visible_rows + 1;
    scroll = std::clamp(scroll, 0, std::max(0, rows - visible_rows));
    const int shown = std::min(rows, visible_rows);
    drawMenuBox(target, {list_x, list_y}, {list_width, line_height * static_cast<float>(shown) + 14.f});

    for (int row = 0; row < shown; row++) {
        const int i = scroll + row;
        const float y = list_y + 6.f + line_height * static_cast<float>(row);
        if (i < static_cast<int>(items.size())) {
            const auto& [item, count] = *std::next(items.begin(), i);
            drawGameText(target, m_font, m_shadow_font, utf8(item), {list_x + 16.f, y}, box_text, box_shadow);
            const sf::String amount = utf8("×" + std::to_string(count));
            drawGameText(target, m_font, m_shadow_font, amount, {list_x + list_width - 8.f - textWidth(m_font, amount), y}, box_text, box_shadow);
        } else {
            drawGameText(target, m_font, m_shadow_font, utf8("AVBRYT"), {list_x + 16.f, y}, box_text, box_shadow);
        }
        if (i == cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), {list_x + 7.f, y}, box_text, box_shadow);
    }

    // icon of the item under the cursor
    if (cursor < static_cast<int>(items.size())) {
        const std::string& item = std::next(items.begin(), cursor)->first;
        auto icon = m_icons.find(item);
        if (icon == m_icons.end()) {
            sf::Texture texture;
            const std::string path = itemIconPath(item);
            if (!path.empty() && texture.loadFromFile(path)) icon = m_icons.emplace(item, std::move(texture)).first;
        }
        if (icon != m_icons.end()) {
            drawMenuBox(target, icon_box_position, icon_box_size);
            sf::Sprite sprite(icon->second);
            sprite.setPosition(icon_box_position + sf::Vector2f{6.f, 6.f});
            target.draw(sprite);
        }
    }

    // Ether: the move list with PP
    if (!m_move_item.empty()) {
        const std::vector<Move> moves = m_party.get(static_cast<std::size_t>(m_move_pokemon)).getMoves();
        drawMenuBox(target, move_box_position, move_box_size);
        float y = move_box_position.y + 6.f;
        for (std::size_t i = 1; i <= moves.size(); i++) {
            const bool cancel = i == moves.size();
            drawGameText(target, m_font, m_shadow_font, utf8(cancel ? "AVBRYT" : moves[i].getName()), {move_box_position.x + 16.f, y}, box_text, box_shadow);
            if (!cancel) {
                const sf::String pp = utf8(std::to_string(moves[i].getCurrPP()) + "/" + std::to_string(moves[i].getMaxPP()));
                drawGameText(target, m_font, m_shadow_font, pp, {move_box_position.x + move_box_size.x - 8.f - textWidth(m_font, pp), y}, box_text, box_shadow);
            }
            if (static_cast<int>(i) - 1 == m_move_cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), {move_box_position.x + 7.f, y}, box_text, box_shadow);
            y += line_height;
        }
    }
    //claude: medicine done

    m_textbox.draw(target); //claude: medicine (always: description or message)
}
//claude: bag done
