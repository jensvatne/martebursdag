//claude: forget move
#include "scene/MoveLearnScene.h"
#include "pokemon/Learnset.h"
#include <iostream>

namespace {
    constexpr std::size_t max_moves_with_struggle = 5;  // Struggle at index 0, then up to four real moves

    // the move list panel in the 240x160 view, above the text box
    const sf::Vector2f panel_position{112.f, 4.f};
    const sf::Vector2f panel_size{124.f, 104.f};
    constexpr float panel_corner = 10.f;                // corner size of the JA/NEI box art
    const sf::Vector2f first_row{128.f, 11.f};
    constexpr float row_height = 16.f;
    constexpr float new_move_gap = 6.f;                 // extra space above the new move, under the line

    // battle text box
    const sf::Vector2f text_box_position{0.f, 112.f};
    const sf::Vector2f text_start{11.f, 117.f};
    const sf::Color text_color{248, 248, 248};
    const sf::Color text_shadow{104, 88, 112};
    const sf::Color list_text{96, 96, 96};
    const sf::Color list_shadow{208, 208, 200};
    const sf::Color separator{165, 214, 231};

    sf::String utf8(const std::string& text) {
        return sf::String::fromUtf8(text.begin(), text.end());
    }

    std::string typeName(Type type) {
        switch (type) {
            case Type::Normal:   return "Normal";
            case Type::Fire:     return "Ild";
            case Type::Water:    return "Vann";
            case Type::Electric: return "Elektrisk";
            case Type::Grass:    return "Gress";
            case Type::Ice:      return "Is";
            case Type::Fighting: return "Kamp";
            case Type::Poison:   return "Gift";
            case Type::Ground:   return "Bakke";
            case Type::Flying:   return "Flyvende";
            case Type::Psychic:  return "Psykisk";
            case Type::Bug:      return "Insekt";
            case Type::Rock:     return "Stein";
            case Type::Ghost:    return "Spøkelse";
            case Type::Dragon:   return "Drage";
            case Type::Dark:     return "Mørk";
            case Type::Steel:    return "Stål";
            default:             return "???";
        }
    }

    // draws the texture stretched to `size`, keeping its corners (9-slice)
    void drawNineSlice(sf::RenderTarget& target, const sf::Texture& texture, sf::Vector2f position, sf::Vector2f size, float corner) {
        const sf::Vector2f tex_size{static_cast<float>(texture.getSize().x), static_cast<float>(texture.getSize().y)};
        const float src_x[4] = {0.f, corner, tex_size.x - corner, tex_size.x};
        const float src_y[4] = {0.f, corner, tex_size.y - corner, tex_size.y};
        const float dst_x[4] = {0.f, corner, size.x - corner, size.x};
        const float dst_y[4] = {0.f, corner, size.y - corner, size.y};

        sf::VertexArray quads(sf::PrimitiveType::Triangles);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                const sf::Vector2f d0 = position + sf::Vector2f{dst_x[col], dst_y[row]};
                const sf::Vector2f d1 = position + sf::Vector2f{dst_x[col + 1], dst_y[row + 1]};
                const sf::Vector2f s0{src_x[col], src_y[row]};
                const sf::Vector2f s1{src_x[col + 1], src_y[row + 1]};
                const sf::Vertex corners[4] = {
                    {d0, sf::Color::White, s0},
                    {{d1.x, d0.y}, sf::Color::White, {s1.x, s0.y}},
                    {d1, sf::Color::White, s1},
                    {{d0.x, d1.y}, sf::Color::White, {s0.x, s1.y}},
                };
                for (int i : {0, 1, 2, 0, 2, 3}) quads.append(corners[i]);
            }
        }
        sf::RenderStates states;
        states.texture = &texture;
        target.draw(quads, states);
    }
}

MoveLearnScene::MoveLearnScene(Pokemon& pokemon, const std::vector<std::string>& moves) :
    m_pokemon{pokemon},
    m_moves{moves.begin(), moves.end()},
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_text_box_texture{"assets/sprites/battle/text_box.png"},
    m_panel_texture{"assets/sprites/ui/yes_no_box.png"},
    m_textbox{m_font, m_shadow_font},
    m_yes_no{m_font, m_shadow_font}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);

    // the battle's text box: white text on dark blue
    TextBoxStyle style;
    style.box = &m_text_box_texture;
    style.box_position = text_box_position;
    style.text_start = text_start;
    style.max_width = 210.f;
    style.text_color = text_color;
    style.shadow_color = text_shadow;
    m_textbox.setStyle(style);

    startNextMove();
}

void MoveLearnScene::startNextMove() {
    while (!m_moves.empty()) {
        const std::string name = m_moves.front();
        m_moves.pop_front();
        if (m_pokemon.knowsMove(name)) continue;

        const Move* move = findMove(name);
        if (!move) {
            std::cerr << "MoveLearnScene: move '" << name << "' is not in the move data file\n";
            continue;
        }
        m_new_move = *move;

        // room for it after all: learned right away
        if (m_pokemon.getMoves().size() < max_moves_with_struggle) {
            m_pokemon.addMove(*move);
            say({m_pokemon.getName() + " lærte " + name + "!"});
            return;
        }

        askForget({m_pokemon.getName() + " prøver å lære " + name + ".",
                   "Men " + m_pokemon.getName() + " kan ikke lære mer enn fire trekk!"});
        return;
    }
    m_done = true;
}

