//claude: text box
#include "ui/TextBox.h"
#include <algorithm>
#include <cmath>

namespace {
    // box geometry in the 240x160 view; the box art is Fire Red's (230x42, cut from the lecture rip)
    // (now in TextBoxStyle, so other boxes like the battle one can change it) //claude: battle scene

    float textWidth(const sf::Font& font, const sf::String& text) {
        sf::Text measure(font, text, 12);
        return measure.getLocalBounds().size.x;
    }

    // loaded once, the first time a box or arrow is drawn
    const sf::Texture& boxTexture() {
        static const sf::Texture texture{"assets/sprites/ui/text_box.png"};
        return texture;
    }

    const sf::Texture& arrowTexture() {
        static const sf::Texture texture{"assets/sprites/ui/next_arrow.png"};
        return texture;
    }
}

void drawGameText(sf::RenderTarget& target, const sf::Font& font, const sf::Font& shadow_font,
                  const sf::String& text, sf::Vector2f position, sf::Color color, sf::Color shadow_color) {
    position = {std::round(position.x), std::round(position.y)};

    sf::Text shadow(shadow_font, text, 12);
    shadow.setFillColor(shadow_color);
    shadow.setPosition(position);
    target.draw(shadow);

    sf::Text main(font, text, 12);
    main.setFillColor(color);
    main.setPosition(position);
    target.draw(main);
}

std::vector<sf::String> wrapText(const sf::Font& font, const sf::String& text, float max_width) {
    std::vector<sf::String> lines;
    const std::u32string all = text.toUtf32();

    std::size_t segment_start = 0;
    while (segment_start <= all.size()) {
        std::size_t segment_end = all.find(U'\n', segment_start);
        if (segment_end == std::u32string::npos) segment_end = all.size();
        const std::u32string segment = all.substr(segment_start, segment_end - segment_start);

        // greedy word wrap of one forced line
        std::u32string current;
        std::size_t word_start = 0;
        while (word_start <= segment.size()) {
            std::size_t word_end = segment.find(U' ', word_start);
            if (word_end == std::u32string::npos) word_end = segment.size();
            const std::u32string word = segment.substr(word_start, word_end - word_start);

            const std::u32string candidate = current.empty() ? word : current + U' ' + word;
            if (!current.empty() && textWidth(font, sf::String(candidate)) > max_width) {
                lines.emplace_back(current);
                current = word;
            } else {
                current = candidate;
            }
            word_start = word_end + 1;
        }
        lines.emplace_back(current);
        segment_start = segment_end + 1;
    }
    return lines;
}

void drawNextArrow(sf::RenderTarget& target, sf::Vector2f position, float time) {
    // Fire Red bobs the arrow down 0, 1, 2, 1 pixels
    static constexpr float bob_steps[4] = {0.f, 1.f, 2.f, 1.f};
    const float bob = bob_steps[static_cast<int>(time * 6.f) % 4];

    sf::Sprite arrow(arrowTexture());
    arrow.setPosition({std::round(position.x), std::round(position.y) + bob});
    target.draw(arrow);
}

TextBox::TextBox(const sf::Font& font, const sf::Font& shadow_font) :
    m_font(font),
    m_shadow_font(shadow_font)
{
}

void TextBox::setText(const std::vector<std::string>& paragraphs) {
    m_pages.clear();
    for (const std::string& paragraph : paragraphs) {
        const sf::String text = sf::String::fromUtf8(paragraph.begin(), paragraph.end());
        const std::vector<sf::String> lines = wrapText(m_font, text, m_style.max_width); //claude: battle scene (width from the style)
        for (std::size_t i = 0; i < lines.size(); i += 2) {
            std::vector<sf::String> page{lines[i]};
            if (i + 1 < lines.size()) page.push_back(lines[i + 1]);
            m_pages.push_back(page);
        }
    }
    m_page = 0;
    m_typed = 0.f;
    m_finished = m_pages.empty();
}

bool TextBox::isPageTyped() const {
    if (m_finished) return true;
    std::size_t total = 0;
    for (const sf::String& line : m_pages[m_page]) total += line.getSize();
    return m_typed >= static_cast<float>(total);
}

void TextBox::advance() {
    if (m_finished) return;

    if (!isPageTyped()) {
        m_typed = 1e9f; // show the whole page at once
        return;
    }
    ++m_page;
    m_typed = 0.f;
    if (m_page >= m_pages.size()) m_finished = true;
}

void TextBox::update(sf::Time dt) {
    m_time += dt.asSeconds();
    if (!m_finished && !isPageTyped()) m_typed += dt.asSeconds() * chars_per_second;
}

bool TextBox::isFinished() const {
    return m_finished;
}

//claude: battle scene
void TextBox::setStyle(const TextBoxStyle& style) {
    m_style = style;
}
//claude: battle scene done

//claude: yes no box
bool TextBox::isLastPageTyped() const {
    return !m_finished && m_page + 1 == m_pages.size() && isPageTyped();
}

void TextBox::setShowArrow(bool show) {
    m_show_arrow = show;
}
//claude: yes no box done

void TextBox::draw(sf::RenderTarget& target) const {
    if (m_finished) return;

    sf::Sprite box(m_style.box != nullptr ? *m_style.box : boxTexture()); //claude: battle scene (box art from the style)
    box.setPosition(m_style.box_position); //claude: battle scene
    target.draw(box);
    const sf::Vector2f text_start = m_style.text_start; //claude: battle scene

    // typed part of each line
    std::size_t remaining = static_cast<std::size_t>(m_typed);
    const std::vector<sf::String>& page = m_pages[m_page];
    for (std::size_t i = 0; i < page.size(); ++i) {
        const std::size_t count = std::min(remaining, page[i].getSize());
        remaining -= count;
        drawGameText(target, m_font, m_shadow_font, page[i].substring(0, count),
                     {text_start.x, text_start.y + line_height * static_cast<float>(i)}, m_style.text_color, m_style.shadow_color); //claude: battle scene (colours from the style)
    }

    // like Fire Red, the arrow sits right after the last character of the page
    if (m_show_arrow && isPageTyped() && !page.empty()) { //claude: yes no box (can be hidden)
        const float last_line_y = text_start.y + line_height * static_cast<float>(page.size() - 1);
        drawNextArrow(target, {text_start.x + textWidth(m_font, page.back()) + 2.f, last_line_y + 4.f}, m_time);
    }
}
//claude: text box done
