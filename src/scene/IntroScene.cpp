//claude: intro scene
#include "scene/IntroScene.h"
#include "scene/Overworld.h"
#include "scene/GameStart.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include "audio/Music.h" //claude: music

namespace {
    // lecture layout in the 240x160 view
    const sf::Vector2f platform_center{120.f, 99.f};
    const sf::Vector2f professor_hand{134.f, 69.f};     // where the ball is thrown from
    const sf::Vector2f pokemon_feet{170.f, 99.f};       // where the Pokemon lands

    // portraits are 64x96 with the feet at row 92
    const sf::Vector2f portrait_origin{32.f, 92.f};

    std::uint8_t toAlpha(float amount) {
        return static_cast<std::uint8_t>(std::clamp(amount, 0.f, 1.f) * 255.f);
    }

    sf::Vector2f lerp(sf::Vector2f a, sf::Vector2f b, float t) {
        return a + (b - a) * t;
    }

    // ball flight between two points, arcing upwards
    sf::Vector2f arc(sf::Vector2f from, sf::Vector2f to, float t) {
        sf::Vector2f position = lerp(from, to, t);
        position.y -= std::sin(t * 3.14159f) * 24.f;
        return position;
    }
}

IntroScene::IntroScene(GameFlags& flags, Party& party, Inventory& inventory, PCStorage& storage) : //claude: game flags, party (added party) //claude: inventory (added inventory) //claude: pc (added storage)
    m_flags{flags}, //claude: game flags
    m_party{party}, //claude: party
    m_inventory{inventory}, //claude: inventory
    m_storage{storage}, //claude: pc
    m_font{"assets/fonts/text.ttf"},
    m_shadow_font{"assets/fonts/text_shadow.ttf"},
    m_professor_texture{"assets/sprites/intro/professor.png"},
    m_marte_texture{"assets/sprites/players/marte/trainer_custom.png"},
    m_pokemon_texture{"assets/sprites/intro/pokemon.png"},
    m_ball_texture{"assets/sprites/intro/pokeball.png"},
    m_textbox{m_font, m_shadow_font}
{
    m_font.setSmooth(false);
    m_shadow_font.setSmooth(false);

    m_beats = {
        {BeatKind::FadeIn, 0.5f, {}},

        // basics screens
        {BeatKind::Basics, 0.f, {"KONTROLLER",
            "Knappene blir forklart i rekkefølge etter hvor viktige de er."}},
        {BeatKind::Basics, 0.f, {"KONTROLLER",
            "Piltastene eller WASD: Flytt Marte.",
            "Space eller Enter (A-knappen): Bekreft et valg, undersøk ting, snakk med folk og bla videre i tekst.",
            "Shift (B-knappen): Gå tilbake eller avbryt. Hold inne Shift for å løpe.", //claude: b button
            "Tab: Bytt antrekk."}},
        {BeatKind::Basics, 0.f, {"VELKOMMEN",
            "I verdenen du er på vei inn i, skal du ut på et stort eventyr, med deg selv som helten.",
            "Snakk med folk og undersøk ting overalt hvor du går, enten det er i byer, på veier eller i grotter. Samle informasjon og tips fra alle kilder."}},
        {BeatKind::Basics, 0.f, {"VELKOMMEN",
            "Nye veier åpner seg når du hjelper folk i nød, overvinner utfordringer og løser mysterier.",
            "Iblant blir du utfordret av andre og angrepet av ville skapninger. Vær modig og fortsett fremover."}},
        {BeatKind::Basics, 0.f, {"VELKOMMEN",
            "Gjennom eventyret håper vi at du møter alle slags folk og vokser som person. Det er vårt største mål.",
            "Trykk på A-knappen, og la eventyret ditt begynne!"}},
        {BeatKind::FadeOut, 0.4f, {}},

        // professor Wenneck's lecture
        {BeatKind::StartLecture, 0.f, {}},
        {BeatKind::FadeIn, 0.6f, {}},
        {BeatKind::Text, 0.f, {
            "Hei der! Godt å møte deg!",
            "Jeg har ikke sett deg her før…\nVelkommen til denne Pokémon-verdenen!",
            "Jeg er Thomas de Lange Wenneck, men du kan kalle meg for professor Wenneck."}},
        {BeatKind::Text, 0.f, {"Denne verdenen…"}},
        {BeatKind::Release, 0.9f, {}},
        {BeatKind::Text, 0.f, {
            "…er bebodd av små, finurlige dyr vi kaller for Pokémon!",
            "For noen er Pokémon kjæledyr.\nAndre bruker dem til å kjempe!",
            "Jeg?\nJeg studerer Pokémon som de utrolige dyrene de er."}},
        {BeatKind::Recall, 0.7f, {}},
        {BeatKind::SwapToMarte, 1.0f, {}},
        {BeatKind::Text, 0.f, {
            "Marte!",
            "Ditt helt egne Pokémon-eventyr begynner nå!",
            "Lykke til! :)"}},
        {BeatKind::Shrink, 1.0f, {}},
        {BeatKind::FadeOut, 0.8f, {}},
    };

    startBeat(0);
}

