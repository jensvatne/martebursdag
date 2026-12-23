//claude: mart
#pragma once
#include "scene/IScene.h"
#include "game/Inventory.h"
#include "ui/TextBox.h"
#include "ui/YesNoBox.h"
#include <map> //claude: medicine
#include <string>
#include <vector>

// Fire Red's Mart buy screen, drawn over the overworld: the money box top left, the item list with prices
// (and AVBRYT) on the right, the text box at the bottom. A on an item opens the quantity box
// (up/down ±1, left/right ±10), A there asks JA/NEI with the total price. B (Shift) goes back; leaving the
// list pops the scene. Prices come from itemPrice() in game/Inventory.h.
class MartScene : public IScene {
    public:
        MartScene(Inventory& inventory, std::vector<std::string> items);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

        bool blocksDrawBelow() const override { return false; }

    private:
        enum class State { Browse, Quantity, Confirm, Message };

        void showPrompt();                              // back to the list, showing the picked item's description //claude: medicine
        void showMessage(const std::string& text);      // a text the player clicks away, then back to the list
        int maxQuantity() const;                        // how many of the picked item the money pays for (max 99)
        const std::string& pickedItem() const;
        void keepCursorVisible(); //claude: medicine (scrolls the list so the cursor is on screen)

        Inventory& m_inventory;
        std::vector<std::string> m_items;

        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;
        YesNoBox m_yes_no;

        State m_state = State::Browse;
        int m_cursor = 0;           // 0..size-1 = an item, size = AVBRYT
        int m_quantity = 1;
        //claude: medicine
        int m_scroll = 0;                               // first item row shown
        std::map<std::string, sf::Texture> m_icons;     // item -> icon (items without an icon are left out)
        //claude: medicine done
        bool m_close = false;
};
//claude: mart done
