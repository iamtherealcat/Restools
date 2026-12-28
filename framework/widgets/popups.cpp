#include "../headers/popups.hpp"
#include "../settings/motion.hpp"
#include "../headers/icons.hpp"

namespace reztools {
// the canvas of the window, and a box of another canvas on it
Canvas Ground(const Canvas& c, Box& b) {
    const Box p = c.Pixels(b);
    Canvas k = c;
    k.pos = {shell.box.x, shell.box.y}, k.z = shell.z;
    b = {(p.x - k.pos.x) / k.z, (p.y - k.pos.y) / k.z, p.w / k.z, p.h / k.z};
    return k;
}
// Opens a window of this size with its right end at `right`, `down` below the box, or `up` above it where the menu ends before
Popup& Put(const Canvas& k, ImGuiID id, Box b, float right, ImVec2 size, float down, float up, std::function<void(Canvas&, Popup&)> draw) {
    const float end = (shell.box.h / k.z), under = b.Bottom() + down, over = b.y - up - size.y;
    const bool above = under + size.y > end && over > 0;
    Popup& p = k.Open(id, {right - size.x, above ? over : under, size.x, size.y}, std::move(draw));
    p.in = motion::smallIn, p.out = motion::smallOut;
    if (above) p.foot = p.pos.y + size.y * p.z;
    return p;
}

namespace {
void Radio(const Canvas& c, float x, float y) {
    c.Ring(x, y, 4.45f, white, 1.35f);
    c.Disc(x, y, 2.3f, white);
}
constexpr ImU32 bad = hex(0xE63A40), fair = hex(0xF8DF52), good = hex(0x43D23E), empty = hex(0xFFFFFF, .19f);
constexpr ImU32 Block(int i, int yellow) { return i < 3 ? bad : i < 3 + yellow ? fair : i < 4 + yellow ? good : empty; }

// a style of a bar on its tile, around (x, y); `on`: how far it is chosen
void StyleArt(const Canvas& c, int style, float x, float y, float on) {
    switch (style) {
    case 0:
        c.Fill({x - 2.6f, y - 14.6f, 5.2f, 29.2f}, mix(hex(0xFFFFFF, .34f), alpha(bad, .43f), on), 2.6f);
        c.Fill({x - 2.6f, y + 1.9f, 5.2f, 12.7f}, hex(0x62E03C), 2.6f);
        break;
    case 1:
        for (int i = 0; i < 9; i++) c.Fill({x - 3.3f, y + 14.5f - 3.88f * float(i), 6.6f, 2.5f}, Block(i, 3), .4f);
        break;
    case 2: c.Text(x, y, "75", mix(hex(0x4C4D54), white, on), fStyle, .5f); break;
    case 3: c.Text(x, y, "75", white, fField, .5f); break;
    case 4:
        for (int i = 0; i < 10; i++) c.Fill({x - 20.8f + 4.24f * float(i), y - 3.1f, 2.9f, 6.1f}, Block(i, 4), .4f);
        break;
    default:
        c.Text(x, y - 7, "75", white, fTiny, .5f);
        for (int i = 0; i < 9; i++) c.Fill({x - 18.6f + 4.26f * float(i), y + .6f, 2.9f, 5.6f}, Block(i, 3), .4f);
    }
}
} // namespace

LayerStyle Entrance(const Popup& me, ImVec2 size) {
    // the way of the spring as a formula of the time, so that it begins with the window
    const float decay = motion::damp / 2, w = std::sqrt(motion::stiff - decay * decay), a = me.age;
    const float k = me.open ? 1 - std::exp(-decay * a) * (std::cos(w * a) + decay / w * std::sin(w * a)) : 1;
    return {.box = {-24, -24, size.x + 48, size.y + 48}, .opacity = me.open ? me.t : 1 - motion::smallFade(1 - me.t), .scale = lerp(motion::smallFrom, 1, k), .pivot = {0, size.y}};
}

void OpenList(const Canvas& c, ImGuiID id, Box field, std::vector<std::string> options, int choice, std::function<void(int)> pick) {
    static constexpr float w = 107.5f, line = 22.5f, top = 2.95f, bottom = -.45f;
    const Canvas k = Ground(c, field);
    const float h = line * float(options.size()) + top + bottom;
    Put(k, id, field, field.Right() + .5f, {w, h}, 6.6f, 5, [=, options = std::move(options), pick = std::move(pick)](Canvas& p, Popup& me) {
        p.Begin();
        p.Fill({0, 0, w, h}, tone::list, 7);
        const ImGuiID over = p.Id("over");                  // the entry under the pointer stays white while the list fades, the mark stays with the old choice
        if (me.open) p.Set(over, -1);
        for (int i = 0; i < int(options.size()); i++) {
            const Box l{0, top + line * float(i), w, line};
            if (me.open && p.Hot(l)) p.Set(over, float(i));
            const bool on = i == choice, hot = p.Get(over) == float(i);
            {
                const Clip text(p, {0, l.y, w - 29.5f, line});
                text.Text(10.6f, l.Center().y, options[size_t(i)], on || hot ? tone::text : tone::entry, on ? fListOn : fList);
            }
            if (on) Icon(p, w - 15.6f, l.Center().y - .3f, icon::check, tone::second, 10, .85f);
            if (p.Click(p.Id("pick", i), l)) pick(i), p.ctx->Close(p.seed), me.t -= p.ctx->dt / me.out;       // it fades from now on
        }
        p.End(Entrance(me, {w, h}));
    });
}

void OpenTiles(const Canvas& c, ImGuiID id, Box field, Row row) {
    static constexpr float w = 216, tile = 66, pitch = 70, side = 4.45f, pad = 5, low = 29.2f;
    const Canvas k = Ground(c, field);
    const float h = 2 * pad + pitch + (row.tiles ? low : tile);
    Put(k, id, field, field.Right() + .1f, {w, h}, 6.8f, 7, [=, row = std::move(row)](Canvas& p, Popup& me) {
        static const Shape* const boxes[]{&icon::boxRect, &icon::boxRounded, &icon::boxCorners, &icon::box3d, &icon::box3dcorners, &icon::boxCylinder};
        p.Begin();
        p.Fill({0, 0, w, h}, tone::tiles, 10.5f);
        for (int i = 0; i < 6; i++) {
            const Box t{side + pitch * float(i % 3), pad + pitch * float(i / 3), tile, row.tiles && i > 2 ? low : tile};
            const float on = Turn(p, p.Id("on", i), *row.choice == i ? 1.f : 0.f, motion::choice);
            if (on > 0) AccentFill(p.Fade(on), t, 5.6f);
            // the mark changes at once, the plate below it fades; an empty ring stays on it for this time
            const ImVec2 mark = t.h > low ? ImVec2{t.Right() - 9.9f, t.y + 10} : ImVec2{t.Right() - 8, t.y + 8};
            if (*row.choice == i) Radio(p, mark.x, mark.y);
            else if (on > 0) p.Ring(mark.x, mark.y, 4.4f, tone::tiles, 1.2f);
            if (row.tiles) StyleArt(p, i, t.Center().x, t.Center().y, on);
            else Icon(p, t.Center().x - (i == 5 ? 2.f : 0.f), t.Center().y, *boxes[i], white, 32);
            Point(p, t);
            if (p.Click(p.Id("tile", i), t)) *row.choice = i;
        }
        p.End(Entrance(me, {w, h}));
    });
}

void Hint(const Canvas& c, ImGuiID id, ImVec2 at, std::string_view text) {
    c.Set(id, float(c.ctx->frame));
    if (c.IsOpen(id)) return;
    constexpr float padX = 9, h = 26;
    Box spot{at.x, at.y, 0, 0};
    const Canvas k = Ground(c, spot);
    const float w = k.Width(text, fTip) + 2 * padX;
    auto& p = k.Open(id, {spot.x - w / 2, spot.y - h - 4, w, h}, [=, text = std::string(text)](Canvas& p, Popup& me) {
        if (float(p.ctx->frame) - p.Get(p.seed) > 1) me.open = false;       // the pointer has left the sign
        p.Begin();
        p.Fill({0, 0, w, h}, tone::tiles, 7);
        p.Frame({0, 0, w, h}, hex(0x2C2B31), 7);
        p.Text(padX, h / 2, text, hex(0xD8D8DC), fTip);
        p.End({.box = {-4, -4, w + 8, h + 8}, .opacity = me.t, .shift = {0, 3 * (1 - me.t)}});
    });
    p.in = motion::tip.seconds, p.out = motion::tip.seconds, p.keep = true, p.swallow = false;
}
} // namespace reztools
