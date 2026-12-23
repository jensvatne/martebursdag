//claude: intro scene
#pragma once
#include "scene/IScene.h"
#include "ui/TextBox.h"
#include "game/GameFlags.h" //claude: game flags
#include "game/Party.h" //claude: party
#include "game/Inventory.h" //claude: inventory
#include "game/PCStorage.h" //claude: pc
#include <string>
#include <vector>

// The new-game intro: the Norwegian controls/basics screens, then professor Wenneck's lecture.
// When it ends it replaces itself with the Overworld at the game start (see GameStart.h).
class IntroScene : public IScene {

    public:
        IntroScene(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage); //claude: game flags (takes the flags to hand on to the Overworld), party (and the party) //claude: inventory (and the inventory) //claude: pc (and the storage)

        void handleEvent(const sf::Event&) override;
        SceneTransition update(sf::Time) override;
        void draw(sf::RenderTarget&) const override;

    private:
        GameFlags& m_flags; //claude: game flags (owned by main.cpp)
        Party& m_party; //claude: party (owned by main.cpp)
        Inventory& m_inventory; //claude: inventory (owned by main.cpp)
        PCStorage& m_storage; //claude: pc (owned by main.cpp)

        enum class BeatKind {
            FadeIn,         // black -> picture
            FadeOut,        // picture -> black
            Basics,         // one basics screen; waits for A
            StartLecture,   // switch to the lecture background with the professor (instant)
            Text,           // text box; waits until all pages are dismissed
            Release,        // the ball flies out and the Pokemon pops out
            Recall,         // the Pokemon goes back into the ball
            SwapToMarte,    // the professor fades out, Marte fades in
            Shrink          // Marte shrinks
        };

        struct Beat {
            BeatKind kind;
            float duration = 0.f;               // seconds, for the animated beats
            std::vector<std::string> text;      // Text: paragraphs. Basics: title, then paragraphs
        };

        void startBeat(std::size_t index);
        void drawBasics(sf::RenderTarget& target, const Beat& beat) const;
        void drawLecture(sf::RenderTarget& target) const;
        float beatProgress() const;             // 0..1 through the current animated beat

        sf::Font m_font;
        sf::Font m_shadow_font;
        sf::Texture m_professor_texture;
        sf::Texture m_marte_texture;
        sf::Texture m_pokemon_texture;
        sf::Texture m_ball_texture;
        TextBox m_textbox;

        std::vector<Beat> m_beats;
        std::size_t m_beat = 0;
        float m_timer = 0.f;                    // seconds into the current beat
        float m_time = 0.f;                     // total time, for blinking arrows
        bool m_done = false;

        // what is on screen right now
        bool m_lecture = false;                 // false: basics screens, true: lecture
        float m_black = 1.f;                    // 0..1 black overlay
        float m_professor_alpha = 1.f;
        float m_marte_alpha = 0.f;
        float m_marte_scale = 1.f;
        float m_pokemon_scale = 0.f;            // 0 = not shown
        bool m_ball_visible = false;
        sf::Vector2f m_ball_position;
        float m_flash = 0.f;                    // 0..1 white flash when the Pokemon pops out
};
//claude: intro scene done
