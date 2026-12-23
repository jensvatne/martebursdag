//claude: forget move
#pragma once
#include "scene/IScene.h"
#include "ui/TextBox.h"
#include "ui/YesNoBox.h"
#include "pokemon/Pokemon.h"
#include "move/Move.h"
#include <deque>
#include <optional>
#include <string>
#include <vector>

// Fire Red's "forget a move" flow, pushed over a battle or evolution screen (drawn on top of it).
// For each move in `moves` that the Pokémon can't fit (it already knows four):
// "X prøver å lære Y." / "Men X kan ikke lære mer enn fire trekk!" / "Skal en annen bevegelse glemmes ...?" JA/NEI.
// JA opens a list of the four moves + the new one: A on an old move forgets it ("1, 2 og... Puff!" ... "X lærte Y!"),
// B or A on the new move asks "Slutte å lære Y?" (JA = "X lærte ikke Y.", NEI = back to the first question).
// A move it already knows is skipped, and one it has room for is learned straight away.
// The Pokémon is changed in place (index 0, Struggle, is never shown or forgotten). Pops itself when done.
class MoveLearnScene : public IScene {
    public:
        MoveLearnScene(Pokemon& pokemon, const std::vector<std::string>& moves);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

        bool blocksDrawBelow() const override { return false; } // the battle/evolution screen stays visible

    private:
        enum class Step {
            Text,       // plain messages; then the next move (or done)
            AskForget,  // "Skal en annen bevegelse glemmes ...?" + JA/NEI
            AskStop,    // "Slutte å lære Y?" + JA/NEI
            ChooseMove, // the move list
        };

        void startNextMove();
        void say(const std::vector<std::string>& lines);
        void ask(Step step, const std::vector<std::string>& lines);
        void askForget(const std::vector<std::string>& before);
        void askStop();
        void forget(int move_index);
        void drawMoveList(sf::RenderTarget& target) const;

        Pokemon& m_pokemon;
        std::deque<std::string> m_moves;    // moves still to go through
        std::optional<Move> m_new_move;     // the move being learned now

        // the fonts must be declared before the text box and the JA/NEI box, which keep references to them
        sf::Font m_font;
        sf::Font m_shadow_font;
        sf::Texture m_text_box_texture;     // the battle's dark blue box
        sf::Texture m_panel_texture;        // the JA/NEI box art, stretched into the list panel
        TextBox m_textbox;
        YesNoBox m_yes_no;

        Step m_step = Step::Text;
        int m_cursor = 0;                   // move list: 0-3 = moves 1-4, 4 = the new move
        bool m_done = false;
};
//claude: forget move done
