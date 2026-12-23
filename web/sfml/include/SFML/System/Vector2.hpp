//claude: web port
// Small stand-in for SFML 3's sf::Vector2, used only by the web build (see web/README.md).
#pragma once

#include <cmath>
#include <type_traits>

namespace sf {

template <typename T>
struct Vector2 {
    T x{};
    T y{};

    constexpr Vector2() = default;
    constexpr Vector2(T x_, T y_) : x(x_), y(y_) {}
    template <typename U>
    constexpr explicit Vector2(Vector2<U> other) : x(static_cast<T>(other.x)), y(static_cast<T>(other.y)) {}

    T length() const { return static_cast<T>(std::hypot(x, y)); }
    constexpr T lengthSquared() const { return x * x + y * y; }
    Vector2 normalized() const { const T l = length(); return {x / l, y / l}; }
    constexpr T dot(Vector2 o) const { return x * o.x + y * o.y; }
    constexpr Vector2 componentWiseMul(Vector2 o) const { return {x * o.x, y * o.y}; }
    constexpr Vector2 componentWiseDiv(Vector2 o) const { return {x / o.x, y / o.y}; }
};

template <typename T> constexpr Vector2<T> operator-(Vector2<T> v) { return {-v.x, -v.y}; }
template <typename T> constexpr Vector2<T>& operator+=(Vector2<T>& a, Vector2<T> b) { a.x += b.x; a.y += b.y; return a; }
template <typename T> constexpr Vector2<T>& operator-=(Vector2<T>& a, Vector2<T> b) { a.x -= b.x; a.y -= b.y; return a; }
template <typename T> constexpr Vector2<T> operator+(Vector2<T> a, Vector2<T> b) { return {a.x + b.x, a.y + b.y}; }
template <typename T> constexpr Vector2<T> operator-(Vector2<T> a, Vector2<T> b) { return {a.x - b.x, a.y - b.y}; }
template <typename T> constexpr Vector2<T> operator*(Vector2<T> a, T s) { return {a.x * s, a.y * s}; }
template <typename T> constexpr Vector2<T> operator*(T s, Vector2<T> a) { return {a.x * s, a.y * s}; }
template <typename T> constexpr Vector2<T>& operator*=(Vector2<T>& a, T s) { a.x *= s; a.y *= s; return a; }
template <typename T> constexpr Vector2<T> operator/(Vector2<T> a, T s) { return {a.x / s, a.y / s}; }
template <typename T> constexpr Vector2<T>& operator/=(Vector2<T>& a, T s) { a.x /= s; a.y /= s; return a; }
template <typename T> constexpr bool operator==(Vector2<T> a, Vector2<T> b) { return a.x == b.x && a.y == b.y; }
template <typename T> constexpr bool operator!=(Vector2<T> a, Vector2<T> b) { return !(a == b); }

using Vector2i = Vector2<int>;
using Vector2u = Vector2<unsigned int>;
using Vector2f = Vector2<float>;

} // namespace sf
//claude: web port done
