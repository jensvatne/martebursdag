//claude: debug menu
#pragma once
#include "scene/IScene.h"
#include <functional>
#include <string>
#include <vector>

// A plain list menu for debugging (F1 in the overworld): a title and options in a white box over the screen.
// Up/down (W/S) moves, A (Space/Enter) calls on_pick(index) and closes, B (Shift), Escape or F1 closes.
class DebugMenuScene : public IScene {
    public:
        DebugMenuScene(std::string title, std::vector<std::string> options, std::function<void(int)> on_pick);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;
        bool blocksDrawBelow() const override { return false; }

    private:
        sf::Font m_font;
        sf::Font m_shadow_font;
        std::string m_title;
        std::vector<std::string> m_options;
        std::function<void(int)> m_on_pick;
        int m_cursor = 0;
        bool m_close = false;
};
//claude: debug menu done
