//claude: battle transition
#pragma once
#include "scene/IScene.h"
#include <memory>

// Fire Red–style lead-in to a battle, drawn over the overworld: the screen flashes,
// then black bars slide in from alternating sides. Once it is black, the scene
// replaces itself with the battle (which fades in from black).
class BattleTransitionScene : public IScene {
    public:
        explicit BattleTransitionScene(std::unique_ptr<IScene> battle);

        void handleEvent(const sf::Event&) override {}
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;
        bool blocksDrawBelow() const override { return false; }

    private:
        std::unique_ptr<IScene> m_battle;
        float m_timer = 0.f;
};
//claude: battle transition done
