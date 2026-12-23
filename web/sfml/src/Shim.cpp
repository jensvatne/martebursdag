//claude: web port
// Implementation of the small SFML stand-in (web/sfml/include/SFML/Graphics.hpp) on SDL2, FreeType and stb_image.
// Text layout and glyph loading follow SFML 3.0.2's Text.cpp/Font.cpp, so text lands on the same pixels.
#include <SFML/Graphics.hpp>

#include <SDL.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_GLYPH_H

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#include "stb_image.h"
#ifndef __EMSCRIPTEN__
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#endif

#include <cmath>
#include <deque>
#include <iostream>

namespace {
SDL_Window* g_window = nullptr;
SDL_Renderer* g_renderer = nullptr;
std::array<bool, sf::Keyboard::KeyCount> g_keys{};
} // namespace

namespace sf {

// ---------------------------------------------------------------- String / Transform

std::u8string String::toUtf8() const {
    std::u8string out;
    for (char32_t c : m_string) {
        if (c < 0x80) out += static_cast<char8_t>(c);
        else if (c < 0x800) { out += static_cast<char8_t>(0xC0 | (c >> 6)); out += static_cast<char8_t>(0x80 | (c & 0x3F)); }
        else if (c < 0x10000) { out += static_cast<char8_t>(0xE0 | (c >> 12)); out += static_cast<char8_t>(0x80 | ((c >> 6) & 0x3F)); out += static_cast<char8_t>(0x80 | (c & 0x3F)); }
        else { out += static_cast<char8_t>(0xF0 | (c >> 18)); out += static_cast<char8_t>(0x80 | ((c >> 12) & 0x3F)); out += static_cast<char8_t>(0x80 | ((c >> 6) & 0x3F)); out += static_cast<char8_t>(0x80 | (c & 0x3F)); }
    }
    return out;
}

Transform& Transform::rotate(Angle angle) {
    const float rad = angle.asRadians();
    const float c = std::cos(rad), s = std::sin(rad);
    return combine(Transform(c, -s, 0, s, c, 0, 0, 0, 1));
}

// ---------------------------------------------------------------- Texture

struct Texture::Impl {
    unsigned int width = 0;
    unsigned int height = 0;
    std::vector<std::uint8_t> pixels;   // RGBA
    SDL_Texture* gpu = nullptr;
    bool dirty = true;
    ~Impl() { if (gpu && g_renderer) SDL_DestroyTexture(gpu); }