void IntroScene::startBeat(std::size_t index) {
    m_beat = index;
    m_timer = 0.f;
    if (m_beat >= m_beats.size()) {
        m_done = true;
        return;
    }

    const Beat& beat = m_beats[m_beat];
    if (beat.kind == BeatKind::Text) m_textbox.setText(beat.text);
}

float IntroScene::beatProgress() const {
    const Beat& beat = m_beats[m_beat];
    if (beat.duration <= 0.f) return 1.f;
    return std::clamp(m_timer / beat.duration, 0.f, 1.f);
}

void IntroScene::handleEvent(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key || m_done) return;
    //claude: intro on launch (M + F2 skips the intro: straight to the game start)
    if ((key->code == sf::Keyboard::Key::F2 || key->code == sf::Keyboard::Key::Num2) && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M)) { //claude: M + 2 skips too (F2 doesn't reach the game in most browsers / on Macs)
        m_done = true;
        return;
    }
    //claude: intro on launch done
    //claude: b button
    const bool a_button = key->code == sf::Keyboard::Key::Space || key->code == sf::Keyboard::Key::Enter;
    const bool b_button = key->code == sf::Keyboard::Key::LShift || key->code == sf::Keyboard::Key::RShift;
    if (!a_button && !b_button) return;

    const Beat& beat = m_beats[m_beat];
    if (beat.kind == BeatKind::Basics) {
        // B goes back to the previous basics screen (stays on the first one)
        if (a_button) startBeat(m_beat + 1);
        else if (m_beat > 0 && m_beats[m_beat - 1].kind == BeatKind::Basics) startBeat(m_beat - 1);
    }
    else if (beat.kind == BeatKind::Text) m_textbox.advance(); // like Fire Red, B also moves the text on
    //claude: b button done
}

SceneTransition IntroScene::update(sf::Time dt) {
    if (m_done) {
        return {SceneAction::Replace, std::make_unique<Overworld>(m_flags, m_party, m_inventory, m_storage, start_map, start_tile, start_facing)}; //claude: game flags (passes the flags on), party (passes the party on) //claude: inventory (passes the inventory on) //claude: pc (passes the storage on)
    }

    // cap dt so a slow frame doesn't skip an animation
    const float step = std::min(dt.asSeconds(), 1.f / 30.f);
    m_time += step;
    m_timer += step;

    const Beat& beat = m_beats[m_beat];
    const float p = beatProgress();
    bool finished = m_timer >= beat.duration;

    switch (beat.kind) {
        case BeatKind::FadeIn:
            m_black = 1.f - p;
            break;

        case BeatKind::FadeOut:
            m_black = p;
            break;

        case BeatKind::Basics:
            finished = false; // waits for A in handleEvent
            music::play("tutorial"); //claude: music
            break;

        case BeatKind::StartLecture:
            m_lecture = true;
            music::play("welcome"); //claude: music
            m_professor_alpha = 1.f;
            break;

        case BeatKind::Text:
            m_textbox.update(sf::seconds(step));
            finished = m_textbox.isFinished();
            break;

        case BeatKind::Release:
            // first half: the ball flies; second half: flash and the Pokemon grows in
            if (p < 0.5f) {
                m_ball_visible = true;
                m_ball_position = arc(professor_hand, pokemon_feet - sf::Vector2f(0.f, 8.f), p / 0.5f);
            } else {
                m_ball_visible = false;
                const float t = (p - 0.5f) / 0.5f;
                m_flash = 1.f - t;
                m_pokemon_scale = t;
            }
            break;

        case BeatKind::Recall:
            // first half: the Pokemon shrinks into the ball; second half: the ball flies back
            m_flash = 0.f;
            if (p < 0.5f) {
                m_pokemon_scale = 1.f - p / 0.5f;
                m_ball_visible = true;
                m_ball_position = pokemon_feet - sf::Vector2f(0.f, 8.f);
            } else {
                m_pokemon_scale = 0.f;
                m_ball_position = arc(pokemon_feet - sf::Vector2f(0.f, 8.f), professor_hand, (p - 0.5f) / 0.5f);
                m_ball_visible = p < 1.f;
            }
            break;

        case BeatKind::SwapToMarte:
            m_professor_alpha = std::max(0.f, 1.f - p * 2.f);
            m_marte_alpha = std::max(0.f, p * 2.f - 1.f);
            break;

        case BeatKind::Shrink:
            m_marte_scale = 1.f - p * 0.75f;
            break;
    }

    if (finished) startBeat(m_beat + 1);
    return {SceneAction::None, nullptr};
}

void IntroScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    if (m_lecture) {
        drawLecture(target);
        if (m_beat < m_beats.size() && m_beats[m_beat].kind == BeatKind::Text) m_textbox.draw(target);
    } else {
        // the basics screen being shown, or the last one while fading out
        std::size_t shown = std::min(m_beat, m_beats.size() - 1);
        while (shown > 0 && m_beats[shown].kind != BeatKind::Basics) --shown;
        if (m_beats[shown].kind != BeatKind::Basics) {
            // still on the opening fade: show the first basics screen
            while (shown < m_beats.size() && m_beats[shown].kind != BeatKind::Basics) ++shown;
        }
        if (shown < m_beats.size()) drawBasics(target, m_beats[shown]);
    }

    if (m_black > 0.f) {
        sf::RectangleShape black({240.f, 160.f});
        black.setFillColor(sf::Color(0, 0, 0, toAlpha(m_black)));
        target.draw(black);
    }
}

