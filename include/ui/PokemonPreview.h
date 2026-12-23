//claude: pokemon preview
#pragma once
#include <SFML/Graphics.hpp>
#include <optional>
#include <string>

// assets/sprites/pokemon/<file name>_<side>.png for a species (side = "front" or "back"); same naming as the battle
// sprites: lowercase, spaces and '-' become '_', ♀/♂ become _f/_m, other punctuation is dropped
std::string pokemonSpritePath(const std::string& species, const std::string& side);

// A Pokémon's front picture in a framed box at the top middle of the 240x160 screen,
// like Fire Red when you look into a Pokéball. Draw it in the fixed UI view.
class PokemonPreview {
    public:
        PokemonPreview();

        bool show(const std::string& species);  // false (and a warning) if the species has no front sprite
        void hide();
        bool isShown() const;

        void draw(sf::RenderTarget& target) const;

    private:
        sf::Texture m_box_texture;
        std::optional<sf::Texture> m_pokemon_texture;   // empty = hidden

        static constexpr sf::Vector2f box_position{80.f, 24.f};    // 80x80 box, above the text box
        static constexpr sf::Vector2f pokemon_offset{8.f, 8.f};    // the 64x64 sprite inside it
};
//claude: pokemon preview done
