//claude: save game
#include "scene/ContinueScene.h"
#include "scene/DialogueScene.h"
#include "scene/GameStart.h"
#include "scene/IntroScene.h"
#include "scene/Overworld.h"
#include "ui/MenuBox.h"
#include "ui/TextBox.h"
#include <filesystem>
#include <iostream>
#include "audio/Music.h" //claude: music

namespace {
    const sf::Color background{56, 80, 136};
    const sf::Vector2f continue_box{8.f, 8.f};
    const sf::Vector2f continue_size{224.f, 76.f};
    const sf::Vector2f new_game_box{8.f, 92.f};
    const sf::Vector2f new_game_size{224.f, 32.f};
    constexpr float text_x = 26.f;
    constexpr float value_right = 216.f;

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }
}

ContinueScene::ContinueScene(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage) : //claude: pc (added storage)
    m_flags{flags},
    m_party{party},
    m_inventory{inventory},
    m_storage{storage}, //claude: pc
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    m_location = readSaveGame(m_saved_flags, m_saved_party, m_saved_inventory, m_saved_storage); //claude: pc (and the PC boxes)
    if (!m_location) std::cerr << "ContinueScene: the save couldn't be read, starting a new game\n";
    music::play("tutorial"); //claude: music
}

void ContinueScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;
    using Key = sf::Keyboard::Key;
    if (key->code == Key::Up || key->code == Key::W || key->code == Key::Down || key->code == Key::S) m_cursor ^= 1;
    else if (key->code == Key::Space || key->code == Key::Enter) {
        if (m_cursor == 0) m_continue = true;
        else m_ask_new_game = true;
    }
}

SceneTransition ContinueScene::update(sf::Time) {
    if (!m_location || m_start_new_game) {
        return {SceneAction::Replace, std::make_unique<IntroScene>(m_flags, m_party, m_inventory, m_storage)}; //claude: pc (passes the storage on)
    }
    if (m_ask_new_game) {
        m_ask_new_game = false;
        return {SceneAction::Push, std::make_unique<DialogueScene>(
            std::vector<std::string>{"Vil du starte et nytt spill? Det lagrede spillet blir borte neste gang spillet lagres."},
            [this](bool yes) { m_start_new_game = yes; })};
    }
    if (m_continue) {
        m_flags = m_saved_flags;
        m_party = m_saved_party;
        m_inventory = m_saved_inventory;
        m_storage = m_saved_storage; //claude: pc
        SaveLocation location = *m_location;
        std::error_code error;
        if (!std::filesystem::exists(location.map, error)) {   // a map that was renamed in an update: start at home instead
            std::cerr << "ContinueScene: saved map " << location.map << " is missing, starting at home\n";
            location.map = start_map;
            location.tile = start_tile;
            location.facing = start_facing;
        }
        auto overworld = std::make_unique<Overworld>(m_flags, m_party, m_inventory, m_storage, location.map, location.tile, location.facing); //claude: pc (passes the storage on)
        overworld->restoreSaved(location);
        return {SceneAction::Replace, std::move(overworld)};
    }
    return {SceneAction::None, nullptr};
}

void ContinueScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    target.clear(background);
    if (!m_location) return;

    auto right = [&](const std::string& text, float y) {
        const sf::String s = utf8(text);
        const float width = sf::Text(m_font, s, 12).getLocalBounds().size.x;
        drawGameText(target, m_font, m_shadow_font, s, {value_right - width, y});
    };

    drawMenuBox(target, continue_box, continue_size);
    drawGameText(target, m_font, m_shadow_font, utf8("FORTSETT"), continue_box + sf::Vector2f{text_x - 8.f, 6.f});
    drawGameText(target, m_font, m_shadow_font, utf8("SPILLER"), continue_box + sf::Vector2f{text_x - 8.f, 24.f});
    right("MARTE", continue_box.y + 24.f);
    drawGameText(target, m_font, m_shadow_font, utf8("POKéMON"), continue_box + sf::Vector2f{text_x - 8.f, 40.f});
    right(std::to_string(m_saved_party.size()), continue_box.y + 40.f);
    drawGameText(target, m_font, m_shadow_font, utf8("PENGER"), continue_box + sf::Vector2f{text_x - 8.f, 56.f});
    right(std::to_string(m_saved_inventory.getMoney()) + " kr", continue_box.y + 56.f);

    drawMenuBox(target, new_game_box, new_game_size);
    drawGameText(target, m_font, m_shadow_font, utf8("NYTT SPILL"), new_game_box + sf::Vector2f{text_x - 8.f, 6.f});

    const sf::Vector2f cursor = m_cursor == 0 ? continue_box + sf::Vector2f{8.f, 6.f} : new_game_box + sf::Vector2f{8.f, 6.f};
    drawGameText(target, m_font, m_shadow_font, utf8("▶"), cursor);
}
//claude: save game done
