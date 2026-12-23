//claude: web port
// Small stand-in for the parts of SFML 3 the game uses, drawn with SDL2 (+ FreeType for text).
// Only the web build uses it; the desktop build still links the real SFML. See web/README.md.
#pragma once

#include <SFML/System/Vector2.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <variant>
#include <vector>

namespace sf {

// ---------------------------------------------------------------- System

class Angle {
public:
    constexpr Angle() = default;
    constexpr explicit Angle(float deg) : m_degrees(deg) {}
    constexpr float asDegrees() const { return m_degrees; }
    constexpr float asRadians() const { return m_degrees * 3.14159265358979f / 180.f; }
    friend constexpr Angle operator+(Angle a, Angle b) { return Angle(a.m_degrees + b.m_degrees); }
    friend constexpr Angle operator-(Angle a, Angle b) { return Angle(a.m_degrees - b.m_degrees); }
    friend constexpr Angle operator*(Angle a, float s) { return Angle(a.m_degrees * s); }
    friend constexpr bool operator==(Angle a, Angle b) { return a.m_degrees == b.m_degrees; }
private:
    float m_degrees = 0.f;
};
constexpr Angle degrees(float value) { return Angle(value); }
constexpr Angle radians(float value) { return degrees(value * 180.f / 3.14159265358979f); }

class Time {
public:
    constexpr Time() = default;
    constexpr float asSeconds() const { return static_cast<float>(m_us) / 1000000.f; }
    constexpr std::int32_t asMilliseconds() const { return static_cast<std::int32_t>(m_us / 1000); }
    constexpr std::int64_t asMicroseconds() const { return m_us; }
    static const Time Zero;
    friend constexpr Time microseconds(std::int64_t amount);
private:
    std::int64_t m_us = 0;
};
constexpr Time microseconds(std::int64_t amount) { Time t; t.m_us = amount; return t; }
constexpr Time milliseconds(std::int32_t amount) { return microseconds(static_cast<std::int64_t>(amount) * 1000); }
constexpr Time seconds(float amount) { return microseconds(static_cast<std::int64_t>(amount * 1000000.f)); }
inline constexpr Time Time::Zero{};
constexpr Time operator+(Time a, Time b) { return microseconds(a.asMicroseconds() + b.asMicroseconds()); }
constexpr Time operator-(Time a, Time b) { return microseconds(a.asMicroseconds() - b.asMicroseconds()); }
constexpr Time operator*(Time a, float s) { return seconds(a.asSeconds() * s); }
constexpr Time operator/(Time a, float s) { return seconds(a.asSeconds() / s); }
constexpr Time& operator+=(Time& a, Time b) { return a = a + b; }
constexpr Time& operator-=(Time& a, Time b) { return a = a - b; }
constexpr bool operator==(Time a, Time b) { return a.asMicroseconds() == b.asMicroseconds(); }
constexpr bool operator!=(Time a, Time b) { return !(a == b); }
constexpr bool operator<(Time a, Time b) { return a.asMicroseconds() < b.asMicroseconds(); }
constexpr bool operator>(Time a, Time b) { return b < a; }
constexpr bool operator<=(Time a, Time b) { return !(b < a); }
constexpr bool operator>=(Time a, Time b) { return !(a < b); }

class Clock {
public:
    Time getElapsedTime() const {
        const auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - m_start).count();
        return microseconds(us);
    }
    Time restart() { const Time t = getElapsedTime(); m_start = std::chrono::steady_clock::now(); return t; }
private:
    std::chrono::steady_clock::time_point m_start = std::chrono::steady_clock::now();
};

// UTF-32 string, like sf::String. Plain std::string / const char* are taken byte by byte (as SFML does in the C locale).
class String {
public:
    using Iterator = std::u32string::iterator;
    using ConstIterator = std::u32string::const_iterator;
    static constexpr std::size_t InvalidPos = std::u32string::npos;

    String() = default;
    String(char c) : m_string(1, static_cast<unsigned char>(c)) {}
    String(char32_t c) : m_string(1, c) {}
    String(const char* s) : String(std::string(s)) {}
    String(const std::string& s) { for (unsigned char c : s) m_string += static_cast<char32_t>(c); }
    String(const char32_t* s) : m_string(s) {}
    String(std::u32string s) : m_string(std::move(s)) {}

