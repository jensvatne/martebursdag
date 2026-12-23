//claude: bag
#pragma once
#include "scene/IScene.h"
#include "game/Inventory.h"
#include "game/Party.h"
#include "ui/TextBox.h"
#include <memory>
#include <string>
#include <vector>

// The bag from the start menu: every item with its count, plus AVBRYT. A on a Potion opens the party screen
// to pick who gets it (+20 HP, not fainted or full-HP ones); other items can't be used here.
// B (Shift) or AVBRYT closes. Full screen, so the start menu behind it doesn't show through.
class BagScene : public IScene {
    public:
        BagScene(Party& party, Inventory& inventory);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

    private:
        void useItem(const std::string& item);
        void showMessage(const std::string& text);

        Party& m_party;
        Inventory& m_inventory;
        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;

        int m_cursor = 0;                       // 0..items-1 = an item, items = AVBRYT
        bool m_showing_message = false;
        std::unique_ptr<IScene> m_push;         // the party screen, pushed by the next update
        bool m_close = false;
};
//claude: bag done
