#pragma once
#include "../headers/base.hpp"
#include <cmath>

// The recording went through the profile of its screen: one sees a colour a little darker than its numbers say, and two colours
// blend in the space of that screen (Display P3). All colours of this program are what one sees; the picker and its hex text
// work with the numbers. shaders/paint.hlsl blends by the same rule.
namespace reztools {
using namespace rez;
namespace seen {
inline constexpr float gamma = 1.961f;
inline float Linear(float v) { return v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); }
inline float Coded(float v) { return v <= .0031308f ? std::max(v, 0.f) * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f; }
struct Wide { float r, g, b; };
inline Wide Widen(const Color& c) {
    const float r = std::pow(c.r, gamma), g = std::pow(c.g, gamma), b = std::pow(c.b, gamma);
    return {Coded(.8225f * r + .1774f * g), Coded(.0332f * r + .9669f * g), Coded(.0171f * r + .0724f * g + .9108f * b)};
}
inline Color Narrow(const Wide& w, float a) {
    const float r = Linear(w.r), g = Linear(w.g), b = Linear(w.b);
    const auto show = [](float v) { return std::pow(unit(v), 1 / gamma); };
    return {show(1.2249f * r - .2247f * g), show(1.0419f * g - .0420f * r), show(1.0979f * b - .0197f * r - .0786f * g), a};
}
} // namespace seen
inline Color Seen(Color c) {                                        // of the numbers of a colour
    for (float* v : {&c.r, &c.g, &c.b}) *v = std::pow(seen::Linear(*v), 1 / seen::gamma);
    return c;
}
inline Color Numbers(Color c) {                                     // and back
    for (float* v : {&c.r, &c.g, &c.b}) *v = seen::Coded(std::pow(*v, seen::gamma));
    return c;
}
inline Color Between(const Color& a, const Color& b, float t) {     // a place of a gradient
    const seen::Wide x = seen::Widen(a), y = seen::Widen(b);
    return seen::Narrow({lerp(x.r, y.r, t), lerp(x.g, y.g, t), lerp(x.b, y.b, t)}, lerp(a.a, b.a, t));
}
} // namespace reztools