    template <typename It>
    static String fromUtf8(It begin, It end) {
        String out;
        while (begin != end) {
            const auto lead = static_cast<unsigned char>(*begin++);
            int extra = lead < 0x80 ? 0 : lead < 0xE0 ? 1 : lead < 0xF0 ? 2 : 3;
            char32_t cp = extra == 0 ? lead : extra == 1 ? (lead & 0x1F) : extra == 2 ? (lead & 0x0F) : (lead & 0x07);
            while (extra-- > 0 && begin != end) cp = (cp << 6) | (static_cast<unsigned char>(*begin++) & 0x3F);
            out.m_string += cp;
        }
        return out;
    }
    std::u8string toUtf8() const;
    std::u32string toUtf32() const { return m_string; }
    std::string toAnsiString() const { std::string s; for (char32_t c : m_string) s += c < 256 ? static_cast<char>(c) : '?'; return s; }
    operator std::string() const { return toAnsiString(); }

    std::size_t getSize() const { return m_string.size(); }
    bool isEmpty() const { return m_string.empty(); }
    void clear() { m_string.clear(); }
    void erase(std::size_t position, std::size_t count = 1) { m_string.erase(position, count); }
    void insert(std::size_t position, const String& s) { m_string.insert(position, s.m_string); }
    std::size_t find(const String& s, std::size_t start = 0) const { return m_string.find(s.m_string, start); }
    String substring(std::size_t position, std::size_t length = InvalidPos) const { return String(m_string.substr(position, length)); }
    const char32_t* getData() const { return m_string.c_str(); }

    char32_t operator[](std::size_t i) const { return m_string[i]; }
    char32_t& operator[](std::size_t i) { return m_string[i]; }
    String& operator+=(const String& o) { m_string += o.m_string; return *this; }
    Iterator begin() { return m_string.begin(); }
    Iterator end() { return m_string.end(); }
    ConstIterator begin() const { return m_string.begin(); }
    ConstIterator end() const { return m_string.end(); }

    friend bool operator==(const String& a, const String& b) { return a.m_string == b.m_string; }
    friend bool operator!=(const String& a, const String& b) { return a.m_string != b.m_string; }
    friend bool operator<(const String& a, const String& b) { return a.m_string < b.m_string; }
    friend String operator+(String a, const String& b) { a += b; return a; }
private:
    std::u32string m_string;
};

// ---------------------------------------------------------------- Graphics basics

template <typename T>
struct Rect {
    Vector2<T> position{};
    Vector2<T> size{};
    constexpr Rect() = default;
    constexpr Rect(Vector2<T> p, Vector2<T> s) : position(p), size(s) {}
    template <typename U>
    constexpr explicit Rect(const Rect<U>& r) : position(Vector2<T>(r.position)), size(Vector2<T>(r.size)) {}
    constexpr bool contains(Vector2<T> p) const {
        const T minX = std::min(position.x, static_cast<T>(position.x + size.x)), maxX = std::max(position.x, static_cast<T>(position.x + size.x));
        const T minY = std::min(position.y, static_cast<T>(position.y + size.y)), maxY = std::max(position.y, static_cast<T>(position.y + size.y));
        return p.x >= minX && p.x < maxX && p.y >= minY && p.y < maxY;
    }
    constexpr Vector2<T> getCenter() const { return position + size / static_cast<T>(2); }
    constexpr std::optional<Rect> findIntersection(const Rect& o) const {
        const T l = std::max(position.x, o.position.x), t = std::max(position.y, o.position.y);
        const T r = std::min(position.x + size.x, o.position.x + o.size.x), b = std::min(position.y + size.y, o.position.y + o.size.y);
        if (l < r && t < b) return Rect({l, t}, {r - l, b - t});
        return std::nullopt;
    }
    friend constexpr bool operator==(const Rect& a, const Rect& b) { return a.position == b.position && a.size == b.size; }
};
using IntRect = Rect<int>;
using FloatRect = Rect<float>;