    SDL_Texture* upload() {
        if (!g_renderer) return nullptr;
        if (gpu && dirty) {
            int w = 0, h = 0;
            SDL_QueryTexture(gpu, nullptr, nullptr, &w, &h);
            if (static_cast<unsigned int>(w) != width || static_cast<unsigned int>(h) != height) { SDL_DestroyTexture(gpu); gpu = nullptr; }
        }
        if (!gpu) {
            gpu = SDL_CreateTexture(g_renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, static_cast<int>(width), static_cast<int>(height));
            if (!gpu) return nullptr;
            SDL_SetTextureBlendMode(gpu, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(gpu, SDL_ScaleModeNearest);
            dirty = true;
        }
        if (dirty) {
            SDL_UpdateTexture(gpu, nullptr, pixels.data(), static_cast<int>(width * 4));
            dirty = false;
        }
        return gpu;
    }
};

Texture::Texture(const std::filesystem::path& path, bool sRgb) {
    if (!loadFromFile(path, sRgb)) throw std::runtime_error("Failed to load texture " + path.string());
}

bool Texture::loadFromFile(const std::filesystem::path& path, bool, const IntRect&) {
    int w = 0, h = 0, channels = 0;
    unsigned char* data = stbi_load(path.string().c_str(), &w, &h, &channels, 4);
    if (!data) {
        std::cerr << "Failed to load image\n    Provided path: " << path.string() << "\n    Reason: " << stbi_failure_reason() << std::endl;
        return false;
    }
    auto impl = std::make_shared<Impl>();
    impl->width = static_cast<unsigned int>(w);
    impl->height = static_cast<unsigned int>(h);
    impl->pixels.assign(data, data + static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4);
    stbi_image_free(data);
    m_impl = std::move(impl);
    return true;
}

Vector2u Texture::getSize() const { return m_impl ? Vector2u(m_impl->width, m_impl->height) : Vector2u(); }
void Texture::setSmooth(bool) {}   // the game always turns smoothing off; textures are always drawn pixel-sharp
bool Texture::isSmooth() const { return false; }

// ---------------------------------------------------------------- RenderTarget

void RenderTarget::clear(Color color) {
    SDL_SetRenderDrawColor(g_renderer, color.r, color.g, color.b, color.a);
    SDL_RenderClear(g_renderer);
}

void RenderTarget::draw(const Vertex* vertices, std::size_t count, PrimitiveType type, const RenderStates& states) {
    if (!g_renderer || count == 0) return;

    // world -> window pixels: the states' transform, then the view (the view always fills the whole window here)
    const Vector2u size = getSize();
    const Vector2f view_size = m_view.getSize();
    const Vector2f view_corner = m_view.getCenter() - view_size / 2.f;
    const float sx = static_cast<float>(size.x) / view_size.x;
    const float sy = static_cast<float>(size.y) / view_size.y;
    auto toWindow = [&](Vector2f p) {
        const Vector2f world = states.transform.transformPoint(p);
        return SDL_FPoint{(world.x - view_corner.x) * sx, (world.y - view_corner.y) * sy};
    };

    if (type == PrimitiveType::Points || type == PrimitiveType::Lines || type == PrimitiveType::LineStrip) {
        SDL_SetRenderDrawBlendMode(g_renderer, SDL_BLENDMODE_BLEND);
        if (type == PrimitiveType::Points) {
            for (std::size_t i = 0; i < count; ++i) {
                const SDL_FPoint p = toWindow(vertices[i].position);
                SDL_SetRenderDrawColor(g_renderer, vertices[i].color.r, vertices[i].color.g, vertices[i].color.b, vertices[i].color.a);
                SDL_RenderDrawPointF(g_renderer, p.x, p.y);
            }
            return;
        }
        const std::size_t step = type == PrimitiveType::Lines ? 2 : 1;
        for (std::size_t i = 0; i + 1 < count; i += step) {
            const SDL_FPoint a = toWindow(vertices[i].position), b = toWindow(vertices[i + 1].position);
            SDL_SetRenderDrawColor(g_renderer, vertices[i].color.r, vertices[i].color.g, vertices[i].color.b, vertices[i].color.a);
            SDL_RenderDrawLineF(g_renderer, a.x, a.y, b.x, b.y);
        }
        return;
    }

    SDL_Texture* texture = nullptr;
    Vector2f tex_size{1.f, 1.f};
    if (states.texture && states.texture->m_impl) {
        texture = states.texture->m_impl->upload();
        tex_size = Vector2f(states.texture->getSize());
    }

    std::vector<SDL_Vertex> out(count);
    for (std::size_t i = 0; i < count; ++i) {
        const Vertex& v = vertices[i];
        out[i].position = toWindow(v.position);
        out[i].color = SDL_Color{v.color.r, v.color.g, v.color.b, v.color.a};
        out[i].tex_coord = SDL_FPoint{v.texCoords.x / tex_size.x, v.texCoords.y / tex_size.y};
    }

    std::vector<int> indices;
    if (type == PrimitiveType::TriangleStrip) {
        for (std::size_t i = 0; i + 2 < count; ++i) { indices.push_back(static_cast<int>(i)); indices.push_back(static_cast<int>(i + 1)); indices.push_back(static_cast<int>(i + 2)); }
    } else if (type == PrimitiveType::TriangleFan) {
        for (std::size_t i = 1; i + 1 < count; ++i) { indices.push_back(0); indices.push_back(static_cast<int>(i)); indices.push_back(static_cast<int>(i + 1)); }
    }
    if (type == PrimitiveType::Triangles) {
        SDL_RenderGeometry(g_renderer, texture, out.data(), static_cast<int>(count - count % 3), nullptr, 0);
    } else if (!indices.empty()) {
        SDL_RenderGeometry(g_renderer, texture, out.data(), static_cast<int>(count), indices.data(), static_cast<int>(indices.size()));
    }
}

// ---------------------------------------------------------------- VertexArray / Sprite / Shapes

FloatRect VertexArray::getBounds() const {
    if (m_vertices.empty()) return {};
    float l = m_vertices[0].position.x, t = m_vertices[0].position.y, r = l, b = t;
    for (const Vertex& v : m_vertices) { l = std::min(l, v.position.x); r = std::max(r, v.position.x); t = std::min(t, v.position.y); b = std::max(b, v.position.y); }
    return FloatRect({l, t}, {r - l, b - t});
}

void VertexArray::draw(RenderTarget& target, RenderStates states) const {
    if (!m_vertices.empty()) target.draw(m_vertices.data(), m_vertices.size(), m_type, states);
}

namespace {
FloatRect transformRect(const Transform& t, const FloatRect& r) {
    const Vector2f pts[4] = {t * r.position, t * Vector2f(r.position.x + r.size.x, r.position.y),
                             t * Vector2f(r.position.x, r.position.y + r.size.y), t * (r.position + r.size)};
    float l = pts[0].x, top = pts[0].y, right = l, bottom = top;
    for (const Vector2f& p : pts) { l = std::min(l, p.x); right = std::max(right, p.x); top = std::min(top, p.y); bottom = std::max(bottom, p.y); }
    return FloatRect({l, top}, {right - l, bottom - top});
}
} // namespace

FloatRect Sprite::getGlobalBounds() const { return transformRect(getTransform(), getLocalBounds()); }

void Sprite::draw(RenderTarget& target, RenderStates states) const {
    const FloatRect bounds = getLocalBounds();
    const float left = static_cast<float>(m_rect.position.x), top = static_cast<float>(m_rect.position.y);
    const float right = left + static_cast<float>(m_rect.size.x), bottom = top + static_cast<float>(m_rect.size.y);
    const Vertex vertices[4] = {
        {{0.f, 0.f}, m_color, {left, top}},
        {{0.f, bounds.size.y}, m_color, {left, bottom}},
        {{bounds.size.x, 0.f}, m_color, {right, top}},
        {bounds.size, m_color, {right, bottom}},
    };
    states.transform *= getTransform();
    states.texture = m_texture;
    target.draw(vertices, 4, PrimitiveType::TriangleStrip, states);
}

Vector2f CircleShape::getPoint(std::size_t index) const {
    const float angle = (static_cast<float>(index) / static_cast<float>(m_count) * 360.f - 90.f) * 3.14159265358979f / 180.f;
    return {m_radius + m_radius * std::cos(angle), m_radius + m_radius * std::sin(angle)};
}

FloatRect Shape::getLocalBounds() const {
    const std::size_t count = getPointCount();
    if (count == 0) return {};
    Vector2f p = getPoint(0);
    float l = p.x, t = p.y, r = p.x, b = p.y;
    for (std::size_t i = 1; i < count; ++i) { p = getPoint(i); l = std::min(l, p.x); r = std::max(r, p.x); t = std::min(t, p.y); b = std::max(b, p.y); }
    const float o = std::max(m_thickness, 0.f);
    return FloatRect({l - o, t - o}, {r - l + 2 * o, b - t + 2 * o});
}

FloatRect Shape::getGlobalBounds() const { return transformRect(getTransform(), getLocalBounds()); }

void Shape::draw(RenderTarget& target, RenderStates states) const {
    const std::size_t count = getPointCount();
    if (count < 3) return;
    states.transform *= getTransform();
    states.texture = nullptr;

    std::vector<Vector2f> points(count);
    float l = 0, t = 0, r = 0, b = 0;
    for (std::size_t i = 0; i < count; ++i) {
        points[i] = getPoint(i);
        if (i == 0) { l = r = points[i].x; t = b = points[i].y; }
        l = std::min(l, points[i].x); r = std::max(r, points[i].x); t = std::min(t, points[i].y); b = std::max(b, points[i].y);
    }
    const Vector2f center{(l + r) / 2.f, (t + b) / 2.f};

    // fill: a fan around the centre, like SFML
    std::vector<Vertex> fill;
    fill.push_back({center, m_fill, {}});
    for (const Vector2f& p : points) fill.push_back({p, m_fill, {}});
    fill.push_back({points[0], m_fill, {}});
    target.draw(fill.data(), fill.size(), PrimitiveType::TriangleFan, states);

    if (m_thickness == 0.f) return;
    // outline: SFML's Shape::updateOutline
    auto normal = [](Vector2f a, Vector2f c) {
        Vector2f n{a.y - c.y, c.x - a.x};
        const float len = std::sqrt(n.x * n.x + n.y * n.y);
        return len != 0.f ? n / len : n;
    };
    std::vector<Vertex> outline;
    for (std::size_t i = 0; i <= count; ++i) {
        const std::size_t index = i % count;
        const Vector2f p0 = points[(index + count - 1) % count], p1 = points[index], p2 = points[(index + 1) % count];
        Vector2f n1 = normal(p0, p1), n2 = normal(p1, p2);
        if (n1.dot(center - p1) > 0) n1 = -n1;
        if (n2.dot(center - p1) > 0) n2 = -n2;
        const float factor = 1.f + (n1.x * n2.x + n1.y * n2.y);
        const Vector2f n = (n1 + n2) / factor;
        outline.push_back({p1, m_outline, {}});
        outline.push_back({p1 + n * m_thickness, m_outline, {}});
    }
    target.draw(outline.data(), outline.size(), PrimitiveType::TriangleStrip, states);
}

// ---------------------------------------------------------------- Font

namespace {
FT_Library freetype() {
    static FT_Library library = [] { FT_Library l = nullptr; FT_Init_FreeType(&l); return l; }();
    return library;
}
} // namespace

struct Font::Impl {
    struct Row { unsigned int top, width, height; };
    struct Page {
        std::map<std::uint32_t, Glyph> glyphs;
        Texture texture;
        std::vector<Row> rows;
        unsigned int next_row = 3;
    };
    FT_Face face = nullptr;
    std::map<unsigned int, Page> pages;
    ~Impl() { if (face) FT_Done_Face(face); }

