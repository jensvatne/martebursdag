//claude: party screen
#pragma once
#include "scene/IScene.h"
#include "game/Party.h"
#include <functional>
#include <optional>
#include <string>
#include <vector>

enum class PartyMode {
    Overworld,  // A on a Pokémon opens a small menu (SE INFO = summary, BYTT = swap places with another one, AVBRYT) //claude: summary
    Choose      // A on a Pokémon picks it: on_pick(index) is called and the screen closes (battle switching)
};

// Fire Red's "POKéMON" screen: the lead in a big panel on the left, the others in small panels on the right,
// an AVBRYT button and a text box. Arrows/WASD move, A (Space/Enter) picks, B (Shift) or AVBRYT closes.
// When the screen closes, on_pick gets the picked index, or -1 if it was cancelled.
class PartyScene : public IScene {
    public:
        // can_cancel = false: B and AVBRYT do nothing (a forced switch after a faint)
        PartyScene(Party& party, PartyMode mode = PartyMode::Overworld,
                   std::function<void(int)> on_pick = {}, bool can_cancel = true);

        // Choose mode: called before a pick is accepted; a non-empty message refuses the pick and is shown
        // in the text box (e.g. "X har ingen krefter igjen!" or "X kjemper allerede!")
        void setPickCheck(std::function<std::string(int)> check);
        void setPrompt(const std::string& text);   // the text box's normal text, default "Velg en Pokémon."

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

    private:
        enum class State { Browse, Submenu, Swap };

        int cancelIndex() const;                 // the AVBRYT button's cursor position (after the last Pokémon)
        void moveCursor(sf::Keyboard::Key key);
        void pressA();
        void pressB();
        void close(int picked);

        void drawPanel(sf::RenderTarget& target, int index) const;
        void drawHpBar(sf::RenderTarget& target, const Pokemon& pokemon, sf::Vector2f position) const;
        void drawIcon(sf::RenderTarget& target, int index, sf::Vector2f position) const;
        void drawBottom(sf::RenderTarget& target) const;

        Party& m_party;
        PartyMode m_mode;
        std::function<void(int)> m_on_pick;
        std::function<std::string(int)> m_pick_check;
        bool m_can_cancel;

        sf::Font m_font;
        sf::Font m_shadow_font;
        std::vector<std::optional<sf::Texture>> m_icons;   // front sprite per party slot (empty = none found)

        State m_state = State::Browse;
        int m_cursor = 0;               // 0..size-1 = a Pokémon, size = AVBRYT
        int m_last_right = 1;           // where "right" from the lead goes back to
        int m_submenu_cursor = 0;
        int m_swap_from = -1;           // Swap: the Pokémon picked first
        std::string m_prompt = "Velg en Pokémon.";
        std::string m_message;          // a refused pick's message, shown instead of the prompt until the next key
        bool m_closing = false;
        bool m_open_summary = false; //claude: summary
};
//claude: party screen done
