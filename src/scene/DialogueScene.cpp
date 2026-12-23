//claude: dialogue scene
#include "scene/DialogueScene.h"
#include <utility> //claude: yes no box

DialogueScene::DialogueScene(const std::vector<std::string>& lines, std::function<void(bool)> on_answer) : //claude: yes no box (added on_answer)
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_textbox{m_font, m_shadow_font},
    m_yes_no{m_font, m_shadow_font}, //claude: yes no box
    m_on_answer{std::move(on_answer)} //claude: yes no box
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    m_textbox.setText(lines);
}

void DialogueScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    //claude: yes no box
    // the question is on screen: the keys go to the JA/NEI box
    if (m_on_answer && m_textbox.isLastPageTyped()) {
        if (m_answered) return;
        if (std::optional<bool> answer = m_yes_no.handleKey(key->code)) {
            m_answered = true;
            m_on_answer(*answer);
        }
        return;
    }
    //claude: yes no box done

    // A button
    if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter) {
        m_textbox.advance();
    }
}

SceneTransition DialogueScene::update(sf::Time dt) {
    m_textbox.update(dt);
    m_textbox.setShowArrow(!(m_on_answer && m_textbox.isLastPageTyped())); // on the question the JA/NEI box takes the arrow's place //claude: yes no box

    if (m_answered) return {SceneAction::Pop, nullptr}; //claude: yes no box
    if (m_textbox.isFinished()) return {SceneAction::Pop, nullptr};
    return {SceneAction::None, nullptr};
}

void DialogueScene::draw(sf::RenderTarget& target) const {
    // fixed screen view, so the box doesn't follow the overworld camera
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    m_textbox.draw(target);
    //claude: yes no box
    if (m_on_answer && m_textbox.isLastPageTyped()) m_yes_no.draw(target);
    //claude: yes no box done
}
//claude: dialogue scene done
