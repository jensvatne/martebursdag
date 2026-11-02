#pragma once
#include "scene/IScene.h"
#include <vector>
#include <memory>

class SceneStack {

    public: 

        void seedStack(std::unique_ptr<IScene> scene);
        void forwardEvent(const sf::Event& event);
        void frameTick(sf::Time dt);
        void draw(sf::RenderTarget& target) const;
        bool shouldQuit() const;

    private:

        bool m_isQuit = false;
        std::vector<std::unique_ptr<IScene>> m_scenes;
};
