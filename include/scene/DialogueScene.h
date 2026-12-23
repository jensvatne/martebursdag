//claude: dialogue scene
#pragma once
#include "scene/IScene.h"
#include "ui/TextBox.h"
#include <string>
#include <vector>

// Shows a Fire Red text box over the scene below it. A (Space/Enter) pages through the text,
// and the scene pops itself once the last page is dismissed.
class DialogueScene : public IScene {
    public:
        explicit DialogueScene(const std::vector<std::string>& lines); // one string per page, UTF-8

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

        bool blocksDrawBelow() const override { return false; } // keep the overworld visible behind the box

    private:
        // the fonts must be declared before the text box, which keeps references to them
        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;
};
//claude: dialogue scene done
