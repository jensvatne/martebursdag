//claude: credits
#include "scene/CreditsScene.h"
#include "ui/TextBox.h"
#include "ui/PokemonPreview.h"
#include <algorithm>
#include <fstream>
#include <iostream>
#include "audio/Music.h" //claude: music

namespace {
    constexpr float page_time = 4.5f;
    constexpr float fade_time = 0.6f;
    constexpr float end_fade_time = 1.2f;
    const sf::Color title_color{248, 184, 112};
    const sf::Color name_color{248, 248, 248};
    const sf::Color shadow_color{72, 72, 72};

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    std::string trim(const std::string& text) {
        const auto first = text.find_first_not_of(" \t\r");
        if (first == std::string::npos) return "";
        return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
    }

    float textWidth(const sf::Font& font, const sf::String& text) {
        sf::Text measure(font, text, 12);
        return measure.getLocalBounds().size.x;
    }
}

CreditsScene::CreditsScene(const Party& party) :
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_run_texture{"assets/sprites/players/marte/run.png"},
    m_platform_texture{"assets/sprites/credits/platform.png"}
{
    music::play("credits"); //claude: music
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);

    // data/credits.txt: one page per line, parts separated by '|'; "@party Title" shows the party
    std::ifstream file("data/credits.txt");
    std::string line;
    while (std::getline(file, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') continue;
        Page page;
        if (line.rfind("@party", 0) == 0) {
            page.show_party = true;
            line = trim(line.substr(6));
        }
        std::size_t start = 0;
        while (true) {
            const std::size_t bar = line.find('|', start);
            page.lines.push_back(trim(line.substr(start, bar - start)));
            if (bar == std::string::npos) break;
            start = bar + 1;
        }
        m_pages.push_back(page);
    }
    if (m_pages.empty()) {
        std::cerr << "CreditsScene: data/credits.txt is missing or empty\n";
        m_pages.push_back(Page{{"Takk for at du spilte!"}, false});
    }

    for (std::size_t i = 0; i < party.size(); i++) {
        auto texture = std::make_unique<sf::Texture>();
        if (texture->loadFromFile(pokemonSpritePath(party.get(i).getSpecies(), "front"))) m_party_textures.push_back(std::move(texture));
    }
}

void CreditsScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_done) return;
    // A skips the rest of this page (straight to its fade-out)
    if (key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter)
        m_page_timer = std::max(m_page_timer, page_time - fade_time);
}

SceneTransition CreditsScene::update(sf::Time dt) {
    const float seconds = std::min(dt.asSeconds(), 1.f / 30.f);
    m_run_timer += seconds;

    if (m_done) {
        m_end_timer += seconds;
        if (m_end_timer >= end_fade_time) return {SceneAction::Pop, nullptr};
        return {SceneAction::None, nullptr};
    }

    m_page_timer += seconds;
    if (m_page_timer >= page_time) {
        m_page_timer = 0.f;
        if (++m_page >= m_pages.size()) {
            m_page = m_pages.size() - 1;
            m_done = true;
        }
    }
    return {SceneAction::None, nullptr};
}

void CreditsScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    target.clear(sf::Color::Black);

    const Page& page = m_pages[m_page];
    float alpha = 1.f;
    if (!m_done) {
        if (m_page_timer < fade_time) alpha = m_page_timer / fade_time;
        else if (m_page_timer > page_time - fade_time) alpha = (page_time - m_page_timer) / fade_time;
    } else {
        alpha = 0.f;
    }
    const auto faded = [alpha](sf::Color color) {
        color.a = static_cast<std::uint8_t>(255.f * std::clamp(alpha, 0.f, 1.f));
        return color;
    };

    // the text, centred near the top
    for (std::size_t i = 0; i < page.lines.size(); i++) {
        const sf::String text = utf8(page.lines[i]);
        const float x = std::round((240.f - textWidth(m_font, text)) / 2.f);
        const float y = 20.f + 18.f * static_cast<float>(i);
        drawGameText(target, m_font, m_shadow_font, text, {x, y}, faded(i == 0 ? title_color : name_color), faded(shadow_color));
    }

    if (page.show_party && !m_party_textures.empty()) {
        // the party in a row, smaller when there are many
        const float count = static_cast<float>(m_party_textures.size());
        const float scale = count <= 3.f ? 1.f : 0.6f;
        const float width = 64.f * scale;
        const float gap = 4.f;
        float x = std::round((240.f - (width * count + gap * (count - 1.f))) / 2.f);
        for (const auto& texture : m_party_textures) {
            sf::Sprite sprite(*texture);
            sprite.setScale({scale, scale});
            sprite.setPosition({x, std::round(150.f - width)});
            sprite.setColor(faded(sf::Color::White));
            target.draw(sprite);
            x += width + gap;
        }
    } else {
        // Marte running to the right on the platform, twice the overworld size
        sf::Sprite platform(m_platform_texture);
        platform.setScale({2.f, 2.f});
        platform.setPosition({56.f, 124.f});
        target.draw(platform);

        constexpr int frames[] = {0, 1, 2, 1};
        const int frame = frames[static_cast<int>(m_run_timer / 0.1f) % 4];
        sf::Sprite marte(m_run_texture, sf::IntRect({frame * 16, 3 * 32}, {16, 32})); // row 3 = right
        marte.setScale({2.f, 2.f});
        marte.setPosition({104.f, 140.f - 64.f});
        target.draw(marte);
    }

    // the last fade to black
    if (m_done) {
        sf::RectangleShape cover({240.f, 160.f});
        cover.setFillColor(sf::Color(0, 0, 0, static_cast<std::uint8_t>(255.f * std::min(m_end_timer / end_fade_time, 1.f))));
        target.draw(cover);
    }
}
//claude: credits done
