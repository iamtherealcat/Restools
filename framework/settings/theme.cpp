#include "theme.hpp"
#include "../headers/host.hpp"
#include "motion.hpp"
#include "sharp.hpp"
#include "../data/ids.h"

namespace reztools {
Accent AccentOf(int theme) {
    switch (theme) {
    case 0: return {hex(0x5417A2), hex(0x7836CB), hex(0x9044EC), hex(0x9446E9)};         // Dark
    case 1: return {hex(0x4A5160), hex(0x737D8E), hex(0x98A4B8), hex(0xC4CEDD)};         // Light
    case 3: return {hex(0x69222C), hex(0xA63A4A), hex(0xDD405A), hex(0xDF4060)};         // Red Carbon
    case 4: return {hex(0x461589), hex(0x8232C4), hex(0xB442F9), hex(0xB047EF)};         // Purple Matrix
    default: return {hex(0x195886), hex(0x258CB7), hex(0x1FBBE0), hex(0x29BBDC)};        // Blue Neon
    }
}
void MoveAccent(const Canvas& c, int theme) {
    static Accent from, to;
    static int now = -1;
    const ImGuiID id = c.Id("accent");
    if (now < 0) from = to = accent = AccentOf(theme), now = theme, c.Put(id, 1);
    if (theme != now) from = accent, to = AccentOf(theme), now = theme, c.Put(id, 0), c.Go(id, 1, motion::theme);        // the first picture shows some of the way
    const float t = c.Go(id, 1, motion::theme);
    for (auto part : {&Accent::left, &Accent::middle, &Accent::right, &Accent::ring}) accent.*part = mix(from.*part, to.*part, t);
}
void AccentFill(const Canvas& c, Box b, float r) {
    Quad q = c.Make(b, r, c.ctx->gpu ? c.ctx->gpu->Shader("accent") : -1);
    c.Effect(q.Set(0, accent.left).Set(1, accent.middle).Set(2, accent.right));
}

void ShellFonts(FontSet& f) {
    // InterText holds the letter widths of the original; what is left of the measured spacing is the track
    const auto add = [&](int face, int file, float size, float spacing, float at = 0) {
        f.Add(face, file, size, spacing - .0085f * size, 0, at);
        Sharpen(f, face, at);
    };
    add(fTitle, FONT_650, 21.6f, -.29f);
    add(fWorkspace, FONT_500, 11.8f, .35f);
    add(fSearch, FONT_500, 14.7f, .1f);
    add(fNav, FONT_450, 12.8f, .08f);
    add(fNavOn, FONT_550, 13.2f, .08f);
    for (int k : {0, smallFaces}) {
        const float at = k ? f.scale * smallScale : 0;
        add(fRow + k, FONT_500, 12.85f, .11f, at);
        add(fNote + k, FONT_400, 9.95f, .37f, at);
        add(fValue + k, FONT_550, 12.8f, .12f, at);
        add(fField + k, FONT_450, 12.8f, .13f, at);
        add(fSegment + k, FONT_500, 12.95f, .23f, at);
    }
    add(fList, FONT_500, 10.3f, .1f);
    add(fListOn, FONT_600, 10.2f, .1f);
    add(fTab, FONT_600, 11.4f, .1f);
    add(fTabOn, FONT_650, 11.2f, .1f);
    add(fCode, FONT_600, 10.5f, .1f);
    add(fStyle, FONT_500, 17.7f, 0);
    add(fTiny, FONT_600, 8.1f, 0);
    add(fTip, FONT_500, 11.2f, .1f);
    add(fHint, FONT_600, 10.85f, .34f);
    add(fButton, FONT_650, 11, .08f);
}
} // namespace reztools
