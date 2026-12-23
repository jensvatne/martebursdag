//claude: pc
#pragma once
#include "scene/IScene.h"
#include "ui/TextBox.h"
#include "game/Party.h"
#include "game/PCStorage.h"
#include <array>
#include <memory>
#include <optional>
#include <string>

// Bill's PC, Fire Red style. Opens with "Marte slo på PC-en.", then a menu over the overworld:
// TA UT POKéMON (box view: 6x5 slots, A takes the Pokémon into the party, left/right past the edge changes box),
// SETT INN POKéMON (the party screen picks one; it goes into the current box, or the next with room) and AVSLUTT.
// Arrows/WASD move, A (Space/Enter) picks, B (Shift) goes back.
class PCScene : public IScene {
    public:
        PCScene(Party& party, PCStorage& storage);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;
        bool blocksDrawBelow() const override { return m_state == State::Box; }

    private:
        enum class State { Message, Menu, Box };

        // a box slot's picture: the front sprite (drawn at half size)
        struct Icon {
            sf::Texture texture;
            sf::IntRect bounds;
        };

        void showMessage(const std::string& text);  // in the text box; back to the menu afterwards
        void pickMenu();
        void openDeposit();
        void deposit(int party_index);
        void loadBoxIcons();
        void withdraw();
        void drawMenu(sf::RenderTarget& target) const;
        void drawBox(sf::RenderTarget& target) const;

        Party& m_party;
        PCStorage& m_storage;

        sf::Font m_font;
        sf::Font m_shadow_font;
        TextBox m_textbox;
        sf::Texture m_background_texture{"assets/sprites/pc/background.png"};
        sf::Texture m_panel_texture{"assets/sprites/pc/data_panel.png"};
        sf::Texture m_wallpaper_texture{"assets/sprites/pc/wallpaper.png"};
        sf::Texture m_title_texture{"assets/sprites/pc/box_title.png"};
        sf::Texture m_hand_texture{"assets/sprites/pc/hand.png"};
        sf::Texture m_arrow_left_texture{"assets/sprites/pc/arrow_left.png"};
        sf::Texture m_arrow_right_texture{"assets/sprites/pc/arrow_right.png"};
        std::array<std::optional<Icon>, PCStorage::box_size> m_icons;   // the current box's pictures

        State m_state = State::Message;
        int m_menu_cursor = 0;
        int m_slot = 0;                 // box view: 0..29, row by row
        std::string m_box_message;      // box view: shown at the bottom instead of the help text, until the next key
        float m_time = 0.f;             // for the hand's bob
        std::unique_ptr<IScene> m_party_scene;     // the deposit party screen, pushed on the next update
        std::optional<int> m_deposit_pick;         // set by the party screen when it closes (-1 = cancelled)
        bool m_close = false;
};
//claude: pc done
