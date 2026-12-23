//claude: start menu
#include "scene/StartMenuScene.h"
#include "scene/PartyScene.h"
#include "scene/BagScene.h" //claude: bag
#include "ui/MenuBox.h"
#include "ui/TextBox.h"
#include <algorithm>

namespace {
    constexpr float box_right = 238.f;
    constexpr float box_y = 2.f;
    constexpr float box_width = 86.f; //claude: controls (wide enough for KONTROLLER)
    constexpr float line_height = 16.f;
    const sf::Vector2f first_option_offset{16.f, 6.f};

    const char* const option_pokemon = "POKéMON";
    const char* const option_exit = "AVSLUTT";
    //claude: bag
    const char* const option_bag = "SEKK";
    const char* const option_controls = "KONTROLLER";
    const char* const option_save = "LAGRE"; //claude: save game
    const sf::Vector2f money_position{2.f, 2.f};
    const sf::Vector2f money_size{84.f, 44.f};
    const sf::Color box_text{96, 96, 96};
    const sf::Color box_shadow{208, 208, 200};
    //claude: bag done

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    //claude: controls
    // KONTROLLER: the controls from the intro's basics screens, on one page. A, B or Escape closes it.
    class ControlsScene : public IScene {
        public:
            ControlsScene() :
                m_font{"assets/fonts/text.ttf"},
                m_shadow_font{"assets/fonts/text_shadow.ttf"}
            {
                m_font.setSmooth(false);
                m_shadow_font.setSmooth(false);
            }

            void handleEvent(const sf::Event& event) override {
                const auto* key = event.getIf<sf::Event::KeyPressed>();
                if (!key) return;
                using Key = sf::Keyboard::Key;
                if (key->code == Key::Space || key->code == Key::Enter || key->code == Key::LShift
                    || key->code == Key::RShift || key->code == Key::Escape || key->code == Key::X) m_close = true;
            }

            SceneTransition update(sf::Time) override {
                if (m_close) return {SceneAction::Pop, nullptr};
                return {SceneAction::None, nullptr};
            }

            void draw(sf::RenderTarget& target) const override {
                target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));
                drawMenuBox(target, {0.f, 0.f}, {240.f, 160.f});
                drawGameText(target, m_font, m_shadow_font, utf8("KONTROLLER"), {12.f, 6.f}, box_text, box_shadow);

                static const std::vector<std::pair<std::string, std::string>> lines{
                    {"Piltaster / WASD", "Gå"},
                    {"Space / Enter (A)", "Bekreft, snakk"},
                    {"Shift (B)", "Tilbake"},
                    {"Hold inne Shift", "Løp"},
                    {"Escape / X", "Meny"},
                    {"C", "Sykkel"},
                    {"Tab", "Bytt antrekk"}};
                float y = 26.f;
                for (const auto& [keys, action] : lines) {
                    drawGameText(target, m_font, m_shadow_font, utf8(keys), {12.f, y}, box_text, box_shadow);
                    drawGameText(target, m_font, m_shadow_font, utf8(action), {136.f, y}, box_text, box_shadow);
                    y += 16.f;
                }
            }

        private:
            sf::Font m_font;
            sf::Font m_shadow_font;
            bool m_close = false;
    };
    //claude: controls done
}

StartMenuScene::StartMenuScene(Party& party, Inventory& inventory, std::function<void()> on_save) : //claude: bag //claude: save game (on_save)
    m_party{party},
    m_inventory{inventory}, //claude: bag
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_on_save{std::move(on_save)} //claude: save game
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);
    if (!m_party.isEmpty()) m_options.push_back(option_pokemon);
    m_options.push_back(option_bag); //claude: bag
    if (m_on_save) m_options.push_back(option_save); //claude: save game
    m_options.push_back(option_controls); //claude: controls
    m_options.push_back(option_exit);
}

void StartMenuScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;
    using Key = sf::Keyboard::Key;
    const int count = static_cast<int>(m_options.size());

    if (key->code == Key::Up || key->code == Key::W) m_cursor = (m_cursor + count - 1) % count;
    else if (key->code == Key::Down || key->code == Key::S) m_cursor = (m_cursor + 1) % count;
    else if (key->code == Key::LShift || key->code == Key::RShift || key->code == Key::Escape || key->code == Key::X) m_close = true;
    else if (key->code == Key::Space || key->code == Key::Enter) {
        const std::string& option = m_options[static_cast<std::size_t>(m_cursor)]; //claude: bag
        if (option == option_pokemon) m_open_party = true; //claude: bag
        else if (option == option_bag) m_open_bag = true; //claude: bag
        else if (option == option_controls) m_open_controls = true; //claude: controls
        else if (option == option_save) { m_on_save(); m_close = true; } //claude: save game
        else m_close = true;
    }
}

SceneTransition StartMenuScene::update(sf::Time) {
    if (m_close) return {SceneAction::Pop, nullptr};
    if (m_open_party) {
        m_open_party = false;
        return {SceneAction::Push, std::make_unique<PartyScene>(m_party)}; // back to this menu when it closes
    }
    //claude: bag
    if (m_open_bag) {
        m_open_bag = false;
        return {SceneAction::Push, std::make_unique<BagScene>(m_party, m_inventory)};
    }
    if (m_open_controls) {
        m_open_controls = false;
        return {SceneAction::Push, std::make_unique<ControlsScene>()};
    }
    //claude: bag done
    return {SceneAction::None, nullptr};
}

void StartMenuScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    const float height = 2.f * first_option_offset.y + line_height * static_cast<float>(m_options.size()) + 4.f;
    const sf::Vector2f box{box_right - box_width, box_y};
    drawMenuBox(target, box, {box_width, std::max(height, 28.f)});

    //claude: bag
    drawMenuBox(target, money_position, money_size);
    drawGameText(target, m_font, m_shadow_font, utf8("PENGER"), money_position + sf::Vector2f{8.f, 6.f}, box_text, box_shadow);
    const sf::String money = utf8(std::to_string(m_inventory.getMoney()) + " kr");
    const float money_width = sf::Text(m_font, money, 12).getLocalBounds().size.x;
    drawGameText(target, m_font, m_shadow_font, money,
                 {money_position.x + money_size.x - 8.f - money_width, money_position.y + 22.f}, box_text, box_shadow);
    //claude: bag done

    for (std::size_t i = 0; i < m_options.size(); i++) {
        const sf::Vector2f option = box + first_option_offset + sf::Vector2f{0.f, line_height * static_cast<float>(i)};
        drawGameText(target, m_font, m_shadow_font, utf8(m_options[i]), option);
        if (static_cast<int>(i) == m_cursor) drawGameText(target, m_font, m_shadow_font, utf8("▶"), option - sf::Vector2f{9.f, 0.f});
    }
}
//claude: start menu done