void IntroScene::drawBasics(sf::RenderTarget& target, const Beat& beat) const {
    sf::RectangleShape background({240.f, 160.f});
    background.setFillColor(sf::Color(48, 104, 184));
    target.draw(background);

    // title bar
    sf::RectangleShape title_bar({232.f, 18.f});
    title_bar.setPosition({4.f, 4.f});
    title_bar.setFillColor(sf::Color(248, 248, 248));
    title_bar.setOutlineThickness(-1.f);
    title_bar.setOutlineColor(sf::Color(24, 64, 128));
    target.draw(title_bar);
    if (!beat.text.empty()) {
        const sf::String title = sf::String::fromUtf8(beat.text[0].begin(), beat.text[0].end());
        drawGameText(target, m_font, m_shadow_font, title, {10.f, 5.f});
    }

    // text panel
    sf::RectangleShape panel({232.f, 130.f});
    panel.setPosition({4.f, 26.f});
    panel.setFillColor(sf::Color(232, 244, 248));
    panel.setOutlineThickness(-1.f);
    panel.setOutlineColor(sf::Color(24, 64, 128));
    target.draw(panel);

    constexpr float line_height = 14.f;
    constexpr float paragraph_gap = 6.f;
    float y = 29.f;
    for (std::size_t i = 1; i < beat.text.size(); ++i) {
        const sf::String paragraph = sf::String::fromUtf8(beat.text[i].begin(), beat.text[i].end());
        for (const sf::String& line : wrapText(m_font, paragraph, 212.f)) {
            drawGameText(target, m_font, m_shadow_font, line, {12.f, y});
            y += line_height;
        }
        y += paragraph_gap;
    }

    drawNextArrow(target, {222.f, 145.f}, m_time);
}

void IntroScene::drawLecture(sf::RenderTarget& target) const {
    // background: dark teal at the top fading into a pale floor
    const sf::Color top(72, 152, 136);
    const sf::Color floor(216, 240, 232);
    sf::VertexArray gradient(sf::PrimitiveType::TriangleStrip, 4);
    gradient[0] = sf::Vertex{{0.f, 0.f}, top};
    gradient[1] = sf::Vertex{{240.f, 0.f}, top};
    gradient[2] = sf::Vertex{{0.f, 72.f}, floor};
    gradient[3] = sf::Vertex{{240.f, 72.f}, floor};
    target.draw(gradient);

    sf::RectangleShape floor_rect({240.f, 88.f});
    floor_rect.setPosition({0.f, 72.f});
    floor_rect.setFillColor(floor);
    target.draw(floor_rect);

    // platform: a dark ellipse with a lighter one on top
    sf::CircleShape platform(1.f, 48);
    platform.setOrigin({1.f, 1.f});
    platform.setPosition(platform_center);
    platform.setScale({54.f, 11.f});
    platform.setFillColor(sf::Color(136, 192, 168));
    target.draw(platform);
    platform.setScale({52.f, 9.f});
    platform.setFillColor(sf::Color(176, 224, 200));
    target.draw(platform);

    if (m_professor_alpha > 0.f) {
        sf::Sprite professor(m_professor_texture);
        professor.setOrigin(portrait_origin);
        professor.setPosition(platform_center);
        professor.setColor(sf::Color(255, 255, 255, toAlpha(m_professor_alpha)));
        target.draw(professor);
    }

    if (m_pokemon_scale > 0.f) {
        sf::Sprite pokemon(m_pokemon_texture);
        pokemon.setOrigin({32.f, 52.f}); // 64x64 Fire Red front sprite, feet at row 52
        pokemon.setPosition(pokemon_feet);
        pokemon.setScale({m_pokemon_scale, m_pokemon_scale});
        target.draw(pokemon);
    }

    if (m_flash > 0.f) {
        const float radius = 4.f + (1.f - m_flash) * 20.f;
        sf::CircleShape flash(radius);
        flash.setOrigin({radius, radius});
        flash.setPosition(pokemon_feet - sf::Vector2f(0.f, 12.f));
        flash.setFillColor(sf::Color(255, 255, 255, toAlpha(m_flash)));
        target.draw(flash);
    }

    if (m_ball_visible) {
        sf::Sprite ball(m_ball_texture);
        ball.setOrigin({5.f, 5.f});
        ball.setPosition({std::round(m_ball_position.x), std::round(m_ball_position.y)});
        target.draw(ball);
    }

    if (m_marte_alpha > 0.f) {
        sf::Sprite marte(m_marte_texture);
        marte.setOrigin(portrait_origin);
        marte.setPosition(platform_center);
        marte.setScale({m_marte_scale, m_marte_scale});
        marte.setColor(sf::Color(255, 255, 255, toAlpha(m_marte_alpha)));
        target.draw(marte);
    }
}
//claude: intro scene done
