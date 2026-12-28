#pragma once
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// Geometry, colours and motion curves shared by the menus of this folder.
namespace rez {
constexpr float pi = IM_PI;

constexpr ImU32 rgb(int r, int g, int b, int a = 255) { return IM_COL32(r, g, b, a); }
constexpr ImU32 hex(unsigned v, float a = 1) {
    return IM_COL32(v >> 16 & 255, v >> 8 & 255, v & 255, int(a * 255 + .5f));
}
constexpr ImU32 white = rgb(255, 255, 255), black = rgb(0, 0, 0), none = 0;

inline float unit(float x) { return std::clamp(x, 0.f, 1.f); }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline ImVec2 lerp(ImVec2 a, ImVec2 b, float t) { return {lerp(a.x, b.x, t), lerp(a.y, b.y, t)}; }
inline float smooth(float t) {
    t = unit(t);
    return t * t * (3 - 2 * t);
}
// where x lies between a and b, 0 to 1
inline float ramp(float a, float b, float x) { return a == b ? float(x >= b) : unit((x - a) / (b - a)); }

// value += (goal - value) * (1 - exp(-rate * dt)): the same path at every frame rate
inline float approach(float value, float goal, float rate, float dt) {
    const float next = goal + (value - goal) * std::exp(-rate * dt);
    return std::abs(next - goal) < 1e-4f ? goal : next;
}

// the easing curve of CSS: cubic-bezier(x1, y1, x2, y2)
struct Bezier {
    float x1, y1, x2, y2;
    static float at(float a, float b, float t) {
        const float u = 1 - t;
        return 3 * u * u * t * a + 3 * u * t * t * b + t * t * t;
    }
    float operator()(float x) const {
        if (x <= 0) return 0;
        if (x >= 1) return 1;
        float lo = 0, hi = 1, t = x;
        for (int i = 0; i < 18; i++) {
            const float v = at(x1, x2, t);
            (v < x ? lo : hi) = t;
            t = (lo + hi) / 2;
        }
        return at(y1, y2, t);
    }
};
namespace ease {
constexpr Bezier standard{.4f, 0, .2f, 1}, out{0, 0, .2f, 1}, in{.4f, 0, 1, 1};
constexpr Bezier css{.25f, .1f, .25f, 1}, cssOut{0, 0, .58f, 1}, inOut{.42f, 0, .58f, 1}, quad{.25f, .46f, .45f, .94f};      // "ease", "ease-out", "ease-in-out", ease-out-quad of the browsers
inline float outCubic(float t) { t = 1 - unit(t); return 1 - t * t * t; }
inline float inCubic(float t) { t = unit(t); return t * t * t; }
inline float outQuint(float t) { t = 1 - unit(t); return 1 - t * t * t * t * t; }
inline float outExpo(float t) { return t >= 1 ? 1.f : 1 - std::pow(2.f, -10 * std::max(t, 0.f)); }
inline float outBack(float t, float s = 1.70158f) { t = unit(t) - 1; return 1 + (s + 1) * t * t * t + s * t * t; }
} // namespace ease
struct Way { float seconds; Bezier curve; };       // of a transition

// a damped spring of mass 1, stepped finely so that the frame rate does not matter
struct Spring {
    float x = 0, v = 0, last = 0;
    void Step(float goal, float stiffness, float damping, float dt) {
        if (goal != last && v == 0) {           // it rested: this frame still shows the old value
            last = goal;
            return;
        }
        last = goal;
        const int n = std::max(1, int(std::ceil(dt * 480)));
        const float h = dt / float(n);
        for (int i = 0; i < n; i++) {
            v += (stiffness * (goal - x) - damping * v) * h;
            x += v * h;
        }
        if (std::abs(goal - x) < 1e-4f && std::abs(v) < 1e-3f) x = goal, v = 0;
    }
};

struct Box {
    float x = 0, y = 0, w = 0, h = 0;
    float Right() const { return x + w; }
    float Bottom() const { return y + h; }
    ImVec2 Center() const { return {x + w / 2, y + h / 2}; }
    ImVec2 Min() const { return {x, y}; }
    ImVec2 Max() const { return {x + w, y + h}; }
    bool Has(ImVec2 p) const { return p.x >= x && p.x < x + w && p.y >= y && p.y < y + h; }
    bool Meets(const Box& b) const { return x < b.Right() && b.x < Right() && y < b.Bottom() && b.y < Bottom(); }
    Box Grow(float a) const { return {x - a, y - a, w + 2 * a, h + 2 * a}; }
    Box Grow(float a, float b) const { return {x - a, y - b, w + 2 * a, h + 2 * b}; }
    Box Move(float dx, float dy) const { return {x + dx, y + dy, w, h}; }
    Box Cut(const Box& b) const { // the common part
        const float l = std::max(x, b.x), t = std::max(y, b.y);
        return {l, t, std::max(0.f, std::min(Right(), b.Right()) - l), std::max(0.f, std::min(Bottom(), b.Bottom()) - t)};
    }
    static Box Around(ImVec2 c, float w, float h) { return {c.x - w / 2, c.y - h / 2, w, h}; }
};
inline Box lerp(const Box& a, const Box& b, float t) {
    return {lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.w, b.w, t), lerp(a.h, b.h, t)};
}

