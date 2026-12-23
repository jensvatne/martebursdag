//claude: party screen
#include "scene/PartyScene.h"
#include "scene/SummaryScene.h" //claude: summary
#include "ui/MenuBox.h"
#include "ui/PokemonPreview.h"
#include "ui/TextBox.h"
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <utility>

namespace {
    // layout in the 240x160 view, after Fire Red's party screen
    const sf::Vector2f lead_position{1.f, 18.f};
    const sf::Vector2f lead_size{84.f, 58.f};
    constexpr float slot_x = 88.f;
    constexpr float slot_first_y = 6.f;
    constexpr float slot_pitch = 24.f;
    const sf::Vector2f slot_size{150.f, 23.f};
    const sf::Vector2f cancel_position{174.f, 132.f};
    const sf::Vector2f cancel_size{62.f, 22.f};
    const sf::Vector2f text_box_position{1.f, 128.f};
    const sf::Vector2f text_box_size{170.f, 31.f};
    const sf::Vector2f submenu_position{164.f, 98.f}; //claude: summary
    const sf::Vector2f submenu_size{74.f, 60.f}; //claude: summary
    constexpr float bar_width = 48.f;
    constexpr float icon_scale = 0.5f;  // the 64x64 front sprite as a 32x32 icon

    // panel colours: fill, border
    struct PanelColors { sf::Color fill; sf::Color border; };
    const PanelColors panel_normal{{48, 112, 168}, {120, 184, 232}};
    const PanelColors panel_fainted{{160, 72, 72}, {224, 144, 128}};
    const sf::Color border_selected{248, 128, 48};
    const sf::Color border_swap{248, 224, 88};

    const sf::Color background_dark{24, 80, 88};
    const sf::Color background_light{32, 96, 104};

    const sf::Color panel_text{248, 248, 248};
    const sf::Color panel_shadow{80, 80, 88};
    const sf::Color box_text{96, 96, 96};
    const sf::Color box_shadow{208, 208, 200};

    struct BarColors { sf::Color top; sf::Color bottom; };
    const BarColors hp_green{{88, 208, 128}, {112, 248, 168}};
    const BarColors hp_yellow{{200, 168, 8}, {248, 224, 56}};
    const BarColors hp_red{{168, 64, 72}, {248, 88, 56}};
    const sf::Color hp_empty{80, 104, 88};
    const sf::Color hp_frame{40, 48, 48};

    const std::vector<std::string> submenu_options{"SE INFO", "BYTT", "AVBRYT"}; //claude: summary

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    float textWidth(const sf::Font& font, const sf::String& text) {
        sf::Text measure(font, text, 12);
        return measure.getLocalBounds().size.x;
    }

    void drawRect(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size, sf::Color color) {
        sf::RectangleShape rect(size);
        rect.setPosition(position);
        rect.setFillColor(color);
        target.draw(rect);
    }

    // a panel: 1 px border all round, fill inside
    void drawPanelBox(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size, sf::Color fill, sf::Color border) {
        drawRect(target, position, size, border);
        drawRect(target, position + sf::Vector2f{2.f, 2.f}, size - sf::Vector2f{4.f, 4.f}, fill);
    }

    sf::Color dim(sf::Color color) {
        return sf::Color(color.r * 3 / 4, color.g * 3 / 4, color.b * 3 / 4, color.a);
    }
}

PartyScene::PartyScene(Party& party, PartyMode mode, std::function<void(int)> on_pick, bool can_cancel) :
    m_party{party},
    m_mode{mode},
    m_on_pick{std::move(on_pick)},
    m_can_cancel{can_cancel},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);

    for (std::size_t i = 0; i < m_party.size(); i++) {
        const std::string path = pokemonSpritePath(m_party.get(i).getSpecies(), "front");
        if (std::filesystem::exists(path)) m_icons.emplace_back(sf::Texture(path));
        else m_icons.emplace_back(std::nullopt);
    }
}

void PartyScene::setPickCheck(std::function<std::string(int)> check) {
    m_pick_check = std::move(check);
}

void PartyScene::setPrompt(const std::string& text) {
    m_prompt = text;
}

int PartyScene::cancelIndex() const {
    return static_cast<int>(m_party.size());
}

void PartyScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_closing) return;
    using Key = sf::Keyboard::Key;

    m_message.clear();

    if (key->code == Key::Space || key->code == Key::Enter) pressA();
    else if (key->code == Key::LShift || key->code == Key::RShift) pressB();
    else moveCursor(key->code);
}

