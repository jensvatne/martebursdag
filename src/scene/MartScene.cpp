//claude: mart
#include "scene/MartScene.h"
#include "ui/MenuBox.h"
#include "game/Items.h" //claude: medicine
#include <algorithm>
#include <utility>

namespace {
    const sf::Vector2f money_position{2.f, 2.f};
    const sf::Vector2f money_size{84.f, 44.f};
    constexpr float list_x = 90.f; //claude: medicine (wider for the long names)
    constexpr float list_width = 148.f; //claude: medicine
    constexpr float list_y = 2.f;
    constexpr float line_height = 16.f;
    const sf::Vector2f quantity_position{130.f, 82.f};
    const sf::Vector2f quantity_size{108.f, 32.f};
    constexpr int max_buy = 99;
    //claude: medicine
    constexpr int visible_rows = 6;                      // list rows on screen; the rest scroll
    const sf::Vector2f icon_box_position{2.f, 80.f};
    const sf::Vector2f icon_box_size{36.f, 36.f};
    //claude: medicine done

    const sf::Color box_text{96, 96, 96};
    const sf::Color box_shadow{208, 208, 200};

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    float textWidth(const sf::Font& font, const sf::String& text) {
        sf::Text measure(font, text, 12);
        return measure.getLocalBounds().size.x;
    }

    std::string money(int amount) {
        return std::to_string(amount) + " kr";
    }

    // text drawn so it ends at right_x
    void drawRightAligned(sf::RenderTarget& target, const sf::Font& font, const sf::Font& shadow,
                          const std::string& text, float right_x, float y) {
        const sf::String string = utf8(text);
        drawGameText(target, font, shadow, string, {right_x - textWidth(font, string), y}, box_text, box_shadow);
    }
}

MartScene::MartScene(Inventory& inventory, std::vector<std::string> items) :
    m_inventory{inventory},
    m_items{std::move(items)},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_textbox{m_font, m_shadow_font},
    m_yes_no{m_font, m_shadow_font}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    //claude: medicine
    for (const std::string& item : m_items) {
        sf::Texture texture;
        const std::string path = itemIconPath(item);
        if (!path.empty() && texture.loadFromFile(path)) m_icons.emplace(item, std::move(texture));
    }
    //claude: medicine done
    showPrompt();
}

//claude: medicine
// Fire Red shows the description of the item under the cursor while browsing (shown at once, not typed)
void MartScene::showPrompt() {
    m_state = State::Browse;
    m_textbox.setShowArrow(false);
    const bool on_item = m_cursor < static_cast<int>(m_items.size());
    const std::string description = on_item ? itemDescription(pickedItem()) : "";
    m_textbox.setText({on_item ? (description.empty() ? "Hva vil du kjøpe?" : description) : "Avslutt handelen."});
    m_textbox.advance();
}

void MartScene::keepCursorVisible() {
    const int rows = static_cast<int>(m_items.size()) + 1;
    if (m_cursor < m_scroll) m_scroll = m_cursor;
    if (m_cursor >= m_scroll + visible_rows) m_scroll = m_cursor - visible_rows + 1;
    m_scroll = std::clamp(m_scroll, 0, std::max(0, rows - visible_rows));
}
//claude: medicine done

void MartScene::showMessage(const std::string& text) {
    m_state = State::Message;
    m_textbox.setShowArrow(true);
    m_textbox.setText({text});
}

const std::string& MartScene::pickedItem() const {
    return m_items[static_cast<std::size_t>(m_cursor)];
}

int MartScene::maxQuantity() const {
    const int price = itemPrice(pickedItem());
    if (price <= 0) return max_buy;
    return std::min(max_buy, m_inventory.getMoney() / price);
}

void MartScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_close) return;
    using Key = sf::Keyboard::Key;
    const bool a = key->code == Key::Space || key->code == Key::Enter;
    const bool b = key->code == Key::LShift || key->code == Key::RShift;
    const bool up = key->code == Key::Up || key->code == Key::W;
    const bool down = key->code == Key::Down || key->code == Key::S;
    const bool left = key->code == Key::Left || key->code == Key::A;
    const bool right = key->code == Key::Right || key->code == Key::D;

    switch (m_state) {
        case State::Browse: {
            const int count = static_cast<int>(m_items.size()) + 1;
            if (up || down) { //claude: medicine
                m_cursor = up ? (m_cursor + count - 1) % count : (m_cursor + 1) % count; //claude: medicine
                keepCursorVisible(); //claude: medicine
                showPrompt(); //claude: medicine
            } //claude: medicine
            else if (b) m_close = true;
            else if (a) {
                if (m_cursor == static_cast<int>(m_items.size())) { m_close = true; break; }
                if (maxQuantity() < 1) { showMessage("Du har ikke nok penger."); break; }
                m_quantity = 1;
                m_state = State::Quantity;
                m_textbox.setText({pickedItem() + "? Hvor mange vil du ha?"});
            }
            break;
        }
        case State::Quantity: {
            const int max = maxQuantity();
            if (up) m_quantity = m_quantity >= max ? 1 : m_quantity + 1;
            else if (down) m_quantity = m_quantity <= 1 ? max : m_quantity - 1;
            else if (right) m_quantity = std::min(max, m_quantity + 10);
            else if (left) m_quantity = std::max(1, m_quantity - 10);
            else if (b) showPrompt();
            else if (a) {
                m_state = State::Confirm;
                m_yes_no.reset();
                const int total = itemPrice(pickedItem()) * m_quantity;
                m_textbox.setText({pickedItem() + " ×" + std::to_string(m_quantity) + ". Det blir " + money(total) + ". Er det greit?"});
            }
            break;
        }
        case State::Confirm: {
            if (!m_textbox.isLastPageTyped()) {
                if (a) m_textbox.advance();
                break;
            }
            const std::optional<bool> answer = m_yes_no.handleKey(key->code);
            if (!answer) break;
            if (!*answer) { showPrompt(); break; }
            if (m_inventory.spendMoney(itemPrice(pickedItem()) * m_quantity)) {
                m_inventory.add(pickedItem(), m_quantity);
                showMessage("Takk skal du ha!");
            } else {
                showMessage("Du har ikke nok penger.");
            }
            break;
        }
        case State::Message:
            if (a || b) m_textbox.advance();
            break;
    }
}