inline ImU32 alpha(ImU32 color, float amount) {
    return (color & 0xffffff) | ImU32(float(color >> 24) * unit(amount) + .5f) << 24;
}
// as CSS does it: the colours count as much as they cover
inline ImU32 mix(ImU32 a, ImU32 b, float t) {
    const float ka = float(a >> 24) * (1 - t), kb = float(b >> 24) * t, all = ka + kb;
    if (all <= 0) return b & 0x00ffffff;
    ImU32 out = ImU32(std::clamp(all + .5f, 0.f, 255.f)) << 24;
    for (int at = 0; at < 24; at += 8) out |= ImU32(std::clamp((float(a >> at & 255) * ka + float(b >> at & 255) * kb) / all + .5f, 0.f, 255.f)) << at;
    return out;
}
// an editable colour, components 0 to 1
struct Color {
    float r = 1, g = 1, b = 1, a = 1;
    static Color From(ImU32 c) {
        const ImVec4 v = ImGui::ColorConvertU32ToFloat4(c);
        return {v.x, v.y, v.z, v.w};
    }
    static Color Hsv(float h, float s, float v, float a = 1) {
        Color c;
        ImGui::ColorConvertHSVtoRGB(h, s, v, c.r, c.g, c.b);
        c.a = a;
        return c;
    }
    void ToHsv(float& h, float& s, float& v) const { ImGui::ColorConvertRGBtoHSV(r, g, b, h, s, v); }
    ImU32 Pack() const { return ImGui::ColorConvertFloat4ToU32({r, g, b, a}); }
    ImU32 Opaque() const { return ImGui::ColorConvertFloat4ToU32({r, g, b, 1}); }
    unsigned Rgb24() const { const ImU32 c = Opaque(); return (c & 255) << 16 | (c & 0xff00) | (c >> 16 & 255); }       // 0xRRGGBB
};
// Between two colours the way the eye sees it (OKLab): the middle of blue and pink stays as vivid as both ends
inline Color perceptual(const Color& a, const Color& b, float t) {
    const auto lab = [](const Color& c) {
        const auto lin = [](float v) { return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); };
        const float r = lin(c.r), g = lin(c.g), u = lin(c.b);
        const float l = std::cbrt(.4122215f * r + .5363325f * g + .0514460f * u), m = std::cbrt(.2119035f * r + .6806995f * g + .1073970f * u), s = std::cbrt(.0883025f * r + .2817188f * g + .6299787f * u);
        return std::array{.2104543f * l + .7936178f * m - .0040720f * s, 1.9779985f * l - 2.4285922f * m + .4505937f * s, .0259040f * l + .7827718f * m - .8086758f * s};
    };
    const auto x = lab(a), y = lab(b);
    const float L = lerp(x[0], y[0], t), A = lerp(x[1], y[1], t), B = lerp(x[2], y[2], t);
    const auto cube = [](float v) { return v * v * v; };
    const float l = cube(L + .3963378f * A + .2158038f * B), m = cube(L - .1055613f * A - .0638542f * B), s = cube(L - .0894842f * A - 1.2914855f * B);
    const auto out = [](float v) { v = unit(v); return v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f; };
    return {out(4.0767417f * l - 3.3077116f * m + .2309699f * s), out(-1.2684380f * l + 2.6097574f * m - .3413194f * s), out(-.0041961f * l - .7034186f * m + 1.7076147f * s), lerp(a.a, b.a, t)};
}
inline float luma(ImU32 c) {
    return (.299f * float(c & 255) + .587f * float(c >> 8 & 255) + .114f * float(c >> 16 & 255)) / 255;
}

inline ImGuiID sub(ImGuiID id, int k) { return ImHashData(&k, sizeof k, id); }
inline ImGuiID sub(ImGuiID id, const char* name) { return ImHashStr(name, 0, id); }
} // namespace rez
