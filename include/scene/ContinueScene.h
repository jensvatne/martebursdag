//claude: save game
#pragma once
#include "scene/IScene.h"
#include "game/GameFlags.h"
#include "game/Inventory.h"
#include "game/Party.h"
#include "game/PCStorage.h" //claude: pc
#include "game/SaveGame.h"
#include <optional>

// Shown at launch when there is a save file, like Fire Red's title menu:
// FORTSETT (with Marte's Pokémon count and money) loads the save and goes straight to the overworld;
// NYTT SPILL asks first (the save is overwritten at the next save), then plays the intro.
// Up/down (W/S) moves, A (Space/Enter) picks.
class ContinueScene : public IScene {
    public:
        ContinueScene(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage); //claude: pc (added storage)
        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;
    private:
        GameFlags& m_flags;
        Party& m_party;
        Inventory& m_inventory;
        PCStorage& m_storage; //claude: pc
        sf::Font m_font;
        sf::Font m_shadow_font;
        // the save, read once at the start; only copied into the real flags/party/inventory on FORTSETT
        GameFlags m_saved_flags;
        Party m_saved_party;
        Inventory m_saved_inventory;
        PCStorage m_saved_storage; //claude: pc
        std::optional<SaveLocation> m_location;   // empty = the save couldn't be read: straight to a new game
        int m_cursor = 0;                          // 0 FORTSETT, 1 NYTT SPILL
        bool m_continue = false;
        bool m_ask_new_game = false;               // push the "are you sure" question on the next update
        bool m_start_new_game = false;             // answered JA
};
//claude: save game done