struct Color {
    std::uint8_t r = 0, g = 0, b = 0, a = 255;
    constexpr Color() = default;
    constexpr Color(std::uint8_t r_, std::uint8_t g_, std::uint8_t b_, std::uint8_t a_ = 255) : r(r_), g(g_), b(b_), a(a_) {}
    static const Color Black, White, Red, Green, Blue, Yellow, Magenta, Cyan, Transparent;
    friend constexpr bool operator==(Color x, Color y) { return x.r == y.r && x.g == y.g && x.b == y.b && x.a == y.a; }
    friend constexpr bool operator!=(Color x, Color y) { return !(x == y); }
    friend constexpr Color operator*(Color x, Color y) {
        return {static_cast<std::uint8_t>(x.r * y.r / 255), static_cast<std::uint8_t>(x.g * y.g / 255),
                static_cast<std::uint8_t>(x.b * y.b / 255), static_cast<std::uint8_t>(x.a * y.a / 255)};
    }
};
inline constexpr Color Color::Black{0, 0, 0};
inline constexpr Color Color::White{255, 255, 255};
inline constexpr Color Color::Red{255, 0, 0};
inline constexpr Color Color::Green{0, 255, 0};
inline constexpr Color Color::Blue{0, 0, 255};
inline constexpr Color Color::Yellow{255, 255, 0};
inline constexpr Color Color::Magenta{255, 0, 255};
inline constexpr Color Color::Cyan{0, 255, 255};
inline constexpr Color Color::Transparent{0, 0, 0, 0};

class Transform {
public:
    constexpr Transform() = default;
    constexpr Transform(float a00, float a01, float a02, float a10, float a11, float a12, float a20, float a21, float a22)
        : m{a00, a01, a02, a10, a11, a12, a20, a21, a22} {}
    constexpr Vector2f transformPoint(Vector2f p) const { return {m[0] * p.x + m[1] * p.y + m[2], m[3] * p.x + m[4] * p.y + m[5]}; }
    constexpr Transform& combine(const Transform& o) {
        const auto& a = m; const auto& b = o.m;
        *this = Transform(a[0] * b[0] + a[1] * b[3] + a[2] * b[6], a[0] * b[1] + a[1] * b[4] + a[2] * b[7], a[0] * b[2] + a[1] * b[5] + a[2] * b[8],
                          a[3] * b[0] + a[4] * b[3] + a[5] * b[6], a[3] * b[1] + a[4] * b[4] + a[5] * b[7], a[3] * b[2] + a[4] * b[5] + a[5] * b[8],
                          a[6] * b[0] + a[7] * b[3] + a[8] * b[6], a[6] * b[1] + a[7] * b[4] + a[8] * b[7], a[6] * b[2] + a[7] * b[5] + a[8] * b[8]);
        return *this;
    }
    constexpr Transform& translate(Vector2f o) { return combine(Transform(1, 0, o.x, 0, 1, o.y, 0, 0, 1)); }
    constexpr Transform& scale(Vector2f s) { return combine(Transform(s.x, 0, 0, 0, s.y, 0, 0, 0, 1)); }
    Transform& rotate(Angle angle);
    static const Transform Identity;
    friend constexpr Transform operator*(Transform a, const Transform& b) { return a.combine(b); }
    friend constexpr Transform& operator*=(Transform& a, const Transform& b) { return a.combine(b); }
    friend constexpr Vector2f operator*(const Transform& t, Vector2f p) { return t.transformPoint(p); }
private:
    std::array<float, 9> m{1, 0, 0, 0, 1, 0, 0, 0, 1};
};
inline constexpr Transform Transform::Identity{};

class Transformable {
public:
    virtual ~Transformable() = default;
    void setPosition(Vector2f p) { m_position = p; }
    void setRotation(Angle a) { m_rotation = a; }
    void setScale(Vector2f s) { m_scale = s; }
    void setOrigin(Vector2f o) { m_origin = o; }
    Vector2f getPosition() const { return m_position; }
    Angle getRotation() const { return m_rotation; }
    Vector2f getScale() const { return m_scale; }
    Vector2f getOrigin() const { return m_origin; }
    void move(Vector2f o) { m_position += o; }
    void rotate(Angle a) { m_rotation = m_rotation + a; }
    void scale(Vector2f f) { m_scale = m_scale.componentWiseMul(f); }
    Transform getTransform() const {
        Transform t; t.translate(m_position).rotate(m_rotation).scale(m_scale).translate(-m_origin); return t;
    }
private:
    Vector2f m_position{};
    Angle m_rotation{};
    Vector2f m_scale{1.f, 1.f};
    Vector2f m_origin{};
};

