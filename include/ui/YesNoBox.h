//claude: yes no box
#pragma once
#include <SFML/Graphics.hpp>
#include <optional>

// Fire Red's small JA/NEI box, drawn above the right end of the text box.
// Up/down (or W/S) moves the cursor, A picks the option the cursor is on. B does nothing.
class YesNoBox {
    public:
        YesNoBox(const sf::Font& font, const sf::Font& shadow_font);

        void reset();                                                   // cursor back on JA
        std::optional<bool> handleKey(sf::Keyboard::Key key);           // the answer once A is pressed, otherwise empty
        void draw(sf::RenderTarget& target) const;

    private:
        const sf::Font& m_font;
        const sf::Font& m_shadow_font;
        bool m_on_yes = true;
};
//claude: yes no box done