void PartyScene::moveCursor(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    const bool up = key == Key::Up || key == Key::W;
    const bool down = key == Key::Down || key == Key::S;
    const bool left = key == Key::Left || key == Key::A;
    const bool right = key == Key::Right || key == Key::D;

    if (m_state == State::Submenu) {
        const int count = static_cast<int>(submenu_options.size());
        if (up) m_submenu_cursor = (m_submenu_cursor + count - 1) % count;
        if (down) m_submenu_cursor = (m_submenu_cursor + 1) % count;
        return;
    }

    // Browse and Swap: the Pokémon, then AVBRYT, in one loop (no AVBRYT while swapping)
    const int count = cancelIndex() + (m_state == State::Swap ? 0 : 1);
    if (up) m_cursor = (m_cursor + count - 1) % count;
    else if (down) m_cursor = (m_cursor + 1) % count;
    else if (left && m_cursor != 0) {
        m_last_right = m_cursor;
        m_cursor = 0;
    }
    else if (right && m_cursor == 0 && m_party.size() > 1) {
        m_cursor = std::clamp(m_last_right, 1, static_cast<int>(m_party.size()) - 1);
    }
    if (m_cursor > 0 && m_cursor < cancelIndex()) m_last_right = m_cursor;
}

void PartyScene::pressA() {
    if (m_state == State::Submenu) {
        const std::string& option = submenu_options[static_cast<std::size_t>(m_submenu_cursor)]; //claude: summary
        if (option == "SE INFO") { //claude: summary
            m_open_summary = true; //claude: summary
            m_state = State::Browse; //claude: summary
        } else if (option == "BYTT") { //claude: summary
            m_state = State::Swap;
            m_swap_from = m_cursor;
        } else {
            m_state = State::Browse;
        }
        return;
    }

    if (m_state == State::Swap) {
        if (m_cursor != m_swap_from) {
            std::swap(m_party.get(static_cast<std::size_t>(m_cursor)), m_party.get(static_cast<std::size_t>(m_swap_from)));
            std::swap(m_icons[static_cast<std::size_t>(m_cursor)], m_icons[static_cast<std::size_t>(m_swap_from)]);
        }
        m_state = State::Browse;
        m_swap_from = -1;
        return;
    }

    // Browse
    if (m_cursor == cancelIndex()) {
        if (m_can_cancel) close(-1);
        return;
    }
    if (m_mode == PartyMode::Choose) {
        if (m_pick_check) {
            m_message = m_pick_check(m_cursor);
            if (!m_message.empty()) return;
        }
        close(m_cursor);
        return;
    }
    m_state = State::Submenu;
    m_submenu_cursor = 0;
}

void PartyScene::pressB() {
    if (m_state == State::Submenu) {
        m_state = State::Browse;
    } else if (m_state == State::Swap) {
        m_cursor = m_swap_from;
        m_swap_from = -1;
        m_state = State::Browse;
    } else if (m_can_cancel) {
        close(-1);
    }
}

void PartyScene::close(int picked) {
    m_closing = true;
    if (m_on_pick) m_on_pick(picked);
}

SceneTransition PartyScene::update(sf::Time) {
    if (m_closing) return {SceneAction::Pop, nullptr};
    //claude: summary
    if (m_open_summary) {
        m_open_summary = false;
        return {SceneAction::Push, std::make_unique<SummaryScene>(m_party, m_cursor)};
    }
    //claude: summary done
    return {SceneAction::None, nullptr};
}

void PartyScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    // background: dark teal with diagonal stripes
    drawRect(target, {0.f, 0.f}, {240.f, 160.f}, background_dark);
    sf::VertexArray stripes(sf::PrimitiveType::Lines);
    for (float x = -160.f; x < 240.f; x += 8.f) {
        stripes.append(sf::Vertex{{x, 160.f}, background_light});
        stripes.append(sf::Vertex{{x + 160.f, 0.f}, background_light});
    }
    target.draw(stripes);

    for (int i = 0; i < static_cast<int>(m_party.size()); i++) drawPanel(target, i);

    // AVBRYT button
    const bool on_cancel = m_state != State::Swap && m_cursor == cancelIndex();
    drawPanelBox(target, cancel_position, cancel_size, panel_normal.fill, on_cancel ? border_selected : panel_normal.border);
    const sf::String cancel = utf8("AVBRYT");
    drawGameText(target, m_font, m_shadow_font, cancel,
                 cancel_position + sf::Vector2f{std::round((cancel_size.x - textWidth(m_font, cancel)) / 2.f), 2.f},
                 m_can_cancel ? panel_text : dim(panel_text), panel_shadow);

    drawBottom(target);
}

