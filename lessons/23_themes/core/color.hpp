#pragma once

// Colors and the contrast between two colors. Plain C++23, no Qt.
//
// The contrast ratio is the one of the Web Content Accessibility Guidelines
// (WCAG): 1 means no contrast, 21 is black on white. Text should have at least 4.5.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <optional>
#include <string_view>

namespace themes {

struct Rgb {
    std::uint8_t red = 0;
    std::uint8_t green = 0;
    std::uint8_t blue = 0;
};

namespace detail {

constexpr std::optional<int> hexDigit(char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return std::nullopt;
}

inline double linear(std::uint8_t channel)
{
    const double c = channel / 255.0;
    return c <= 0.03928 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

}  // namespace detail

// "#rrggbb" gives a color. Anything else gives nothing.
constexpr std::optional<Rgb> parseHex(std::string_view text)
{
    if (text.size() != 7 || text.front() != '#') {
        return std::nullopt;
    }
    int value[6] = {};
    for (int i = 0; i < 6; ++i) {
        const auto digit = detail::hexDigit(text[static_cast<std::size_t>(i) + 1]);
        if (!digit) {
            return std::nullopt;
        }
        value[i] = *digit;
    }
    return Rgb{static_cast<std::uint8_t>(value[0] * 16 + value[1]), static_cast<std::uint8_t>(value[2] * 16 + value[3]),
               static_cast<std::uint8_t>(value[4] * 16 + value[5])};
}

// How bright the eye sees the color: 0 is black, 1 is white.
inline double luminance(Rgb color)
{
    return 0.2126 * detail::linear(color.red) + 0.7152 * detail::linear(color.green) + 0.0722 * detail::linear(color.blue);
}

inline double contrastRatio(Rgb first, Rgb second)
{
    const double a = luminance(first);
    const double b = luminance(second);
    return (std::max(a, b) + 0.05) / (std::min(a, b) + 0.05);
}

// The contrast of two colors given as "#rrggbb". 0 when one of them is not valid.
inline double contrastRatio(std::string_view first, std::string_view second)
{
    const auto a = parseHex(first);
    const auto b = parseHex(second);
    return a && b ? contrastRatio(*a, *b) : 0.0;
}

}  // namespace themes
