//claude: party screen
#include "ui/MenuBox.h"
#include <algorithm>

namespace {
    const sf::Texture& boxTexture() {
        static const sf::Texture texture{"assets/sprites/ui/yes_no_box.png"};
        return texture;
    }

    // the yes/no box is 48x42: 16x14 corners, the middle 16x14 is stretched
    constexpr int corner_w = 16;
    constexpr int corner_h = 14;
}

void drawMenuBox(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size) {
    const sf::Texture& texture = boxTexture();
    const int tex_w = static_cast<int>(texture.getSize().x);
    const int tex_h = static_cast<int>(texture.getSize().y);
    const int mid_w = tex_w - 2 * corner_w;
    const int mid_h = tex_h - 2 * corner_h;

    // source columns/rows (x, width) and where they go
    const int src_x[3] = {0, corner_w, tex_w - corner_w};
    const int src_w[3] = {corner_w, mid_w, corner_w};
    const int src_y[3] = {0, corner_h, tex_h - corner_h};
    const int src_h[3] = {corner_h, mid_h, corner_h};
    const float inner_w = std::max(size.x - 2.f * corner_w, 0.f);
    const float inner_h = std::max(size.y - 2.f * corner_h, 0.f);
    const float dst_x[3] = {0.f, static_cast<float>(corner_w), corner_w + inner_w};
    const float dst_w[3] = {static_cast<float>(corner_w), inner_w, static_cast<float>(corner_w)};
    const float dst_y[3] = {0.f, static_cast<float>(corner_h), corner_h + inner_h};
    const float dst_h[3] = {static_cast<float>(corner_h), inner_h, static_cast<float>(corner_h)};

    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            if (dst_w[col] <= 0.f || dst_h[row] <= 0.f) continue;
            sf::Sprite piece(texture, sf::IntRect({src_x[col], src_y[row]}, {src_w[col], src_h[row]}));
            piece.setPosition(position + sf::Vector2f{dst_x[col], dst_y[row]});
            piece.setScale({dst_w[col] / src_w[col], dst_h[row] / src_h[row]});
            target.draw(piece);
        }
    }
}
//claude: party screen done
