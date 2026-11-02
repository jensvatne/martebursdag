#pragma once
#include <SFML/Graphics.hpp>
#include <memory>

enum class SceneAction {
    None,
    Push,
    Pop,
    Replace,
    Quit
};

class IScene;

struct SceneTransition {
    SceneAction action;
    std::unique_ptr<IScene> newScene;
};

class IScene {
    public:
        virtual ~IScene() = default;

        virtual void handleEvent(const sf::Event&) = 0;
        virtual SceneTransition update(sf::Time) = 0;
        virtual void draw(sf::RenderTarget&) const = 0;

        virtual void onEnter() {};
        virtual void onExit() {};
        virtual void onPause() {};
        virtual void onResume() {};

        virtual bool blocksDrawBelow() const {return true;}
};
