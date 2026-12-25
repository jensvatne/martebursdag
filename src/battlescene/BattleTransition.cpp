//claude: battle transition
#include "battlescene/BattleTransition.h"
#include <algorithm>
#include "battlescene/BattleScene.h" //claude: music
#include "audio/Music.h" //claude: music

namespace {
    constexpr float flash_time = 0.1f;   // one half of a flash (on or off)
    constexpr int flash_count = 3;
    constexpr float flashes_end = flash_time * 2 * flash_count;
    constexpr int bar_count = 10;        // 16 px tall bars over the 160 px screen
    constexpr float bar_slide = 0.35f;   // seconds one bar takes to cross the screen
    constexpr float bar_stagger = 0.04f; // delay between one bar and the next
    constexpr float wipe_end = flashes_end + bar_slide + bar_stagger * (bar_count - 1);
    constexpr float hold_black = 0.1f;   // stays black a moment before the battle appears
}

BattleTransitionScene::BattleTransitionScene(std::unique_ptr<IScene> battle)
    : m_battle(std::move(battle)) {
    //claude: music (the battle song starts with the flashes, like Fire Red)
    if (auto* scene = dynamic_cast<BattleScene*>(m_battle.get())) music::playNow(scene->music());
    //claude: music done
}

SceneTransition BattleTransitionScene::update(sf::Time dt) {
    m_timer += std::min(dt.asSeconds(), 1.f / 30.f);
    if (m_timer >= wipe_end + hold_black) return {SceneAction::Replace, std::move(m_battle)};
    return {SceneAction::None, nullptr};
}

void BattleTransitionScene::draw(sf::RenderTarget& target) const {
    target.setView(sf::View(sf::FloatRect({0.f, 0.f}, {240.f, 160.f})));

    if (m_timer < flashes_end) {
        // flashes: white on, off, on, off...
        const bool on = static_cast<int>(m_timer / flash_time) % 2 == 0;
        if (!on) return;
        sf::RectangleShape flash({240.f, 160.f});
        flash.setFillColor(sf::Color(248, 248, 248, 200));
        target.draw(flash);
        return;
    }

    // wipe: even bars come in from the left, odd ones from the right
    const float t = m_timer - flashes_end;
    for (int i = 0; i < bar_count; i++) {
        const float progress = std::clamp((t - bar_stagger * i) / bar_slide, 0.f, 1.f);
        if (progress <= 0.f) continue;
        const float width = 240.f * progress;
        sf::RectangleShape bar({width, 16.f});
        bar.setPosition({(i % 2 == 0) ? 0.f : 240.f - width, 16.f * i});
        bar.setFillColor(sf::Color::Black);
        target.draw(bar);
    }
}
//claude: battle transition done