class Texture;
class RenderTarget;

enum class PrimitiveType { Points, Lines, LineStrip, Triangles, TriangleStrip, TriangleFan };

struct Vertex {
    Vector2f position{};
    Color color{255, 255, 255};
    Vector2f texCoords{};
};

struct BlendMode {};
inline constexpr BlendMode BlendAlpha{};

struct RenderStates {
    RenderStates() = default;
    RenderStates(const Transform& t) : transform(t) {}
    RenderStates(const Texture* t) : texture(t) {}
    RenderStates(BlendMode) {}
    BlendMode blendMode{};
    Transform transform{};
    const Texture* texture = nullptr;
    static const RenderStates Default;
};
inline const RenderStates RenderStates::Default{};

class Drawable {
public:
    virtual ~Drawable() = default;
    virtual void draw(RenderTarget& target, RenderStates states) const = 0;
};

class VertexArray : public Drawable {
public:
    VertexArray() = default;
    explicit VertexArray(PrimitiveType type, std::size_t count = 0) : m_vertices(count), m_type(type) {}
    std::size_t getVertexCount() const { return m_vertices.size(); }
    Vertex& operator[](std::size_t i) { return m_vertices[i]; }
    const Vertex& operator[](std::size_t i) const { return m_vertices[i]; }
    void clear() { m_vertices.clear(); }
    void resize(std::size_t count) { m_vertices.resize(count); }
    void append(const Vertex& v) { m_vertices.push_back(v); }
    void setPrimitiveType(PrimitiveType t) { m_type = t; }
    PrimitiveType getPrimitiveType() const { return m_type; }
    FloatRect getBounds() const;
    void draw(RenderTarget& target, RenderStates states) const override;
private:
    std::vector<Vertex> m_vertices;
    PrimitiveType m_type = PrimitiveType::Points;
};

// Image pixels kept on the CPU; the GPU copy is made the first time it is drawn.
class Texture {
public:
    Texture() = default;
    explicit Texture(const std::filesystem::path& path, bool sRgb = false);
    [[nodiscard]] bool loadFromFile(const std::filesystem::path& path, bool sRgb = false, const IntRect& area = {});
    Vector2u getSize() const;
    void setSmooth(bool smooth);
    bool isSmooth() const;
    void setRepeated(bool) {}

    struct Impl;
    std::shared_ptr<Impl> m_impl;   // shared: textures never change after loading (except a font's own atlas)
};

class View {
public:
    View() : View(FloatRect({0.f, 0.f}, {1000.f, 1000.f})) {}
    explicit View(const FloatRect& rect) : m_center(rect.getCenter()), m_size(rect.size) {}
    View(Vector2f center, Vector2f size) : m_center(center), m_size(size) {}
    void setCenter(Vector2f c) { m_center = c; }
    void setSize(Vector2f s) { m_size = s; }
    void move(Vector2f o) { m_center += o; }
    void zoom(float f) { m_size *= f; }
    void setViewport(const FloatRect&) {}
    Vector2f getCenter() const { return m_center; }
    Vector2f getSize() const { return m_size; }
private:
    Vector2f m_center;
    Vector2f m_size;
};

class RenderTarget {
public:
    virtual ~RenderTarget() = default;
    void clear(Color color = Color::Black);
    void setView(const View& view) { m_view = view; }
    const View& getView() const { return m_view; }
    const View& getDefaultView() const { return m_default_view; }
    void draw(const Drawable& drawable, const RenderStates& states = RenderStates::Default) { drawable.draw(*this, states); }
    void draw(const Vertex* vertices, std::size_t count, PrimitiveType type, const RenderStates& states = RenderStates::Default);
    virtual Vector2u getSize() const = 0;
protected:
    View m_view;
    View m_default_view;
};

// ---------------------------------------------------------------- Drawables

