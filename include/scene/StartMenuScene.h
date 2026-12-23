//claude: start menu
#pragma once
#include "scene/IScene.h"
#include "game/Party.h"
#include "game/Inventory.h" //claude: bag
#include <functional> //claude: save game
#include <string>
#include <vector>

// Fire Red's start menu: a small box in the top right over the overworld.
// "POKéMON" (only with a party) opens the party screen, "AVSLUTT" closes the menu.
// "SEKK" opens the bag, "KONTROLLER" shows the controls; the money is shown top left. //claude: bag
// Up/down (W/S) moves, A (Space/Enter) picks, B (Shift), Escape or X closes.
class StartMenuScene : public IScene {
    public:
        StartMenuScene(Party& party, Inventory& inventory, std::function<void()> on_save = {}); //claude: bag //claude: save game (LAGRE calls on_save and closes the menu; no LAGRE without it)

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

        bool blocksDrawBelow() const override { return false; } // the overworld stays visible behind

    private:
        Party& m_party;
        Inventory& m_inventory; //claude: bag
        sf::Font m_font;
        sf::Font m_shadow_font;
        std::vector<std::string> m_options;
        int m_cursor = 0;
        bool m_open_party = false;
        bool m_open_bag = false; //claude: bag
        bool m_open_controls = false; //claude: controls
        bool m_close = false;
        std::function<void()> m_on_save; //claude: save game
};
//claude: start menu done
