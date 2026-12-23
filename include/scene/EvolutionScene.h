//claude: evolutions
#pragma once
#include "scene/IScene.h"
#include "ui/TextBox.h"
#include "game/Party.h"
#include <cstddef>
#include <string>
#include <vector> //claude: forget move

// Fire Red-style evolution screen, shown after a battle in which a party member reached its evolution level.
// "Hva? X utvikler seg!", then the old and new sprites flicker faster and faster and it becomes the new species,
// learning the new species' moves for its level. B during the flicker stops the evolution.
// Pops itself when the last message is dismissed.
class EvolutionScene : public IScene {
    public:
        EvolutionScene(Party& party, std::size_t index, std::string into);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

    private:
        enum class Phase {
            Intro,      // "Hva? X utvikler seg!"
            Morph,      // the sprites flicker
            Outro,      // the result; pops when the text is done
        };

        void finish(bool cancelled);
        bool showingNewSprite() const;

        Party& m_party;             // owned by main.cpp
        std::size_t m_index;        // which party member evolves
        std::string m_into;         // the species it becomes

        // the fonts must be declared before the text box, which keeps references to them
        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;
        sf::Texture m_text_box_texture;
        sf::Texture m_before_texture;
        sf::Texture m_after_texture;

        Phase m_phase = Phase::Intro;
        float m_timer = 0.f;        // time into the flicker
        bool m_evolved = false;
        bool m_leave = false;
        std::vector<std::string> m_waiting_moves; // moves that didn't fit; MoveLearnScene opens after the text //claude: forget move
};
//claude: evolutions done
