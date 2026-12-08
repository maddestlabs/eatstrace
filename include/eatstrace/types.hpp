#pragma once

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace eatstrace {

struct Vec2d {
    double x = 0.0;
    double y = 0.0;
};

struct ColorRGBA {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    float a = 1.0f;
};

struct CubicSegment {
    Vec2d c1{};
    Vec2d c2{};
    Vec2d end{};
    bool is_line = false;
};

struct SubPath {
    Vec2d start{};
    std::vector<CubicSegment> segments;
    bool closed = true;
};

struct VectorPath {
    std::vector<SubPath> subpaths;
};

// Format ColorRGBA as "#rrggbb"
inline std::string color_to_hex(ColorRGBA c) {
    const int r = static_cast<int>(std::clamp(c.r * 255.0f + 0.5f, 0.0f, 255.0f));
    const int g = static_cast<int>(std::clamp(c.g * 255.0f + 0.5f, 0.0f, 255.0f));
    const int b = static_cast<int>(std::clamp(c.b * 255.0f + 0.5f, 0.0f, 255.0f));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "#%02x%02x%02x", r, g, b);
    return std::string(buf);
}

// Parse "#RGB", "#RRGGBB", "RGB", or "RRGGBB" into ColorRGBA
inline bool parse_hex_color(const std::string& s, ColorRGBA& out) noexcept {
    size_t start = 0;
    while (start < s.size() && (s[start] == ' ' || s[start] == '\t' || s[start] == '#')) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && (s[end - 1] == ' ' || s[end - 1] == '\t' || s[end - 1] == '\r' || s[end - 1] == '\n')) {
        --end;
    }
    const size_t len = end - start;
    auto hex_val = [](char ch) -> int {
        if (ch >= '0' && ch <= '9') return ch - '0';
        if (ch >= 'a' && ch <= 'f') return 10 + (ch - 'a');
        if (ch >= 'A' && ch <= 'F') return 10 + (ch - 'A');
        return -1;
    };

    int r = 0, g = 0, b = 0;
    if (len == 3) {
        const int h0 = hex_val(s[start + 0]);
        const int h1 = hex_val(s[start + 1]);
        const int h2 = hex_val(s[start + 2]);
        if (h0 < 0 || h1 < 0 || h2 < 0) return false;
        r = h0 * 17;
        g = h1 * 17;
        b = h2 * 17;
    } else if (len == 6) {
        const int r0 = hex_val(s[start + 0]), r1 = hex_val(s[start + 1]);
        const int g0 = hex_val(s[start + 2]), g1 = hex_val(s[start + 3]);
        const int b0 = hex_val(s[start + 4]), b1 = hex_val(s[start + 5]);
        if (r0 < 0 || r1 < 0 || g0 < 0 || g1 < 0 || b0 < 0 || b1 < 0) return false;
        r = (r0 << 4) | r1;
        g = (g0 << 4) | g1;
        b = (b0 << 4) | b1;
    } else {
        return false;
    }

    out = {
        static_cast<float>(r) / 255.0f,
        static_cast<float>(g) / 255.0f,
        static_cast<float>(b) / 255.0f,
        1.0f
    };
    return true;
}

} // namespace eatstrace
