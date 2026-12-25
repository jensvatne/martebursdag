#include "pokemon/Pokemon_loader.h"
#include "move/Move_loader.h"
#include "scene/SceneStack.h"
#include "scene/Overworld.h"
#include "scene/IntroScene.h" //claude: intro on launch
#include "scene/GameStart.h" //claude: intro
#include "game/GameFlags.h" //claude: game flags
#include "game/Party.h" //claude: party
#include "game/Inventory.h" //claude: inventory
#include "game/PCStorage.h" //claude: pc
#include "game/SaveGame.h" //claude: save game
#include "scene/ContinueScene.h" //claude: save game
#include <utility>
#include "audio/Music.h" //claude: music
#include <SFML/Graphics.hpp>
#ifdef __EMSCRIPTEN__ //claude: web port
#include <emscripten.h>
#endif //claude: web port done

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
    PCStorage storage; //claude: pc (declared before the scene stack, so it outlives every scene)
    SceneStack sceneStack;
    if (hasSaveGame()) sceneStack.seedStack(std::make_unique<ContinueScene>(flags, party, inventory, storage)); //claude: save game (a save: FORTSETT / NYTT SPILL first) //claude: pc (passes the storage)
    else sceneStack.seedStack(std::make_unique<IntroScene>(flags, party, inventory, storage)); //claude: intro on launch (every launch starts with the intro; M+F2 skips it) //claude: save game (only without a save) //claude: pc (passes the storage)
    //sceneStack.seedStack(std::make_unique<Overworld>(flags, party, inventory, start_map, start_tile, start_facing)); //claude: intro (start on 2F in front of the TV), game flags (passes the flags), party (passes the party) //claude: inventory (passes the inventory)

#ifdef __EMSCRIPTEN__ //claude: web port
    // the browser can't run an endless loop: it calls this once per frame instead
    auto frame = [&]() {
        if (sceneStack.shouldQuit()) { emscripten_cancel_main_loop(); return; }
#else
    while (window.isOpen() && !sceneStack.shouldQuit()) {
#endif //claude: web port done
        sf::Time frameTime = dt.restart();

        while (const std::optional<sf::Event> event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else {
                sceneStack.forwardEvent(*event);
            }
        }

        sceneStack.frameTick(frameTime);
        music::update(frameTime); //claude: music

        window.clear();
        sceneStack.draw(window);
        window.display();
#ifdef __EMSCRIPTEN__ //claude: web port
    };
    emscripten_set_main_loop_arg([](void* f) { (*static_cast<decltype(frame)*>(f))(); }, &frame, 0, true);
#else
    }
#endif //claude: web port done

    return 0;
}
