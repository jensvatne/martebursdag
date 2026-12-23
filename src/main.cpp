#include "pokemon/Pokemon_loader.h"
#include "move/Move_loader.h"
#include "scene/SceneStack.h"
#include "scene/Overworld.h"
#include "scene/GameStart.h" //claude: intro
#include "game/GameFlags.h" //claude: game flags
#include "game/Party.h" //claude: party
#include "game/Inventory.h" //claude: inventory
#include <utility>
#include <SFML/Graphics.hpp>

int main() {
    std::vector<Pokemon> dex = loadPokemon();
    std::vector<Move> movepool = loadMoves();

    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(720,480)), "Martebursdag"); //3x the 240x160 camera view, same factor on both axes
    window.setKeyRepeatEnabled(false); //claude: dialogue (holding a key sends only one KeyPressed)

    // placeholder until Camera exists: show the whole 384x320 map, scaled to fill the window
    // sf::View mapView(sf::Vector2f(192.f, 160.f), sf::Vector2f(384.f, 320.f));
    // window.setView(mapView);

    sf::Clock dt;

    GameFlags flags; //claude: game flags (declared before the scene stack, so it outlives every scene)
    Party party; //claude: party (declared before the scene stack, so it outlives every scene)
    Inventory inventory; //claude: inventory (declared before the scene stack, so it outlives every scene)
    SceneStack sceneStack;
    sceneStack.seedStack(std::make_unique<Overworld>(flags, party, inventory, start_map, start_tile, start_facing)); //claude: intro (start on 2F in front of the TV), game flags (passes the flags), party (passes the party) //claude: inventory (passes the inventory)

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