    bool setSize(unsigned int size) {
        if (face->size->metrics.x_ppem == size) return true;
        return FT_Set_Pixel_Sizes(face, 0, size) == 0;
    }

    Page& page(unsigned int size) {
        Page& p = pages[size];
        if (!p.texture.m_impl) {
            p.texture.m_impl = std::make_shared<Texture::Impl>();
            p.texture.m_impl->width = 128;
            p.texture.m_impl->height = 128;
            p.texture.m_impl->pixels.assign(128 * 128 * 4, 0);
            for (std::size_t i = 0; i < p.texture.m_impl->pixels.size(); i += 4) { p.texture.m_impl->pixels[i] = 255; p.texture.m_impl->pixels[i + 1] = 255; p.texture.m_impl->pixels[i + 2] = 255; }
        }
        return p;
    }

    // simple shelf packing (where a glyph sits in the atlas doesn't change how it looks)
    IntRect place(Page& p, Vector2u size) {
        Texture::Impl& tex = *p.texture.m_impl;
        for (Row& row : p.rows) {
            if (row.height >= size.y && row.height <= size.y + size.y / 5 && row.width + size.x <= tex.width) {
                const IntRect rect({static_cast<int>(row.width), static_cast<int>(row.top)}, Vector2i(size));
                row.width += size.x;
                return rect;
            }
        }
        const unsigned int height = size.y + size.y / 10;
        while (p.next_row + height > tex.height) {
            tex.pixels.resize(static_cast<std::size_t>(tex.width) * tex.height * 2 * 4, 0);
            for (std::size_t i = static_cast<std::size_t>(tex.width) * tex.height * 4; i < tex.pixels.size(); i += 4) { tex.pixels[i] = 255; tex.pixels[i + 1] = 255; tex.pixels[i + 2] = 255; }
            tex.height *= 2;
            tex.dirty = true;
        }
        p.rows.push_back({p.next_row, size.x, height});
        const IntRect rect({0, static_cast<int>(p.next_row)}, Vector2i(size));
        p.next_row += height;
        return rect;
    }

