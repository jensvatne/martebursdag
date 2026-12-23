//claude: pc
#include "scene/PCScene.h"
#include "scene/PartyScene.h"
#include "ui/MenuBox.h"
#include "ui/PokemonPreview.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <utility>
#include <vector>

namespace {
    // menu over the overworld, top left like Fire Red's PC menu
    const sf::Vector2f menu_position{2.f, 2.f};
    const sf::Vector2f menu_size{118.f, 60.f};
    const sf::Vector2f first_option_offset{16.f, 6.f};
    constexpr float line_height = 16.f;
    const std::vector<std::string> menu_options{"TA UT POKéMON", "SETT INN POKéMON", "AVSLUTT"};
    const std::vector<std::string> menu_descriptions{
        "Ta Pokémon ut av PC-en.",
        "Sett Pokémon fra laget ditt inn i PC-en.",
        "Slå av PC-en.",
    };

    // box view, in the 240x160 view
    const sf::Vector2f panel_position{0.f, 2.f};
    const sf::Vector2f panel_sprite_offset{8.f, 14.f};     // the 64x64 picture in the panel's window
    const sf::Vector2f title_position{98.f, 4.f};
    const sf::Vector2f arrow_left_position{86.f, 9.f};
    const sf::Vector2f arrow_right_position{226.f, 9.f};
    const sf::Vector2f wallpaper_position{82.f, 28.f};
    const sf::Vector2f first_slot{88.f, 34.f};              // top left of slot 0
    constexpr float slot_width = 24.f;
    constexpr float slot_height = 21.f;
    constexpr int columns = 6;
    constexpr float icon_size = 32.f;      // half of a 64x64 front sprite
    constexpr float icon_foot_gap = 5.f;   // the sprites' feet are a few pixels above their bottom edge
    const sf::Vector2f help_position{84.f, 144.f};

    const sf::Color white_text{248, 248, 248};
    const sf::Color dark_shadow{96, 96, 112};
    const sf::Color box_text{96, 96, 96};
    const sf::Color box_shadow{208, 208, 200};

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    float textWidth(const sf::Font& font, const sf::String& text) {
        sf::Text measure(font, text, 12);
        return measure.getLocalBounds().size.x;
    }

    void drawTexture(sf::RenderTarget& target, const sf::Texture& texture, sf::Vector2f position) {
        sf::Sprite sprite(texture);
        sprite.setPosition(position);
        target.draw(sprite);
    }
}

PCScene::PCScene(Party& party, PCStorage& storage) :
    m_party{party},
    m_storage{storage},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_textbox{m_font, m_shadow_font}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    m_textbox.setText({"Marte slo på PC-en."});
}

void PCScene::showMessage(const std::string& text) {
    m_textbox.setText({text});
    m_state = State::Message;
}

void PCScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_close) return;
    using Key = sf::Keyboard::Key;
    const bool a_button = key->code == Key::Space || key->code == Key::Enter;
    const bool b_button = key->code == Key::LShift || key->code == Key::RShift;
    const bool up = key->code == Key::Up || key->code == Key::W;
    const bool down = key->code == Key::Down || key->code == Key::S;
    const bool left = key->code == Key::Left || key->code == Key::A;
    const bool right = key->code == Key::Right || key->code == Key::D;

    if (m_state == State::Message) {
        if (a_button || b_button) m_textbox.advance();
        return;
    }

    if (m_state == State::Menu) {
        const int count = static_cast<int>(menu_options.size());
        if (up) m_menu_cursor = (m_menu_cursor + count - 1) % count;
        else if (down) m_menu_cursor = (m_menu_cursor + 1) % count;
        else if (a_button) pickMenu();
        else if (b_button) m_close = true;
        return;
    }

    // box view: moving past the left/right edge goes to the previous/next box
    m_box_message.clear();
    const int column = m_slot % columns;
    if (b_button) {
        m_state = State::Menu;
    } else if (a_button) {
        withdraw();
    } else if (up) {
        m_slot = (m_slot - columns + PCStorage::box_size) % PCStorage::box_size;
    } else if (down) {
        m_slot = (m_slot + columns) % PCStorage::box_size;
    } else if (left && column > 0) {
        m_slot--;
    } else if (right && column < columns - 1) {
        m_slot++;
    } else if (left || right) {
        m_storage.setCurrentBox(m_storage.currentBox() + (left ? -1 : 1));
        m_slot += left ? columns - 1 : -(columns - 1);
        loadBoxIcons();
    }
}

