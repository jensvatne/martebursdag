//claude: summary
#pragma once
#include "scene/IScene.h"
#include "game/Party.h"
#include <optional>

// Fire Red-style Pokémon summary, opened with SE INFO from the party screen.
// Page 1: info + stats + EXP, page 2: moves. Left/right switch page, up/down switch party member, B (Shift) closes.
class SummaryScene : public IScene {
    public:
        SummaryScene(Party& party, int index);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

    private:
        void loadSprite();
        void drawInfoPage(sf::RenderTarget& target) const;
        void drawMovesPage(sf::RenderTarget& target) const;

        Party& m_party;
        int m_index;
        int m_page = 0;
        sf::Font m_font;
        sf::Font m_shadow_font;
        std::optional<sf::Texture> m_sprite;   // front sprite of the shown Pokémon (empty = none found)
        bool m_close = false;
};
//claude: summary done
