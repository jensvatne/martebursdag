//claude: dialogue scene
#include "scene/DialogueScene.h"

DialogueScene::DialogueScene(const std::vector<std::string>& lines) :
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_textbox{m_font, m_shadow_font}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    m_textbox.setText(lines);
}

void DialogueScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    // A button
    if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter) {
        m_textbox.advance();
    }
}

SceneTransition DialogueScene::update(sf::Time dt) {
    m_textbox.update(dt);

    if (m_textbox.isFinished()) return {SceneAction::Pop, nullptr};
    return {SceneAction::None, nullptr};
}

void DialogueScene::draw(sf::RenderTarget& target) const {
    // fixed screen view, so the box doesn't follow the overworld camera
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    m_textbox.draw(target);
}
//claude: dialogue scene done
