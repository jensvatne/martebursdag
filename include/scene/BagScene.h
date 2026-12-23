//claude: bag
#pragma once
#include "scene/IScene.h"
#include "game/Inventory.h"
#include "game/Party.h"
#include "ui/TextBox.h"
#include <map> //claude: medicine
#include <memory>
#include <string>
#include <vector>

// The bag from the start menu: every item with its count, plus AVBRYT. A on a medicine opens the party screen
// to pick who gets it (game/Items.h decides what it does; Ether/Max Ether then ask for a move); other items
// can't be used here. The list scrolls; the picked item's icon and description are shown at the bottom. //claude: medicine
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
        //claude: medicine
        void showDescription();                 // the text box shows what the item under the cursor does
        void useOn(const std::string& item, int party_index, int move_index); // applies, removes one, shows the result
        //claude: medicine done

        Party& m_party;
        Inventory& m_inventory;
        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;

        int m_cursor = 0;                       // 0..items-1 = an item, items = AVBRYT
        bool m_showing_message = false;
        //claude: medicine
        mutable int m_scroll = 0;              // first row shown (kept in view by draw)
        std::string m_move_item;                // Ether / Max Ether waiting for a move to be picked ("" = none)
        int m_move_pokemon = -1;                // party index the move list is for
        int m_move_cursor = 0;                  // 0.. = moves 1.., last = AVBRYT
        mutable std::map<std::string, sf::Texture> m_icons; // loaded when first shown
        //claude: medicine done
        std::unique_ptr<IScene> m_push;         // the party screen, pushed by the next update
        bool m_close = false;
};
//claude: bag done
