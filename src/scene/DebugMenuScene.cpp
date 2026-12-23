//claude: debug menu
#include "scene/DebugMenuScene.h"
#include "ui/MenuBox.h"
#include "ui/TextBox.h"
#include <algorithm>

namespace {
    constexpr int visible_rows = 8;
    constexpr float line_height = 16.f;
    const sf::Color text_color{96, 96, 96};
    const sf::Color shadow_color{208, 208, 200};

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }
}

DebugMenuScene::DebugMenuScene(std::string title, std::vector<std::string> options, std::function<void(int)> on_pick) :
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_title{std::move(title)},
    m_options{std::move(options)},
    m_on_pick{std::move(on_pick)}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
}

void DebugMenuScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_close || m_options.empty()) return;
    using Key = sf::Keyboard::Key;
    const int count = static_cast<int>(m_options.size());

    if (key->code == Key::Up || key->code == Key::W) m_cursor = (m_cursor + count - 1) % count;
    else if (key->code == Key::Down || key->code == Key::S) m_cursor = (m_cursor + 1) % count;
    else if (key->code == Key::Space || key->code == Key::Enter) {
        m_close = true;
        if (m_on_pick) m_on_pick(m_cursor);
    }
    else if (key->code == Key::LShift || key->code == Key::RShift || key->code == Key::Escape || key->code == Key::F1) m_close = true;
}

SceneTransition DebugMenuScene::update(sf::Time) {
    if (m_close) return {SceneAction::Pop, nullptr};
    return {SceneAction::None, nullptr};
}

void DebugMenuScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    const int rows = std::min(visible_rows, static_cast<int>(m_options.size()));
    drawMenuBox(target, {4.f, 4.f}, {232.f, 28.f + line_height * static_cast<float>(rows)});
    drawGameText(target, m_font, m_shadow_font, utf8(m_title), {14.f, 8.f}, text_color, shadow_color);

    // the list scrolls so the cursor stays visible
    const int first = std::clamp(m_cursor - visible_rows / 2, 0, std::max(0, static_cast<int>(m_options.size()) - visible_rows));
    for (int row = 0; row < rows; row++) {
        const int index = first + row;
        const float y = 26.f + line_height * static_cast<float>(row);
        drawGameText(target, m_font, m_shadow_font, utf8(m_options[static_cast<std::size_t>(index)]), {22.f, y}, text_color, shadow_color);
        if (index == m_cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), {12.f, y}, text_color, shadow_color);
    }
}
//claude: debug menu done