class Sprite : public Drawable, public Transformable {
public:
    explicit Sprite(const Texture& texture) : Sprite(texture, IntRect({0, 0}, Vector2i(texture.getSize()))) {}
    Sprite(const Texture& texture, const IntRect& rect) : m_texture(&texture), m_rect(rect) {}
    void setTexture(const Texture& texture, bool resetRect = false) {
        m_texture = &texture;
        if (resetRect) m_rect = IntRect({0, 0}, Vector2i(texture.getSize()));
    }
    void setTextureRect(const IntRect& rect) { m_rect = rect; }
    void setColor(Color c) { m_color = c; }
    const Texture& getTexture() const { return *m_texture; }
    const IntRect& getTextureRect() const { return m_rect; }
    Color getColor() const { return m_color; }
    FloatRect getLocalBounds() const { return FloatRect({0.f, 0.f}, Vector2f(static_cast<float>(std::abs(m_rect.size.x)), static_cast<float>(std::abs(m_rect.size.y)))); }
    FloatRect getGlobalBounds() const;
    void draw(RenderTarget& target, RenderStates states) const override;
private:
    const Texture* m_texture;
    IntRect m_rect;
    Color m_color = Color::White;
};

class Shape : public Drawable, public Transformable {
public:
    void setFillColor(Color c) { m_fill = c; }
    void setOutlineColor(Color c) { m_outline = c; }
    void setOutlineThickness(float t) { m_thickness = t; }
    Color getFillColor() const { return m_fill; }
    Color getOutlineColor() const { return m_outline; }
    float getOutlineThickness() const { return m_thickness; }
    virtual std::size_t getPointCount() const = 0;
    virtual Vector2f getPoint(std::size_t index) const = 0;
    FloatRect getLocalBounds() const;
    FloatRect getGlobalBounds() const;
    void draw(RenderTarget& target, RenderStates states) const override;
private:
    Color m_fill = Color::White;
    Color m_outline = Color::White;
    float m_thickness = 0.f;
};

class RectangleShape : public Shape {
public:
    explicit RectangleShape(Vector2f size = {}) : m_size(size) {}
    void setSize(Vector2f s) { m_size = s; }
    Vector2f getSize() const { return m_size; }
    std::size_t getPointCount() const override { return 4; }
    Vector2f getPoint(std::size_t i) const override {
        switch (i) { case 1: return {m_size.x, 0.f}; case 2: return m_size; case 3: return {0.f, m_size.y}; default: return {0.f, 0.f}; }
    }
private:
    Vector2f m_size;
};

class CircleShape : public Shape {
public:
    explicit CircleShape(float radius = 0.f, std::size_t pointCount = 30) : m_radius(radius), m_count(pointCount) {}
    void setRadius(float r) { m_radius = r; }
    float getRadius() const { return m_radius; }
    void setPointCount(std::size_t c) { m_count = c; }
    std::size_t getPointCount() const override { return m_count; }
    Vector2f getPoint(std::size_t i) const override;
private:
    float m_radius;
    std::size_t m_count;
};

class ConvexShape : public Shape {
public:
    explicit ConvexShape(std::size_t pointCount = 0) : m_points(pointCount) {}
    void setPointCount(std::size_t c) { m_points.resize(c); }
    std::size_t getPointCount() const override { return m_points.size(); }
    void setPoint(std::size_t i, Vector2f p) { m_points[i] = p; }
    Vector2f getPoint(std::size_t i) const override { return m_points[i]; }
private:
    std::vector<Vector2f> m_points;
};

struct Glyph {
    float advance = 0.f;
    int lsbDelta = 0;
    int rsbDelta = 0;
    FloatRect bounds;
    IntRect textureRect;
};

class Font {
public:
    Font() = default;
    explicit Font(const std::filesystem::path& path);
    [[nodiscard]] bool openFromFile(const std::filesystem::path& path);
    const Glyph& getGlyph(std::uint32_t codePoint, unsigned int characterSize, bool bold, float outlineThickness = 0.f) const;
    float getKerning(std::uint32_t first, std::uint32_t second, unsigned int characterSize, bool bold = false) const;
    float getLineSpacing(unsigned int characterSize) const;
    const Texture& getTexture(unsigned int characterSize) const;
    void setSmooth(bool) {}
    bool isSmooth() const { return false; }

    struct Impl;
private:
    std::shared_ptr<Impl> m_impl;
};

