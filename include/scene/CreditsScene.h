//claude: credits
#pragma once
#include "scene/IScene.h"
#include "game/Party.h"
#include <memory>
#include <string>
#include <vector>

// The end credits, Fire Red style: black screen, Marte runs on a grass platform while pages of text
// (data/credits.txt) fade in and out. A page "@party <title>" shows her Pokémon instead of Marte.
// A (Space/Enter) skips to the next page. When the last page is gone the screen fades out and the scene pops,
// so the player is back in the overworld and can go on playing.
class CreditsScene : public IScene {
    public:
        explicit CreditsScene(const Party& party);

        void handleEvent(const sf::Event& event) override;
        SceneTransition update(sf::Time dt) override;
        void draw(sf::RenderTarget& target) const override;
        bool blocksDrawBelow() const override { return true; }

    private:
        struct Page {
            std::vector<std::string> lines;     // first line = title (orange), the rest white
            bool show_party = false;
        };

        sf::Font m_font;
        sf::Font m_shadow_font;
        sf::Texture m_run_texture;
        sf::Texture m_platform_texture;
        std::vector<std::unique_ptr<sf::Texture>> m_party_textures; // front sprites of the party, in order
        std::vector<Page> m_pages;
        std::size_t m_page = 0;
        float m_page_timer = 0.f;
        float m_run_timer = 0.f;
        float m_end_timer = 0.f;    // fade to black after the last page
        bool m_done = false;        // all pages shown
};
//claude: credits done
