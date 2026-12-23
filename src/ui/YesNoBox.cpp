//claude: yes no box
#include "ui/YesNoBox.h"
#include "ui/TextBox.h"
#include <string>

namespace {
    // 48x42, the overworld text box's frame made narrow
    const sf::Vector2f box_position{187.f, 75.f};
    const sf::Vector2f first_option{box_position.x + 18.f, box_position.y + 5.f};
    constexpr float line_height = 16.f;
    constexpr float cursor_offset = 9.f;        // the ▶ sits this far left of the option text

    const sf::Texture& boxTexture() {
        static const sf::Texture texture{"assets/sprites/ui/yes_no_box.png"};
        return texture;
    }

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }
}

YesNoBox::YesNoBox(const sf::Font& font, const sf::Font& shadow_font) :
    m_font{font},
    m_shadow_font{shadow_font}
{}

void YesNoBox::reset() {
    m_on_yes = true;
}

std::optional<bool> YesNoBox::handleKey(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    if (key == Key::Up || key == Key::W) m_on_yes = true;
    else if (key == Key::Down || key == Key::S) m_on_yes = false;
    else if (key == Key::Space || key == Key::Enter) return m_on_yes;
    return std::nullopt;
}

void YesNoBox::draw(sf::RenderTarget& target) const {
    sf::Sprite box(boxTexture());
    box.setPosition(box_position);
    target.draw(box);

    const sf::Vector2f no_position = first_option + sf::Vector2f{0.f, line_height};
    drawGameText(target, m_font, m_shadow_font, utf8("JA"), first_option);
    drawGameText(target, m_font, m_shadow_font, utf8("NEI"), no_position);

    const sf::Vector2f cursor = (m_on_yes ? first_option : no_position) - sf::Vector2f{cursor_offset, 0.f};
    drawGameText(target, m_font, m_shadow_font, utf8("▶"), cursor);
}
//claude: yes no box done
