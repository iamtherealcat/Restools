#pragma once
#include "../headers/host.hpp"
#include <cmath>

namespace reztools {
// Dear ImGui cuts the size of a font to whole pixels, and its glyphs are then stretched to the size that is wanted. The rest goes
// into their density here, and their base line onto a row of pixels: every pixel of a letter is one of the screen.
// Called after FontSet::Add for the same face; at: as there.
inline void Sharpen(const rez::FontSet& f, int face, float at = 0) {
    constexpr float ascent = 1984 / 2478.f;                                     // of InterText, part of the height of a line
    if (!f.good) return;
    const rez::Face& made = f.ctx.faces[size_t(face)];
    for (ImFontConfig& c : ImGui::GetIO().Fonts->Sources) {
        if (c.DstFont != made.font) continue;
        const float k = made.size * made.em * (at > 0 ? at : f.scale) / c.SizePixels, above = std::ceil(c.SizePixels * ascent);
        c.RasterizerDensity = k, c.GlyphOffset.y = std::ceil(above * k) / k - above;
    }
}
} // namespace reztools
