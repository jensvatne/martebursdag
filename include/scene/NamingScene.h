//claude: naming
#pragma once
#include "scene/IScene.h"
#include "ui/PokemonPreview.h"
#include "pokemon/Pokemon.h"

// Lets the player type a nickname for a Pokémon on the keyboard, over the scene below it.
// Letters/space type, Backspace deletes, Enter is done. An empty name keeps the species name.
// The Pokémon is borrowed (a party member) and gets the name just before the scene pops.
class NamingScene : public IScene {
    public:
        explicit NamingScene(Pokemon& pokemon);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;

        bool blocksDrawBelow() const override { return false; } // the overworld stays visible behind

    private:
        Pokemon& m_pokemon;
        sf::Font m_font;
        sf::Font m_shadow_font;
        sf::Texture m_box_texture;
        PokemonPreview m_preview;
        sf::String m_name;
        bool m_done = false;
        float m_time = 0.f;     // seconds since the scene opened, for the cursor blink

        static constexpr std::size_t max_length = 10;   // Fire Red's nickname limit
};
//claude: naming done