    Glyph load(std::uint32_t codePoint, unsigned int size) {
        Glyph glyph;
        if (!setSize(size)) return glyph;
        if (FT_Load_Char(face, codePoint, FT_LOAD_TARGET_NORMAL | FT_LOAD_FORCE_AUTOHINT) != 0) return glyph;
        FT_Glyph desc = nullptr;
        if (FT_Get_Glyph(face->glyph, &desc) != 0) return glyph;
        FT_Glyph_To_Bitmap(&desc, FT_RENDER_MODE_NORMAL, nullptr, 1);
        auto* bitmapGlyph = reinterpret_cast<FT_BitmapGlyph>(desc);
        FT_Bitmap& bitmap = bitmapGlyph->bitmap;

        glyph.advance = static_cast<float>(bitmapGlyph->root.advance.x >> 16);
        glyph.lsbDelta = static_cast<int>(face->glyph->lsb_delta);
        glyph.rsbDelta = static_cast<int>(face->glyph->rsb_delta);

        Vector2u bsize(bitmap.width, bitmap.rows);
        if (bsize.x > 0 && bsize.y > 0) {
            const unsigned int padding = 2;
            Page& p = page(size);
            glyph.textureRect = place(p, bsize + Vector2u(2 * padding, 2 * padding));
            glyph.textureRect.position += Vector2i(padding, padding);
            glyph.textureRect.size -= Vector2i(2 * padding, 2 * padding);
            glyph.bounds.position = Vector2f(Vector2i(bitmapGlyph->left, -bitmapGlyph->top));
            glyph.bounds.size = Vector2f(bsize);

            Texture::Impl& tex = *p.texture.m_impl;
            const std::uint8_t* pixels = bitmap.buffer;
            for (unsigned int y = 0; y < bsize.y; ++y) {
                for (unsigned int x = 0; x < bsize.x; ++x) {
                    const std::uint8_t alpha = bitmap.pixel_mode == FT_PIXEL_MODE_MONO
                        ? ((pixels[x / 8] & (1 << (7 - (x % 8)))) ? 255 : 0)
                        : pixels[x];
                    const std::size_t index = ((static_cast<std::size_t>(glyph.textureRect.position.y) + y) * tex.width + static_cast<std::size_t>(glyph.textureRect.position.x) + x) * 4;
                    tex.pixels[index + 3] = alpha;
                }
                pixels += bitmap.pitch;
            }
            tex.dirty = true;
        }
        FT_Done_Glyph(desc);
        return glyph;
    }
};

Font::Font(const std::filesystem::path& path) {
    if (!openFromFile(path)) throw std::runtime_error("Failed to load font " + path.string());
}

bool Font::openFromFile(const std::filesystem::path& path) {
    auto impl = std::make_shared<Impl>();
    if (FT_New_Face(freetype(), path.string().c_str(), 0, &impl->face) != 0) {
        std::cerr << "Failed to load font (failed to create the font face)\n    Provided path: " << path.string() << std::endl;
        return false;
    }
    FT_Select_Charmap(impl->face, FT_ENCODING_UNICODE);
    m_impl = std::move(impl);
    return true;
}

const Glyph& Font::getGlyph(std::uint32_t codePoint, unsigned int characterSize, bool, float) const {
    Impl::Page& p = m_impl->page(characterSize);
    auto it = p.glyphs.find(codePoint);
    if (it != p.glyphs.end()) return it->second;
    Glyph glyph = m_impl->load(codePoint, characterSize);
    return m_impl->page(characterSize).glyphs.emplace(codePoint, glyph).first->second;
}

float Font::getKerning(std::uint32_t first, std::uint32_t second, unsigned int characterSize, bool bold) const {
    if (first == 0 || second == 0 || !m_impl || !m_impl->setSize(characterSize)) return 0.f;
    FT_Face face = m_impl->face;
    const FT_UInt index1 = FT_Get_Char_Index(face, first);
    const FT_UInt index2 = FT_Get_Char_Index(face, second);
    const auto firstRsbDelta = static_cast<float>(getGlyph(first, characterSize, bold).rsbDelta);
    const auto secondLsbDelta = static_cast<float>(getGlyph(second, characterSize, bold).lsbDelta);
    FT_Vector kerning{0, 0};
    if (FT_HAS_KERNING(face)) FT_Get_Kerning(face, index1, index2, FT_KERNING_UNFITTED, &kerning);
    if (!FT_IS_SCALABLE(face)) return static_cast<float>(kerning.x);
    return std::floor((secondLsbDelta - firstRsbDelta + static_cast<float>(kerning.x) + 32) / 64.f);
}

float Font::getLineSpacing(unsigned int characterSize) const {
    if (!m_impl || !m_impl->setSize(characterSize)) return 0.f;
    return static_cast<float>(m_impl->face->size->metrics.height) / 64.f;
}

const Texture& Font::getTexture(unsigned int characterSize) const { return m_impl->page(characterSize).texture; }

// ---------------------------------------------------------------- Text (SFML's Text::ensureGeometryUpdate, without styles/outline)

void Text::build(std::vector<Vertex>* vertices, FloatRect* bounds) const {
    if (m_string.isEmpty() || !m_font) { if (bounds) *bounds = FloatRect(); return; }
    const float whitespaceWidth = m_font->getGlyph(U' ', m_size, false).advance;
    const float lineSpacing = m_font->getLineSpacing(m_size);
    float x = 0.f;
    auto y = static_cast<float>(m_size);
    auto minX = static_cast<float>(m_size), minY = static_cast<float>(m_size);
    float maxX = 0.f, maxY = 0.f;
    std::uint32_t prevChar = 0;
    for (const char32_t c : m_string) {
        const auto curChar = static_cast<std::uint32_t>(c);
        if (curChar == U'\r') continue;
        x += m_font->getKerning(prevChar, curChar, m_size);
        prevChar = curChar;
        if (curChar == U' ' || curChar == U'\n' || curChar == U'\t') {
            minX = std::min(minX, x);
            minY = std::min(minY, y);
            if (curChar == U' ') x += whitespaceWidth;
            else if (curChar == U'\t') x += whitespaceWidth * 4;
            else { y += lineSpacing; x = 0; }
            maxX = std::max(maxX, x);
            maxY = std::max(maxY, y);
            continue;
        }
        const Glyph& glyph = m_font->getGlyph(curChar, m_size, false);
        if (vertices) {
            const Vector2f padding(1.f, 1.f);
            const Vector2f position(x, y);
            const Vector2f p1 = glyph.bounds.position - padding;
            const Vector2f p2 = glyph.bounds.position + glyph.bounds.size + padding;
            const auto uv1 = Vector2f(glyph.textureRect.position) - padding;
            const auto uv2 = Vector2f(glyph.textureRect.position + glyph.textureRect.size) + padding;
            vertices->push_back({position + Vector2f(p1.x, p1.y), m_fill, {uv1.x, uv1.y}});
            vertices->push_back({position + Vector2f(p2.x, p1.y), m_fill, {uv2.x, uv1.y}});
            vertices->push_back({position + Vector2f(p1.x, p2.y), m_fill, {uv1.x, uv2.y}});
            vertices->push_back({position + Vector2f(p1.x, p2.y), m_fill, {uv1.x, uv2.y}});
            vertices->push_back({position + Vector2f(p2.x, p1.y), m_fill, {uv2.x, uv1.y}});
            vertices->push_back({position + Vector2f(p2.x, p2.y), m_fill, {uv2.x, uv2.y}});
        }
        const Vector2f p1 = glyph.bounds.position;
        const Vector2f p2 = glyph.bounds.position + glyph.bounds.size;
        minX = std::min(minX, x + p1.x);
        maxX = std::max(maxX, x + p2.x);
        minY = std::min(minY, y + p1.y);
        maxY = std::max(maxY, y + p2.y);
        x += glyph.advance;
    }
    if (bounds) *bounds = FloatRect({minX, minY}, {maxX - minX, maxY - minY});
}

FloatRect Text::getLocalBounds() const { FloatRect r; build(nullptr, &r); return r; }
FloatRect Text::getGlobalBounds() const { return transformRect(getTransform(), getLocalBounds()); }

Vector2f Text::findCharacterPos(std::size_t index) const {
    if (!m_font) return {};
    index = std::min(index, m_string.getSize());
    const float whitespaceWidth = m_font->getGlyph(U' ', m_size, false).advance;
    const float lineSpacing = m_font->getLineSpacing(m_size);
    Vector2f position;
    std::uint32_t prevChar = 0;
    for (std::size_t i = 0; i < index; ++i) {
        const auto curChar = static_cast<std::uint32_t>(m_string[i]);
        position.x += m_font->getKerning(prevChar, curChar, m_size);
        prevChar = curChar;
        if (curChar == U' ') { position.x += whitespaceWidth; continue; }
        if (curChar == U'\t') { position.x += whitespaceWidth * 4; continue; }
        if (curChar == U'\n') { position.y += lineSpacing; position.x = 0; continue; }
        position.x += m_font->getGlyph(curChar, m_size, false).advance;
    }
    return getTransform().transformPoint(position);
}

void Text::draw(RenderTarget& target, RenderStates states) const {
    if (!m_font) return;
    std::vector<Vertex> vertices;
    build(&vertices, nullptr);
    if (vertices.empty()) return;
    states.transform *= getTransform();
    states.texture = &m_font->getTexture(m_size);
    target.draw(vertices.data(), vertices.size(), PrimitiveType::Triangles, states);
}

// ---------------------------------------------------------------- Keyboard / window

namespace {
Keyboard::Key toKey(SDL_Keycode code) {
    using K = Keyboard::Key;
    if (code >= SDLK_a && code <= SDLK_z) return static_cast<K>(static_cast<int>(K::A) + (code - SDLK_a));
    if (code >= SDLK_0 && code <= SDLK_9) return static_cast<K>(static_cast<int>(K::Num0) + (code - SDLK_0));
    if (code >= SDLK_F1 && code <= SDLK_F12) return static_cast<K>(static_cast<int>(K::F1) + (code - SDLK_F1));
    if (code >= SDLK_KP_1 && code <= SDLK_KP_9) return static_cast<K>(static_cast<int>(K::Numpad1) + (code - SDLK_KP_1));
    switch (code) {
        case SDLK_ESCAPE: return K::Escape;
        case SDLK_LCTRL: return K::LControl;
        case SDLK_LSHIFT: return K::LShift;
        case SDLK_LALT: return K::LAlt;
        case SDLK_LGUI: return K::LSystem;
        case SDLK_RCTRL: return K::RControl;
        case SDLK_RSHIFT: return K::RShift;
        case SDLK_RALT: return K::RAlt;
        case SDLK_RGUI: return K::RSystem;
        case SDLK_MENU: return K::Menu;
        case SDLK_LEFTBRACKET: return K::LBracket;
        case SDLK_RIGHTBRACKET: return K::RBracket;
        case SDLK_SEMICOLON: return K::Semicolon;
        case SDLK_COMMA: return K::Comma;
        case SDLK_PERIOD: return K::Period;
        case SDLK_QUOTE: return K::Apostrophe;
        case SDLK_SLASH: return K::Slash;
        case SDLK_BACKSLASH: return K::Backslash;
        case SDLK_BACKQUOTE: return K::Grave;
        case SDLK_EQUALS: return K::Equal;
        case SDLK_MINUS: return K::Hyphen;
        case SDLK_SPACE: return K::Space;
        case SDLK_RETURN: case SDLK_KP_ENTER: return K::Enter;
        case SDLK_BACKSPACE: return K::Backspace;
        case SDLK_TAB: return K::Tab;
        case SDLK_PAGEUP: return K::PageUp;
        case SDLK_PAGEDOWN: return K::PageDown;
        case SDLK_END: return K::End;
        case SDLK_HOME: return K::Home;
        case SDLK_INSERT: return K::Insert;
        case SDLK_DELETE: return K::Delete;
        case SDLK_KP_PLUS: return K::Add;
        case SDLK_KP_MINUS: return K::Subtract;
        case SDLK_KP_MULTIPLY: return K::Multiply;
        case SDLK_KP_DIVIDE: return K::Divide;
        case SDLK_LEFT: return K::Left;
        case SDLK_RIGHT: return K::Right;
        case SDLK_UP: return K::Up;
        case SDLK_DOWN: return K::Down;
        case SDLK_KP_0: return K::Numpad0;
        case SDLK_PAUSE: return K::Pause;
        default: return K::Unknown;
    }
}

std::deque<Event> g_pending;   // extra events from one SDL event (several typed characters)
} // namespace

bool Keyboard::isKeyPressed(Key key) {
    const int index = static_cast<int>(key);
    return index >= 0 && index < KeyCount && g_keys[static_cast<std::size_t>(index)];
}

RenderWindow::RenderWindow(VideoMode mode, const String& title, std::uint32_t, int) : m_size(mode.size) {
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0");
    if (SDL_Init(SDL_INIT_VIDEO) != 0) throw std::runtime_error(std::string("SDL_Init failed: ") + SDL_GetError());
    const auto utf8 = title.toUtf8();
    g_window = SDL_CreateWindow(reinterpret_cast<const char*>(utf8.c_str()), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                                static_cast<int>(m_size.x), static_cast<int>(m_size.y), SDL_WINDOW_SHOWN);
    if (!g_window) throw std::runtime_error(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
    g_renderer = SDL_CreateRenderer(g_window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_renderer) throw std::runtime_error(std::string("SDL_CreateRenderer failed: ") + SDL_GetError());
    m_default_view = View(FloatRect({0.f, 0.f}, Vector2f(m_size)));
    m_view = m_default_view;
    SDL_StartTextInput();
}

RenderWindow::~RenderWindow() = default;   // SDL is left running until the program exits (textures may outlive the window)

void RenderWindow::close() {
    m_open = false;
    if (g_window) SDL_HideWindow(g_window);
}

std::optional<Event> RenderWindow::pollEvent() {
    if (!g_pending.empty()) { Event e = g_pending.front(); g_pending.pop_front(); return e; }
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        switch (e.type) {
            case SDL_QUIT:
                return Event(Event::Closed{});
            case SDL_KEYDOWN:
            case SDL_KEYUP: {
                const Keyboard::Key key = toKey(e.key.keysym.sym);
                const int index = static_cast<int>(key);
                const bool down = e.type == SDL_KEYDOWN;
                if (index >= 0) g_keys[static_cast<std::size_t>(index)] = down;
                if (down && e.key.repeat && !m_key_repeat) break;
                const Uint16 mod = e.key.keysym.mod;
                if (down) return Event(Event::KeyPressed{key, {}, (mod & KMOD_ALT) != 0, (mod & KMOD_CTRL) != 0, (mod & KMOD_SHIFT) != 0, (mod & KMOD_GUI) != 0});
                return Event(Event::KeyReleased{key, {}, (mod & KMOD_ALT) != 0, (mod & KMOD_CTRL) != 0, (mod & KMOD_SHIFT) != 0, (mod & KMOD_GUI) != 0});
            }
            case SDL_TEXTINPUT: {
                const std::string text = e.text.text;
                const String decoded = String::fromUtf8(text.begin(), text.end());
                for (char32_t c : decoded) g_pending.push_back(Event(Event::TextEntered{c}));
                if (!g_pending.empty()) { Event first = g_pending.front(); g_pending.pop_front(); return first; }
                break;
            }
            case SDL_WINDOWEVENT:
                if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) { g_keys.fill(false); return Event(Event::FocusLost{}); }
                if (e.window.event == SDL_WINDOWEVENT_FOCUS_GAINED) return Event(Event::FocusGained{});
                break;
            default:
                break;
        }
    }
    return std::nullopt;
}

#ifndef __EMSCRIPTEN__
// Test hook for native builds: MARTE_TEST="down:30:Space;up:32:Space;shot:60:/tmp/a.png;quit:61"
// presses/releases keys and saves frames (by frame number), so the stand-in can be checked without a person.
namespace {
Keyboard::Key keyFromName(const std::string& name) {
    static const std::map<std::string, Keyboard::Key> names = {
        {"Space", Keyboard::Key::Space}, {"Enter", Keyboard::Key::Enter}, {"Up", Keyboard::Key::Up}, {"Down", Keyboard::Key::Down},
        {"Left", Keyboard::Key::Left}, {"Right", Keyboard::Key::Right}, {"LShift", Keyboard::Key::LShift}, {"Escape", Keyboard::Key::Escape},
        {"Tab", Keyboard::Key::Tab}, {"X", Keyboard::Key::X}, {"Num1", Keyboard::Key::Num1}, {"Num2", Keyboard::Key::Num2},
        {"Num3", Keyboard::Key::Num3}, {"M", Keyboard::Key::M}, {"F1", Keyboard::Key::F1}, {"F2", Keyboard::Key::F2}, {"C", Keyboard::Key::C}, {"Num4", Keyboard::Key::Num4}, {"Num5", Keyboard::Key::Num5}, {"Num6", Keyboard::Key::Num6}};
    auto it = names.find(name);
    return it == names.end() ? Keyboard::Key::Unknown : it->second;
}

void runTestHook(long frame) {
    static const char* script = std::getenv("MARTE_TEST");
    if (!script) return;
    std::string all = script;
    std::size_t start = 0;
    while (start < all.size()) {
        std::size_t end = all.find(';', start);
        if (end == std::string::npos) end = all.size();
        const std::string item = all.substr(start, end - start);
        start = end + 1;
        const std::size_t c1 = item.find(':');
        if (c1 == std::string::npos) continue;
        const std::size_t c2 = item.find(':', c1 + 1);
        const std::string action = item.substr(0, c1);
        const long at = std::stol(item.substr(c1 + 1, c2 == std::string::npos ? std::string::npos : c2 - c1 - 1));
        const std::string arg = c2 == std::string::npos ? "" : item.substr(c2 + 1);
        if (at != frame) continue;
        if (action == "down" || action == "up") {
            const Keyboard::Key key = keyFromName(arg);
            if (key == Keyboard::Key::Unknown) continue;
            g_keys[static_cast<std::size_t>(key)] = action == "down";
            if (action == "down") g_pending.push_back(Event(Event::KeyPressed{key}));
            else g_pending.push_back(Event(Event::KeyReleased{key}));
        } else if (action == "shot") {
            int w = 0, h = 0;
            SDL_GetRendererOutputSize(g_renderer, &w, &h);
            std::vector<std::uint8_t> pixels(static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4);
            SDL_RenderReadPixels(g_renderer, nullptr, SDL_PIXELFORMAT_RGBA32, pixels.data(), w * 4);
            stbi_write_png(arg.c_str(), w, h, 4, pixels.data(), w * 4);
        } else if (action == "quit") {
            std::exit(0);
        }
    }
}
} // namespace
#endif

void RenderWindow::display() {
#ifndef __EMSCRIPTEN__
    static long frame = 0;
    runTestHook(frame++);
#endif
    SDL_RenderPresent(g_renderer);
}

} // namespace sf
//claude: web port done