void PartyScene::drawPanel(sf::RenderTarget& target, int index) const {
    const Pokemon& pokemon = m_party.get(static_cast<std::size_t>(index));
    const bool is_lead = index == 0;
    const sf::Vector2f position = is_lead ? lead_position : sf::Vector2f{slot_x, slot_first_y + (index - 1) * slot_pitch};
    const sf::Vector2f size = is_lead ? lead_size : slot_size;

    const PanelColors& colors = pokemon.hasFainted() ? panel_fainted : panel_normal;
    sf::Color border = colors.border;
    if (index == m_swap_from) border = border_swap;
    if (index == m_cursor) border = border_selected;
    drawPanelBox(target, position, size, colors.fill, border);

    const sf::String name = utf8(pokemon.getName());
    const sf::String level = utf8("Nv." + std::to_string(pokemon.getLevel()));
    const sf::String hp_numbers = utf8(std::to_string(pokemon.getCurrHP()) + "/" + std::to_string(pokemon.getCalculatedStats().hp));

    if (is_lead) {
        drawIcon(target, index, position + sf::Vector2f{-2.f, -4.f});
        drawGameText(target, m_font, m_shadow_font, name, position + sf::Vector2f{27.f, 6.f}, panel_text, panel_shadow);
        drawGameText(target, m_font, m_shadow_font, level, position + sf::Vector2f{38.f, 20.f}, panel_text, panel_shadow);
        drawHpBar(target, pokemon, position + sf::Vector2f{30.f, 37.f});
        drawGameText(target, m_font, m_shadow_font, hp_numbers,
                     {position.x + 80.f - textWidth(m_font, hp_numbers), position.y + 40.f}, panel_text, panel_shadow);
    } else {
        drawIcon(target, index, position + sf::Vector2f{1.f, -8.f});
        drawGameText(target, m_font, m_shadow_font, name, position + sf::Vector2f{34.f, -1.f}, panel_text, panel_shadow);
        drawGameText(target, m_font, m_shadow_font, level, position + sf::Vector2f{42.f, 9.f}, panel_text, panel_shadow);
        drawHpBar(target, pokemon, position + sf::Vector2f{94.f, 5.f});
        drawGameText(target, m_font, m_shadow_font, hp_numbers,
                     {position.x + 146.f - textWidth(m_font, hp_numbers), position.y + 9.f}, panel_text, panel_shadow);
    }
}

void PartyScene::drawHpBar(sf::RenderTarget& target, const Pokemon& pokemon, sf::Vector2f position) const {
    const float max_hp = static_cast<float>(std::max(pokemon.getCalculatedStats().hp, 1));
    const float hp = static_cast<float>(pokemon.getCurrHP());
    const float ratio = std::clamp(hp / max_hp, 0.f, 1.f);
    float filled = std::round(bar_width * ratio);
    if (hp > 0.f && filled < 1.f) filled = 1.f; // never look empty while there is HP left
    const BarColors& colors = ratio > 0.5f ? hp_green : ratio > 0.2f ? hp_yellow : hp_red;

    drawRect(target, position - sf::Vector2f{1.f, 1.f}, {bar_width + 2.f, 5.f}, hp_frame);
    drawRect(target, position, {bar_width, 3.f}, hp_empty);
    drawRect(target, position, {filled, 1.f}, colors.top);
    drawRect(target, position + sf::Vector2f{0.f, 1.f}, {filled, 2.f}, colors.bottom);
}

void PartyScene::drawIcon(sf::RenderTarget& target, int index, sf::Vector2f position) const {
    const std::optional<sf::Texture>& icon = m_icons[static_cast<std::size_t>(index)];
    if (!icon) return;
    sf::Sprite sprite(*icon);
    sprite.setScale({icon_scale, icon_scale});
    sprite.setPosition(position);
    if (m_party.get(static_cast<std::size_t>(index)).hasFainted()) sprite.setColor(sf::Color(160, 160, 160));
    target.draw(sprite);
}

void PartyScene::drawBottom(sf::RenderTarget& target) const {
    std::string text = m_prompt;
    if (!m_message.empty()) text = m_message;
    else if (m_state == State::Submenu) text = "Hva vil du gjøre?";
    else if (m_state == State::Swap) text = "Bytt plass med hvem?";

    drawMenuBox(target, text_box_position, text_box_size);
    const std::vector<sf::String> lines = wrapText(m_font, utf8(text), text_box_size.x - 16.f);
    if (!lines.empty()) {
        // one line in the middle of the box; a second line (long messages) goes in the same box
        const float y = lines.size() > 1 ? text_box_position.y + 0.f : text_box_position.y + 7.f;
        for (std::size_t i = 0; i < std::min<std::size_t>(lines.size(), 2); i++) {
            drawGameText(target, m_font, m_shadow_font, lines[i], {text_box_position.x + 8.f, y + 14.f * i}, box_text, box_shadow);
        }
    }

    if (m_state == State::Submenu) {
        drawMenuBox(target, submenu_position, submenu_size);
        for (std::size_t i = 0; i < submenu_options.size(); i++) {
            const sf::Vector2f option = submenu_position + sf::Vector2f{18.f, 8.f + 16.f * i};
            drawGameText(target, m_font, m_shadow_font, utf8(submenu_options[i]), option, box_text, box_shadow);
            if (static_cast<int>(i) == m_submenu_cursor) {
                drawGameText(target, m_font, m_shadow_font, utf8("▶"), option - sf::Vector2f{9.f, 0.f}, box_text, box_shadow);
            }
        }
    }
}
//claude: party screen done
