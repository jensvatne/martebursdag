//claude: mart
#include "scene/MartScene.h"
#include "ui/MenuBox.h"
#include <algorithm>
#include <utility>

namespace {
    const sf::Vector2f money_position{2.f, 2.f};
    const sf::Vector2f money_size{84.f, 44.f};
    constexpr float list_x = 98.f;
    constexpr float list_width = 140.f;
    constexpr float list_y = 2.f;
    constexpr float line_height = 16.f;
    const sf::Vector2f quantity_position{130.f, 82.f};
    const sf::Vector2f quantity_size{108.f, 32.f};
    constexpr int max_buy = 99;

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
    showPrompt();
}

void MartScene::showPrompt() {
    m_state = State::Browse;
    m_textbox.setShowArrow(false);
    m_textbox.setText({"Hva vil du kjøpe?"});
}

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
            if (up) m_cursor = (m_cursor + count - 1) % count;
            else if (down) m_cursor = (m_cursor + 1) % count;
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

    // item list + AVBRYT
    const float list_height = line_height * static_cast<float>(m_items.size() + 1) + 14.f;
    drawMenuBox(target, {list_x, list_y}, {list_width, std::max(list_height, 28.f)});
    for (std::size_t i = 0; i <= m_items.size(); i++) {
        const sf::Vector2f line{list_x + 16.f, list_y + 6.f + line_height * static_cast<float>(i)};
        if (i < m_items.size()) {
            drawGameText(target, m_font, m_shadow_font, utf8(m_items[i]), line, box_text, box_shadow);
            drawRightAligned(target, m_font, m_shadow_font, money(itemPrice(m_items[i])), list_x + list_width - 8.f, line.y);
        } else {
            drawGameText(target, m_font, m_shadow_font, utf8("AVBRYT"), line, box_text, box_shadow);
        }
        if (static_cast<int>(i) == m_cursor) {
            drawGameText(target, m_font, m_shadow_font, utf8("▶"), line - sf::Vector2f{9.f, 0.f}, box_text, box_shadow);
        }
    }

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
