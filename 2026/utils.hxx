#pragma once

#include <compare>
#include <cstddef>
#include <cstdlib>
#include <format>
#include <functional>

namespace utils {

// 2D integer coordinate (e.g. grid row/col or x/y).
struct Point {
    int x{}, y{};

    constexpr auto operator<=>(const Point &) const = default;

    constexpr Point operator+(const Point &o) const { return {x + o.x, y + o.y}; }
    constexpr Point operator-(const Point &o) const { return {x - o.x, y - o.y}; }
    constexpr Point operator*(int k) const { return {x * k, y * k}; }
    constexpr Point &operator+=(const Point &o) { x += o.x; y += o.y; return *this; }
    constexpr Point &operator-=(const Point &o) { x -= o.x; y -= o.y; return *this; }
    constexpr Point operator/(int k) const { return {x / k, y / k}; }

    constexpr int manhattan(const Point &o) const {
        return std::abs(x - o.x) + std::abs(y - o.y);
    }
    constexpr int manhattan() const { return std::abs(x) + std::abs(y); }
};

// Unit steps: N/E/S/W (y grows downward, as with grid rows) and the diagonals.
inline constexpr Point kDirs4[] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
inline constexpr Point kDirs8[] = {
    {0, -1}, {1, -1}, {1, 0}, {1, 1}, {0, 1}, {-1, 1}, {-1, 0}, {-1, -1}};

}  // namespace utils

template <>
struct std::hash<utils::Point> {
    std::size_t operator()(const utils::Point &p) const noexcept {
        auto packed = (static_cast<unsigned long long>(static_cast<unsigned>(p.x)) << 32) |
                      static_cast<unsigned>(p.y);
        return std::hash<unsigned long long>{}(packed);
    }
};

template <>
struct std::formatter<utils::Point> : std::formatter<int> {
    auto format(const utils::Point &p, auto &ctx) const {
        auto out = ctx.out();
        out = std::format_to(out, "(");
        ctx.advance_to(out);
        out = std::formatter<int>::format(p.x, ctx);
        out = std::format_to(out, ", ");
        ctx.advance_to(out);
        out = std::formatter<int>::format(p.y, ctx);
        return std::format_to(out, ")");
    }
};
