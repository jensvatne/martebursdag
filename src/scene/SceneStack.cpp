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
    for (int i = m_scenes.size() - 1; i >= 0; i-- ) {
        m_scenes.at(i)->draw(target);
        if (m_scenes.at(i)->blocksDrawBelow()) {
            break;
        }
    }
}

bool SceneStack::shouldQuit() const {
    return m_isQuit;
}