#include "scene/SceneStack.h"
#include <utility>

void SceneStack::seedStack (std::unique_ptr<IScene> scene) {
    m_scenes.push_back(std::move(scene));

    m_scenes.back()->onEnter();
}

void SceneStack::forwardEvent(const sf::Event& event) {
    if (m_scenes.empty()) return;

    m_scenes.back()->handleEvent(event);
}

void SceneStack::frameTick(sf::Time dt) {
    if (m_scenes.empty()) return;

    SceneTransition transition = m_scenes.back()->update(dt);

    switch (transition.action) {
        case SceneAction::None:
            break;

        case SceneAction::Push:
            m_scenes.back()->onPause();
            m_scenes.push_back(std::move(transition.newScene));
            m_scenes.back()->onEnter();
            break;

        case SceneAction::Pop:
            m_scenes.back()->onExit();
            m_scenes.pop_back();
            if (!m_scenes.empty()) m_scenes.back()->onResume();
            break;

        case SceneAction::Replace:
            m_scenes.back()->onExit();
            m_scenes.pop_back();
            m_scenes.push_back(std::move(transition.newScene));
            m_scenes.back()->onEnter();
            break;

        case SceneAction::Quit:
            m_isQuit = true;
            break;
    }
}

void SceneStack::draw(sf::RenderTarget& target) const {
    //claude: dialogue (draw bottom-up)
    if (m_scenes.empty()) return;

    // walk down from the top to the lowest scene that should be drawn
    std::size_t first = m_scenes.size() - 1;
    while (first > 0 && !m_scenes[first]->blocksDrawBelow()) {
        first--;
    }

    // draw from there up to the top, so the top scene ends up in front
    for (std::size_t i = first; i < m_scenes.size(); i++) {
        m_scenes[i]->draw(target);
    }
    //claude: dialogue (draw bottom-up) done
}

bool SceneStack::shouldQuit() const {
    return m_isQuit;
}