class Text : public Drawable, public Transformable {
public:
    enum Style { Regular = 0, Bold = 1, Italic = 2, Underlined = 4, StrikeThrough = 8 };
    Text(const Font& font, String string = "", unsigned int characterSize = 30) : m_font(&font), m_string(std::move(string)), m_size(characterSize) {}
    void setString(const String& s) { m_string = s; }
    void setFont(const Font& f) { m_font = &f; }
    void setCharacterSize(unsigned int s) { m_size = s; }
    void setFillColor(Color c) { m_fill = c; }
    void setOutlineColor(Color) {}
    void setOutlineThickness(float) {}
    void setStyle(std::uint32_t) {}
    void setLetterSpacing(float) {}
    void setLineSpacing(float) {}
    const String& getString() const { return m_string; }
    const Font& getFont() const { return *m_font; }
    unsigned int getCharacterSize() const { return m_size; }
    Color getFillColor() const { return m_fill; }
    FloatRect getLocalBounds() const;
    FloatRect getGlobalBounds() const;
    Vector2f findCharacterPos(std::size_t index) const;
    void draw(RenderTarget& target, RenderStates states) const override;
private:
    void build(std::vector<Vertex>* vertices, FloatRect* bounds) const;
    const Font* m_font;
    String m_string;
    unsigned int m_size;
    Color m_fill = Color::White;
};

// ---------------------------------------------------------------- Window

namespace Keyboard {
enum class Key {
    Unknown = -1,
    A = 0, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    Escape, LControl, LShift, LAlt, LSystem, RControl, RShift, RAlt, RSystem, Menu,
    LBracket, RBracket, Semicolon, Comma, Period, Apostrophe, Slash, Backslash, Grave, Equal, Hyphen,
    Space, Enter, Backspace, Tab, PageUp, PageDown, End, Home, Insert, Delete,
    Add, Subtract, Multiply, Divide, Left, Right, Up, Down,
    Numpad0, Numpad1, Numpad2, Numpad3, Numpad4, Numpad5, Numpad6, Numpad7, Numpad8, Numpad9,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12, F13, F14, F15, Pause
};
inline constexpr int KeyCount = static_cast<int>(Key::Pause) + 1;
enum class Scancode { Unknown = -1 };
bool isKeyPressed(Key key);
} // namespace Keyboard

class Event {
public:
    struct Closed {};
    struct Resized { Vector2u size; };
    struct FocusLost {};
    struct FocusGained {};
    struct TextEntered { char32_t unicode{}; };
    struct KeyPressed { Keyboard::Key code{}; Keyboard::Scancode scancode{}; bool alt{}, control{}, shift{}, system{}; };
    struct KeyReleased { Keyboard::Key code{}; Keyboard::Scancode scancode{}; bool alt{}, control{}, shift{}, system{}; };

    template <typename T> Event(const T& sub) : m_data(sub) {}
    template <typename T> bool is() const { return std::holds_alternative<T>(m_data); }
    template <typename T> const T* getIf() const { return std::get_if<T>(&m_data); }
private:
    std::variant<Closed, Resized, FocusLost, FocusGained, TextEntered, KeyPressed, KeyReleased> m_data;
};

struct VideoMode {
    explicit VideoMode(Vector2u s, unsigned int bits = 32) : size(s), bitsPerPixel(bits) {}
    Vector2u size;
    unsigned int bitsPerPixel;
};

class RenderWindow : public RenderTarget {
public:
    RenderWindow(VideoMode mode, const String& title, std::uint32_t style = 0, int state = 0);
    ~RenderWindow() override;
    RenderWindow(const RenderWindow&) = delete;
    RenderWindow& operator=(const RenderWindow&) = delete;
    bool isOpen() const { return m_open; }
    void close();
    std::optional<Event> pollEvent();
    void setKeyRepeatEnabled(bool enabled) { m_key_repeat = enabled; }
    void setFramerateLimit(unsigned int) {}
    void setVerticalSyncEnabled(bool) {}
    void display();
    Vector2u getSize() const override { return m_size; }
private:
    Vector2u m_size;
    bool m_open = true;
    bool m_key_repeat = true;
};

} // namespace sf
//claude: web port done
