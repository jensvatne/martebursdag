//claude: text box
#pragma once
#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// draws one line of text Fire Red style: the shadow font underneath, the main font on top
void drawGameText(sf::RenderTarget& target, const sf::Font& font, const sf::Font& shadow_font,
                  const sf::String& text, sf::Vector2f position,
                  sf::Color color = sf::Color(96, 96, 96), sf::Color shadow_color = sf::Color(208, 208, 200));

// splits text into lines no wider than max_width; '\n' forces a new line
std::vector<sf::String> wrapText(const sf::Font& font, const sf::String& text, float max_width);

// the red "press A" arrow, bobbing up and down with the time given
void drawNextArrow(sf::RenderTarget& target, sf::Vector2f position, float time);

//claude: battle scene
// how a text box looks; the defaults are the overworld box
struct TextBoxStyle {
    const sf::Texture* box = nullptr;               // box art; nullptr = the overworld text box
    sf::Vector2f box_position{5.f, 118.f};
    sf::Vector2f text_start{15.f, 123.f};
    float max_width = 200.f;                        // word-wrap width
    sf::Color text_color{96, 96, 96};
    sf::Color shadow_color{208, 208, 200};
};
//claude: battle scene done

// Fire Red-style text box at the bottom of the 240x160 screen.
// Each paragraph is word-wrapped and shown two lines at a time, typed out letter by letter.
class TextBox {
    public:
        TextBox(const sf::Font& font, const sf::Font& shadow_font);

        void setText(const std::vector<std::string>& paragraphs); // UTF-8 text, each paragraph starts a new page
        void advance();                 // the A button: finish typing the page, or go to the next page
        void update(sf::Time dt);
        void draw(sf::RenderTarget& target) const;
        bool isFinished() const;        // true once the last page has been dismissed
        void setStyle(const TextBoxStyle& style); // call before setText (wrapping uses the style's width) //claude: battle scene
        //claude: yes no box
        bool isLastPageTyped() const;   // the last page is fully shown and waiting for A
        void setShowArrow(bool show);   // hide the red arrow (while a question waits for an answer)
        //claude: yes no box done

    private:
        bool isPageTyped() const;

        const sf::Font& m_font;
        const sf::Font& m_shadow_font;
        std::vector<std::vector<sf::String>> m_pages;   // each page: up to two lines
        std::size_t m_page = 0;
        float m_typed = 0.f;            // characters typed so far on this page
        float m_time = 0.f;             // for the arrow bob
        bool m_finished = true;
        TextBoxStyle m_style; //claude: battle scene
        bool m_show_arrow = true; //claude: yes no box

        static constexpr float chars_per_second = 40.f;
        static constexpr float line_height = 16.f;
};
//claude: text box done
