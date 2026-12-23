//claude: pokemon preview
#include "ui/PokemonPreview.h"
#include <cctype>
#include <filesystem>
#include <iostream>

std::string pokemonSpritePath(const std::string& species, const std::string& side) {
    std::string file;
    for (std::size_t i = 0; i < species.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(species[i]);
        if (std::isalnum(c)) file += static_cast<char>(std::tolower(c));
        else if (c == ' ' || c == '-') file += '_';
        else if (species.compare(i, 3, "\xE2\x99\x80") == 0) { file += "_f"; i += 2; } // ♀
        else if (species.compare(i, 3, "\xE2\x99\x82") == 0) { file += "_m"; i += 2; } // ♂
    }
    return "assets/sprites/pokemon/" + file + "_" + side + ".png";
}

PokemonPreview::PokemonPreview() :
    m_box_texture{"assets/sprites/ui/pokemon_preview_box.png"}
{
}

bool PokemonPreview::show(const std::string& species) {
    const std::string path = pokemonSpritePath(species, "front");
    if (!std::filesystem::exists(path)) {
        std::cerr << "PokemonPreview: no sprite " << path << "\n";
        m_pokemon_texture.reset();
        return false;
    }
    m_pokemon_texture.emplace(path);
    return true;
}

void PokemonPreview::hide() {
    m_pokemon_texture.reset();
}

bool PokemonPreview::isShown() const {
    return m_pokemon_texture.has_value();
}

void PokemonPreview::draw(sf::RenderTarget& target) const {
    if (!m_pokemon_texture) return;

    sf::Sprite box(m_box_texture);
    box.setPosition(box_position);
    target.draw(box);

    sf::Sprite pokemon(*m_pokemon_texture);
    pokemon.setPosition(box_position + pokemon_offset);
    target.draw(pokemon);
}
//claude: pokemon preview done