void MoveLearnScene::say(const std::vector<std::string>& lines) {
    m_step = Step::Text;
    m_textbox.setShowArrow(true);
    m_textbox.setText(lines);
}

void MoveLearnScene::ask(Step step, const std::vector<std::string>& lines) {
    m_step = step;
    m_yes_no.reset();
    m_textbox.setText(lines);
}

void MoveLearnScene::askForget(const std::vector<std::string>& before) {
    std::vector<std::string> lines = before;
    lines.push_back("Skal en annen bevegelse glemmes for å gi plass til " + m_new_move->getName() + "?");
    ask(Step::AskForget, lines);
}

void MoveLearnScene::askStop() {
    ask(Step::AskStop, {"Slutte å lære " + m_new_move->getName() + "?"});
}

void MoveLearnScene::forget(int move_index) {
    Move& old_move = m_pokemon.getMove(move_index);
    const std::string old_name = old_move.getName();
    old_move = *m_new_move; // takes the old move's place in the list, with full PP

    const std::string name = m_pokemon.getName();
    say({"1, 2 og... Puff!",
         name + " glemte " + old_name + ".",
         "Og...",
         name + " lærte " + m_new_move->getName() + "!"});
}

void MoveLearnScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_done) return;

    using Key = sf::Keyboard::Key;
    const bool a_button = key->code == Key::Space || key->code == Key::Enter;
    const bool b_button = key->code == Key::LShift || key->code == Key::RShift;

    if (m_step == Step::ChooseMove) {
        constexpr int rows = 5; // four old moves + the new one
        if (key->code == Key::Up || key->code == Key::W) m_cursor = (m_cursor + rows - 1) % rows;
        else if (key->code == Key::Down || key->code == Key::S) m_cursor = (m_cursor + 1) % rows;
        else if (b_button || (a_button && m_cursor == rows - 1)) askStop();
        else if (a_button) forget(m_cursor + 1); // move index 0 is Struggle
        return;
    }

    // a question is on screen: the keys go to the JA/NEI box
    if (m_step != Step::Text && m_textbox.isLastPageTyped()) {
        const std::optional<bool> answer = m_yes_no.handleKey(key->code);
        if (!answer) return;

        if (m_step == Step::AskForget) {
            if (*answer) {
                m_step = Step::ChooseMove;
                m_cursor = 0;
            } else {
                askStop();
            }
        } else { // AskStop
            if (*answer) say({m_pokemon.getName() + " lærte ikke " + m_new_move->getName() + "."});
            else askForget({});
        }
        return;
    }

    if (a_button || b_button) m_textbox.advance();
}

SceneTransition MoveLearnScene::update(sf::Time dt) {
    if (m_done) return {SceneAction::Pop, nullptr};

    m_textbox.update(dt);
    m_textbox.setShowArrow(!(m_step != Step::Text && m_textbox.isLastPageTyped())); // the JA/NEI box takes the arrow's place

    if (m_step == Step::Text && m_textbox.isFinished()) startNextMove();
    return {SceneAction::None, nullptr};
}

void MoveLearnScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    if (m_step == Step::ChooseMove) {
        drawMoveList(target);
        return;
    }
    m_textbox.draw(target);
    if (m_step != Step::Text && m_textbox.isLastPageTyped()) m_yes_no.draw(target);
}

void MoveLearnScene::drawMoveList(sf::RenderTarget& target) const {
    drawNineSlice(target, m_panel_texture, panel_position, panel_size, panel_corner);

    const std::vector<Move> moves = m_pokemon.getMoves();
    for (int row = 0; row < 5; ++row) {
        const Move& move = row < 4 ? moves.at(static_cast<std::size_t>(row + 1)) : *m_new_move;
        const float gap = row == 4 ? new_move_gap : 0.f;
        const sf::Vector2f position = first_row + sf::Vector2f{0.f, row_height * static_cast<float>(row) + gap};
        drawGameText(target, m_font, m_shadow_font, utf8(move.getName()), position, list_text, list_shadow);
        if (row == m_cursor) {
            drawGameText(target, m_font, m_shadow_font, utf8("▶"), position - sf::Vector2f{9.f, 0.f}, list_text, list_shadow);
        }
    }

    // a line between the old moves and the new one
    sf::RectangleShape line({panel_size.x - 2.f * panel_corner, 1.f});
    line.setPosition(first_row + sf::Vector2f{-8.f, row_height * 4.f + 2.f});
    line.setFillColor(separator);
    target.draw(line);

    // the bottom box: what to do, and the highlighted move's type and PP
    sf::Sprite box(m_text_box_texture);
    box.setPosition(text_box_position);
    target.draw(box);

    const Move& selected = m_cursor < 4 ? moves.at(static_cast<std::size_t>(m_cursor + 1)) : *m_new_move;
    const std::string info = "Type/" + typeName(selected.getType()) + "   PP " +
                             std::to_string(selected.getCurrPP()) + "/" + std::to_string(selected.getMaxPP());
    drawGameText(target, m_font, m_shadow_font, utf8("Hvilket trekk skal glemmes?"), text_start, text_color, text_shadow);
    drawGameText(target, m_font, m_shadow_font, utf8(info), text_start + sf::Vector2f{0.f, 16.f}, text_color, text_shadow);
}
//claude: forget move done
