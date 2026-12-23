//claude: naming
#include "scene/NamingScene.h"
#include "ui/TextBox.h"
#include <cmath>

namespace {
    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    std::string toUtf8(const sf::String& text) {
        const auto bytes = text.toUtf8();
        return std::string(bytes.begin(), bytes.end());
    }

    // removes spaces at both ends
    sf::String trimSpaces(sf::String text) {
        while (!text.isEmpty() && text[0] == U' ') text.erase(0);
        while (!text.isEmpty() && text[text.getSize() - 1] == U' ') text.erase(text.getSize() - 1);
        return text;
    }
}

NamingScene::NamingScene(Pokemon& pokemon) :
    m_pokemon{pokemon},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_box_texture{"assets/sprites/ui/text_box.png"}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    m_preview.show(pokemon.getSpecies());
}

void NamingScene::handleEvent(const sf::Event& event) {
    if (m_done) return;

    // typed characters (Enter and Backspace also send characters below 32, those are handled as keys)
    if (const auto* text = event.getIf<sf::Event::TextEntered>()) {
        if (text->unicode >= 32 && text->unicode != 127 && m_name.getSize() < max_length) {
            m_name += text->unicode;
        }
        return;
    }

    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    if (key->code == sf::Keyboard::Key::Backspace && !m_name.isEmpty()) {
        m_name.erase(m_name.getSize() - 1);
    }
    else if (key->code == sf::Keyboard::Key::Enter) {
        m_done = true;
    }
}

SceneTransition NamingScene::update(sf::Time dt) {
    m_time += dt.asSeconds(); // cursor blink
    if (!m_done) return {SceneAction::None, nullptr};

    m_pokemon.setNickname(toUtf8(trimSpaces(m_name))); // empty = keeps the species name
    return {SceneAction::Pop, nullptr};
}

void NamingScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    m_preview.draw(target);

    sf::Sprite box(m_box_texture);
    box.setPosition({5.f, 118.f});
    target.draw(box);

    // line 1: the question, line 2: the name so far with a blinking cursor (the font has no '_'), and how to finish
    drawGameText(target, m_font, m_shadow_font, utf8("Hva skal " + m_pokemon.getSpecies() + " hete?"), {15.f, 123.f});
    drawGameText(target, m_font, m_shadow_font, m_name, {15.f, 139.f});

    if (std::fmod(m_time, 1.f) < 0.5f && m_name.getSize() < max_length) {
        // advance (not the ink box), so trailing spaces move the cursor too
        float name_width = 0.f;
        for (std::size_t i = 0; i < m_name.getSize(); ++i) name_width += m_font.getGlyph(m_name[i], 12, false).advance;
        sf::RectangleShape cursor({6.f, 1.f});
        cursor.setPosition({15.f + name_width + 1.f, 139.f + 13.f});
        cursor.setFillColor(sf::Color(96, 96, 96));
        target.draw(cursor);
    }

    const sf::String hint = utf8("Enter: ferdig");
    sf::Text measure(m_font, hint, 12);
    drawGameText(target, m_font, m_shadow_font, hint, {225.f - measure.getLocalBounds().size.x, 139.f});
}
//claude: naming done
