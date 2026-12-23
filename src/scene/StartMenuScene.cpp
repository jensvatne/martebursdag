//claude: start menu
#include "scene/StartMenuScene.h"
#include "scene/PartyScene.h"
#include "ui/MenuBox.h"
#include "ui/TextBox.h"
#include <algorithm>

namespace {
    constexpr float box_right = 238.f;
    constexpr float box_y = 2.f;
    constexpr float box_width = 70.f;
    constexpr float line_height = 16.f;
    const sf::Vector2f first_option_offset{16.f, 6.f};

    const char* const option_pokemon = "POKéMON";
    const char* const option_exit = "AVSLUTT";

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }
}

StartMenuScene::StartMenuScene(Party& party) :
    m_party{party},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    if (!m_party.isEmpty()) m_options.push_back(option_pokemon);
    m_options.push_back(option_exit);
}

void StartMenuScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;
    using Key = sf::Keyboard::Key;
    const int count = static_cast<int>(m_options.size());

    if (key->code == Key::Up || key->code == Key::W) m_cursor = (m_cursor + count - 1) % count;
    else if (key->code == Key::Down || key->code == Key::S) m_cursor = (m_cursor + 1) % count;
    else if (key->code == Key::LShift || key->code == Key::RShift || key->code == Key::Escape || key->code == Key::X) m_close = true;
    else if (key->code == Key::Space || key->code == Key::Enter) {
        if (m_options[static_cast<std::size_t>(m_cursor)] == option_pokemon) m_open_party = true;
        else m_close = true;
    }
}

SceneTransition StartMenuScene::update(sf::Time) {
    if (m_close) return {SceneAction::Pop, nullptr};
    if (m_open_party) {
        m_open_party = false;
        return {SceneAction::Push, std::make_unique<PartyScene>(m_party)}; // back to this menu when it closes
    }
    return {SceneAction::None, nullptr};
}

void StartMenuScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    const float height = 2.f * first_option_offset.y + line_height * static_cast<float>(m_options.size()) + 4.f;
    const sf::Vector2f box{box_right - box_width, box_y};
    drawMenuBox(target, box, {box_width, std::max(height, 28.f)});

    for (std::size_t i = 0; i < m_options.size(); i++) {
        const sf::Vector2f option = box + first_option_offset + sf::Vector2f{0.f, line_height * static_cast<float>(i)};
        drawGameText(target, m_font, m_shadow_font, utf8(m_options[i]), option);
        if (static_cast<int>(i) == m_cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), option - sf::Vector2f{9.f, 0.f});
    }
}
//claude: start menu done