void PCScene::pickMenu() {
    if (m_menu_cursor == 0) {
        loadBoxIcons();
        m_slot = 0;
        m_box_message.clear();
        m_state = State::Box;
    } else if (m_menu_cursor == 1) {
        openDeposit();
    } else {
        m_close = true;
    }
}

void PCScene::openDeposit() {
    auto scene = std::make_unique<PartyScene>(m_party, PartyMode::Choose, [this](int picked) { m_deposit_pick = picked; });
    scene->setPrompt("Hvilken skal settes inn?");
    scene->setPickCheck([this](int index) -> std::string {
        const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(index));
        // the party must keep at least one Pokémon that can fight
        if (!pokemon.hasFainted() && m_party.ableCount() <= 1) return "Du kan ikke sette inn din siste Pokémon!";
        if (m_party.size() <= 1) return "Du kan ikke sette inn din siste Pokémon!";
        return "";
    });
    m_party_scene = std::move(scene);
}

void PCScene::deposit(int party_index) {
    const std::size_t index = static_cast<std::size_t>(party_index);
    const int box = m_storage.deposit(m_party.get(index), m_storage.currentBox());
    if (box < 0) {
        showMessage("Alle boksene er fulle!");
        return;
    }
    const Pokemon pokemon = m_party.remove(index);
    showMessage(pokemon.getName() + " ble satt inn i " + m_storage.boxName(box) + ".");
}

void PCScene::withdraw() {
    const std::optional<Pokemon>& slot = m_storage.slot(m_storage.currentBox(), m_slot);
    if (!slot) return;
    if (m_party.isFull()) {
        m_box_message = "Laget ditt er fullt!";
        return;
    }
    std::optional<Pokemon> taken = m_storage.take(m_storage.currentBox(), m_slot);
    m_party.add(*taken);
    m_icons[static_cast<std::size_t>(m_slot)].reset();
    m_box_message = taken->getName() + " ble tatt ut.";
}

void PCScene::loadBoxIcons() {
    for (int i = 0; i < PCStorage::box_size; i++) {
        std::optional<Icon>& icon = m_icons[static_cast<std::size_t>(i)];
        icon.reset();
        const std::optional<Pokemon>& slot = m_storage.slot(m_storage.currentBox(), i);
        if (!slot) continue;
        const std::string path = pokemonSpritePath(slot->getSpecies(), "front");
        if (!std::filesystem::exists(path)) continue;
        sf::Texture texture(path);
        const sf::IntRect bounds({0, 0}, {static_cast<int>(texture.getSize().x), static_cast<int>(texture.getSize().y)});
        icon = Icon{std::move(texture), bounds};
    }
}

SceneTransition PCScene::update(sf::Time dt) {
    if (m_party_scene) return {SceneAction::Push, std::move(m_party_scene)};
    if (m_deposit_pick) {
        const int picked = *m_deposit_pick;
        m_deposit_pick.reset();
        if (picked >= 0) deposit(picked);
    }
    if (m_close) return {SceneAction::Pop, nullptr};

    m_time += dt.asSeconds();
    if (m_state == State::Message) {
        m_textbox.update(dt);
        if (m_textbox.isFinished()) m_state = State::Menu;
    }
    return {SceneAction::None, nullptr};
}

void PCScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
    if (m_state == State::Box) drawBox(target);
    else drawMenu(target);
}

