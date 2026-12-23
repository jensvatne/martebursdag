//claude: start menu
#pragma once
#include "scene/IScene.h"
#include "game/Party.h"
#include <string>
#include <vector>

// Fire Red's start menu: a small box in the top right over the overworld.
// "POKéMON" (only with a party) opens the party screen, "AVSLUTT" closes the menu.
// Up/down (W/S) moves, A (Space/Enter) picks, B (Shift), Escape or X closes.
class StartMenuScene : public IScene {
    public:
        explicit StartMenuScene(Party& party);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

        bool blocksDrawBelow() const override { return false; } // the overworld stays visible behind

    private:
        Party& m_party;
        sf::Font m_font;
        sf::Font m_shadow_font;
        std::vector<std::string> m_options;
        int m_cursor = 0;
        bool m_open_party = false;
        bool m_close = false;
};
//claude: start menu done
