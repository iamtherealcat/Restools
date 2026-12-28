#pragma once
#include "base.hpp"

// Icons and logos as SVG paths. They are turned into coverage pictures at the exact size they have on the screen: strokes
// with round ends and joins by distance, fills by the exact area per scan line, so small icons are as clean as in a browser.
namespace rez {
struct Part {
    const char* d = nullptr;
    float stroke = 0;                   // 0: filled
    float alpha = 1;
    bool evenOdd = false;
    bool cut = false;                   // takes its area out of the parts before it
};
struct Shape {
    float w = 24, h = 24;
    Part parts[8]{};                    // up to the first without a path
};
// a stroked icon on the grid of 24
template <class... T> constexpr Shape Outline(float stroke, T... d) { return Shape{24, 24, {Part{d, stroke}...}}; }
template <class... T> constexpr Shape Solid(T... d) { return Shape{24, 24, {Part{d}...}}; }

struct Polyline {
    std::vector<ImVec2> p;
    bool closed = false;
};
// the commands M L H V C S Q T A Z in both cases; tolerance in units of the path
std::vector<Polyline> Flatten(const char* d, float tolerance);
// coverage (0 to 1) of the shape at `scale` pixels per unit, its corner at (ox, oy) of a picture of w x h
void Cover(const Shape& shape, float scale, float strokeScale, float ox, float oy, int w, int h, std::vector<float>& out);
} // namespace rez