SceneTransition MartScene::update(sf::Time dt) {
    if (m_close) return {SceneAction::Pop, nullptr};
    m_textbox.update(dt);
    if (m_state == State::Message && m_textbox.isFinished()) showPrompt();
    return {SceneAction::None, nullptr};
}

void MartScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    // money
    drawMenuBox(target, money_position, money_size);
    drawGameText(target, m_font, m_shadow_font, utf8("PENGER"), money_position + sf::Vector2f{8.f, 6.f}, box_text, box_shadow);
    drawRightAligned(target, m_font, m_shadow_font, money(m_inventory.getMoney()),
                     money_position.x + money_size.x - 8.f, money_position.y + 22.f);

    //claude: medicine
    // item list + AVBRYT, visible_rows at a time, with arrows when more is above/below
    const int rows = static_cast<int>(m_items.size()) + 1;
    const int shown = std::min(rows, visible_rows);
    drawMenuBox(target, {list_x, list_y}, {list_width, line_height * static_cast<float>(shown) + 14.f});
    for (int row = 0; row < shown; row++) {
        const int i = m_scroll + row;
        const sf::Vector2f line{list_x + 16.f, list_y + 6.f + line_height * static_cast<float>(row)};
        if (i < static_cast<int>(m_items.size())) {
            const std::string& item = m_items[static_cast<std::size_t>(i)];
            drawGameText(target, m_font, m_shadow_font, utf8(item), line, box_text, box_shadow);
            drawRightAligned(target, m_font, m_shadow_font, money(itemPrice(item)), list_x + list_width - 8.f, line.y);
        } else {
            drawGameText(target, m_font, m_shadow_font, utf8("AVBRYT"), line, box_text, box_shadow);
        }
        if (i == m_cursor) {
            drawGameText(target, m_font, m_shadow_font, utf8("▶"), line - sf::Vector2f{9.f, 0.f}, box_text, box_shadow);
        }
    }
    const float arrow_x = list_x + list_width / 2.f;
    auto drawArrow = [&](float y, bool pointing_up) {
        sf::ConvexShape arrow(3);
        arrow.setPoint(0, {arrow_x - 4.f, pointing_up ? y + 3.f : y});
        arrow.setPoint(1, {arrow_x + 4.f, pointing_up ? y + 3.f : y});
        arrow.setPoint(2, {arrow_x, pointing_up ? y - 1.f : y + 4.f});
        arrow.setFillColor({248, 112, 48});
        target.draw(arrow);
    };
    if (m_scroll > 0) drawArrow(list_y + 2.f, true);
    if (m_scroll + shown < rows) drawArrow(list_y + line_height * static_cast<float>(shown) + 8.f, false);

    // the picked item's icon, bottom left
    if (m_cursor < static_cast<int>(m_items.size())) {
        const auto icon = m_icons.find(pickedItem());
        if (icon != m_icons.end()) {
            drawMenuBox(target, icon_box_position, icon_box_size);
            sf::Sprite sprite(icon->second);
            sprite.setPosition(icon_box_position + sf::Vector2f{6.f, 6.f});
            target.draw(sprite);
        }
    }
    //claude: medicine done

    // quantity: ×N on the left, the total on the right
    if (m_state == State::Quantity) {
        drawMenuBox(target, quantity_position, quantity_size);
        const float y = quantity_position.y + 8.f;
        drawGameText(target, m_font, m_shadow_font, utf8("×" + std::to_string(m_quantity)),
                     {quantity_position.x + 10.f, y}, box_text, box_shadow);
        drawRightAligned(target, m_font, m_shadow_font, money(itemPrice(pickedItem()) * m_quantity),
                         quantity_position.x + quantity_size.x - 8.f, y);
    }

    m_textbox.draw(target);
    if (m_state == State::Confirm && m_textbox.isLastPageTyped()) m_yes_no.draw(target);
}
//claude: mart done
