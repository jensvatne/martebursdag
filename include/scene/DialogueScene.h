//claude: dialogue scene
#pragma once
#include "scene/IScene.h"
#include "ui/TextBox.h"
#include "ui/YesNoBox.h" //claude: yes no box
#include <functional> //claude: yes no box
#include <string>
#include <vector>

// Shows a Fire Red text box over the scene below it. A (Space/Enter) pages through the text,
// and the scene pops itself once the last page is dismissed.
// With on_answer set, the last page is a yes/no question: the JA/NEI box opens when it is shown, //claude: yes no box
// and on_answer gets the answer (true = JA) just before the scene pops. //claude: yes no box
class DialogueScene : public IScene {
    public:
        explicit DialogueScene(const std::vector<std::string>& lines, std::function<void(bool)> on_answer = {}); // one string per page, UTF-8 //claude: yes no box (added on_answer)

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

        bool blocksDrawBelow() const override { return false; } // keep the overworld visible behind the box

    private:
        // the fonts must be declared before the text box, which keeps references to them
        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;
        //claude: yes no box
        YesNoBox m_yes_no;
        std::function<void(bool)> m_on_answer;  // empty = no question
        bool m_answered = false;
        //claude: yes no box done
};
//claude: dialogue scene done