void PCScene::drawMenu(sf::RenderTarget& target) const {
    if (m_state == State::Message) {
        m_textbox.draw(target);
        return;
    }
    drawMenuBox(target, menu_position, menu_size);
    for (std::size_t i = 0; i < menu_options.size(); i++) {
        const sf::Vector2f option = menu_position + first_option_offset + sf::Vector2f{0.f, line_height * static_cast<float>(i)};
        drawGameText(target, m_font, m_shadow_font, utf8(menu_options[i]), option);
        if (static_cast<int>(i) == m_menu_cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), option - sf::Vector2f{9.f, 0.f});
    }
    // the text box with what the option does (no typing, no arrow)
    drawMenuBox(target, {2.f, 118.f}, {236.f, 40.f});
    drawGameText(target, m_font, m_shadow_font, utf8(menu_descriptions[static_cast<std::size_t>(m_menu_cursor)]), {12.f, 123.f});
}

void PCScene::drawBox(sf::RenderTarget& target) const {
    drawTexture(target, m_background_texture, {0.f, 0.f});
    drawTexture(target, m_panel_texture, panel_position);
    drawTexture(target, m_title_texture, title_position);
    drawTexture(target, m_arrow_left_texture, arrow_left_position);
    drawTexture(target, m_arrow_right_texture, arrow_right_position);
    drawTexture(target, m_wallpaper_texture, wallpaper_position);

    // box name, centred on the title plate
    const sf::String name = utf8(m_storage.boxName(m_storage.currentBox()));
    const float name_x = std::round(title_position.x + (m_title_texture.getSize().x - textWidth(m_font, name)) / 2.f);
    drawGameText(target, m_font, m_shadow_font, name, {name_x, title_position.y + 3.f}, box_text, white_text);

    // the Pokémon in the box
    for (int i = 0; i < PCStorage::box_size; i++) {
        const std::optional<Icon>& icon = m_icons[static_cast<std::size_t>(i)];
        if (!icon) continue;
        const sf::Vector2f cell = first_slot + sf::Vector2f{slot_width * static_cast<float>(i % columns), slot_height * static_cast<float>(i / columns)};
        // the 64x64 front sprite at half size, like Fire Red's 32x32 box icons (wider than a cell, so neighbours may overlap)
        sf::Sprite sprite(icon->texture, icon->bounds);
        sprite.setScale({0.5f, 0.5f});
        sprite.setPosition({cell.x + (slot_width - icon_size) / 2.f, cell.y + slot_height - icon_size + icon_foot_gap});
        target.draw(sprite);
    }

    // the hand above the selected slot, bobbing
    const sf::Vector2f cell = first_slot + sf::Vector2f{slot_width * static_cast<float>(m_slot % columns), slot_height * static_cast<float>(m_slot / columns)};
    const float bob = std::fmod(m_time, 0.6f) < 0.3f ? 0.f : 1.f;
    drawTexture(target, m_hand_texture, {cell.x + 4.f, cell.y - 6.f + bob});

    // the selected Pokémon in the data panel
    const std::optional<Pokemon>& selected = m_storage.slot(m_storage.currentBox(), m_slot);
    if (selected) {
        if (const std::optional<Icon>& icon = m_icons[static_cast<std::size_t>(m_slot)]) {
            sf::Sprite sprite(icon->texture);
            sprite.setPosition(panel_position + panel_sprite_offset);
            target.draw(sprite);
        }
        drawGameText(target, m_font, m_shadow_font, utf8(selected->getName()), panel_position + sf::Vector2f{6.f, 84.f}, white_text, dark_shadow);
        drawGameText(target, m_font, m_shadow_font, utf8("Nv. " + std::to_string(selected->getLevel())), panel_position + sf::Vector2f{6.f, 100.f}, white_text, dark_shadow);
        drawGameText(target, m_font, m_shadow_font,
                     utf8("HP " + std::to_string(selected->getCurrHP()) + "/" + std::to_string(selected->getCalculatedStats().hp)),
                     panel_position + sf::Vector2f{6.f, 116.f}, white_text, dark_shadow);
    }

    const std::string help = m_box_message.empty() ? "A: ta ut  B: tilbake" : m_box_message;
    drawGameText(target, m_font, m_shadow_font, utf8(help), help_position, white_text, dark_shadow);
}
//claude: pc done
