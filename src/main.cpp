#include "pokemon/Pokemon_loader.h"
#include "move/Move_loader.h"
#include "scene/SceneStack.h"
#include "scene/Overworld.h"
#include <utility>
#include <SFML/Graphics.hpp>

int main() {
    std::vector<Pokemon> dex = loadPokemon();
    std::vector<Move> movepool = loadMoves();

    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(800,600)), "Martebursdag");

    sf::Clock dt;

    SceneStack sceneStack;
    sceneStack.seedStack(std::make_unique<Overworld>("maps/demo_map.tmx"));

    while (window.isOpen() && !sceneStack.shouldQuit()) {
        sf::Time frameTime = dt.restart();

        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else {
                sceneStack.forwardEvent(*event);
            }
        }

        sceneStack.frameTick(frameTime);

        window.clear();
        sceneStack.draw(window);
        window.display();
    }

    return 0;
}
