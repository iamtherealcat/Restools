#include "../settings/motion.hpp"
#include "../headers/icons.hpp"
#include "../headers/popups.hpp"
#include <map>
#include <utility>

namespace reztools {
namespace {
constexpr ImU32 bar = hex(0x26252C), half = hex(0x212027), quiet = hex(0x8F8C9A), field = hex(0x19181D), button = hex(0x1E1D23), raised = hex(0x2A2930);
constexpr const char* formats[]{"Hex", "RGB", "HSB"};
constexpr size_t most = 7;                                                  // colours that are kept
std::vector<Color> kept{Color::From(hex(0x6F46CD)), Color::From(hex(0x46A3CB)), Color::From(hex(0xCB4756)), Color::From(hex(0xCB4690)), Color::From(hex(0x47CD8D)), Color::From(hex(0xCDB948))};

// A colour that takes a moment to arrive. Every change begins anew from the place it has reached. What one sees on the way is
// brighter than this place, so a colour that is dragged seems to fall back at first; the original does the same.
struct Trail {
    Color goal, from, place;
    float since = -1;                                                       // below 0: it has not been seen yet
    Color To(const Color& next, float dt) {
        if (since < 0) from = place = goal = next, since = 1;
        if (next.Pack() != goal.Pack()) from = place, goal = next, since = 0;
        since = std::min(1.f, since + dt / motion::hue.seconds);
        const float t = motion::hue.curve(since);
        Color seen;
        for (auto part : {&Color::r, &Color::g, &Color::b, &Color::a}) {
            place.*part = lerp(from.*part, goal.*part, t);
            seen.*part = std::pow(lerp(std::pow(from.*part, 1.5f), std::pow(goal.*part, 1.5f), t), 1 / 1.5f);
        }
        return seen;
    }
};
struct Edit {
    float h = 0, s = 0, v = 0;                                              // of the colour that is edited, read anew in every frame
    int stop = 0, format = 0, chosen = 0;
    bool typing = false, looking = false;
    bool marked = false;                                                    // the text is chosen as a whole; it keeps what it says while the colour changes
    int age = 0;
    Trail hue, one, ends[2];                                                // of the field, of the colour beside the ground, of the ends of the gradient
    std::string text;
};
enum { Field = 1, Hues };                                                   // kinds of shaders/paint.hlsl
void Area(const Canvas& c, Box b, float r, int kind, ImU32 color = 0) {
    Quad q = c.Make(b, r, c.ctx->gpu ? c.ctx->gpu->Shader("paint") : -1);
    c.Effect(q.Set(0, color).Set(2, 0, 0, 0, float(kind)));
}
// a rail of all hues, or of the opacity of a colour, with a ring that shows what lies below it; returns true while it is dragged
bool Rail(const Canvas& c, const char* name, Box b, const Color* color, float& value) {
    if (color) {
        Paint way{*color, *color, true, 90};
        way.from.a = 0, way.to.a = 1;
        PaintFill(c, b, way, b.h / 2, pickerChecks);
    } else Area(c, b, b.h / 2, Hues);
    const float end = b.h / 2;
    const bool held = c.Drag(c.Id(name), b.Grow(2, 3));
    if (held) {
        value = ramp(b.x + end, b.Right() - end, c.Mouse().x);
        if (!color && value <= 0) value = 1;                                // red stands at the right end, as in load()
    }
    c.Ring(lerp(b.x + end, b.Right() - end, value), b.Center().y, 7.05f, white, 1.6f);
    return held;
}
std::string Written(const Color& color, const Edit& e) {
    const Color c = Numbers(color);
    if (e.format == 0) return Format("#%06X", c.Rgb24());
    if (e.format == 1) return Format("%d, %d, %d", int(c.r * 255 + .5f), int(c.g * 255 + .5f), int(c.b * 255 + .5f));
    return Format("%.0f, %.0f, %.0f", double(e.h * 360), double(e.s * 100), double(e.v * 100));
}
// reads what Written() writes; false when it is no colour
bool Understood(const std::string& text, int format, Color& out) {
    if (format == 0) {
        const char* digits = text.c_str() + (!text.empty() && text[0] == '#');
        if (std::strlen(digits) != 6) return false;
        char* end = nullptr;
        const unsigned v = unsigned(std::strtoul(digits, &end, 16));
        if (*end) return false;
        const float a = out.a;
        out = Seen(Color::From(hex(v))), out.a = a;
        return true;
    }
    float v[3]{};
    if (sscanf_s(text.c_str(), "%f%*[ ,]%f%*[ ,]%f", &v[0], &v[1], &v[2]) != 3) return false;
    const float a = out.a;
    out = Seen(format == 1 ? Color{unit(v[0] / 255), unit(v[1] / 255), unit(v[2] / 255), a} : Color::Hsv(unit(v[0] / 360), unit(v[1] / 100), unit(v[2] / 100), a));
    return true;
}
} // namespace

void OpenPicker(const Canvas& c, ImGuiID id, Box swatch, Paint& paint, bool opacity) {
    static constexpr float w = 243.8f, h = 369.8f, left = 8.45f, inner = 226.4f;
    static std::map<ImGuiID, Edit> edits;
    Edit* e = &(edits[id] = {});
    Paint* q = &paint;
    const Canvas k = Ground(c, swatch);
    Put(k, id, swatch, swatch.Right() + .8f, {w, h}, 6.85f, 26.2f, [q, e, opacity](Canvas& p, Popup& me) {
        const auto now = [&]() -> Color& { return q->gradient && e->stop ? q->to : q->from; };
        const auto load = [&] {
            // as in the original: red stands at the right end of the rail, and what has no hue falls back to its left end
            float hue = 0;
            Numbers(now()).ToHsv(hue, e->s, e->v);
            e->h = e->s <= 0 || e->v <= 0 ? 0 : hue > .0007f ? hue : 1;       // less than a step of a colour of eight bits is red as well
        };
        const auto put = [&] {
            const float a = now().a;
            now() = Seen(Color::Hsv(std::min(e->h, .9999f), e->s, e->v, a));
            load();
        };
        load();
        const bool opened = e->age++ == 0;
        const bool found = e->looking && ImGui::IsMouseClicked(0);           // the dropper has its colour
        if (found) {
            if (lookAt) lookAt(ImGui::GetIO().MousePos, now());
            e->looking = e->typing = e->marked = me.keep = false, p.ctx->taken = true;
            load();
        }
        p.Begin();
        p.Shadow({0, 0, w, h}, 9, 9, rgb(0, 0, 0, 60), {0, 4});
        p.Fill({0, 0, w, h}, tone::picker, 9);

        const auto tab = [](int i) { return Box{8.4f + 113.15f * float(i), 8, 113.15f, 31.3f}; };
        for (int i = 0; i < 2; i++)
            if (p.Click(p.Id("tab", i), tab(i)) && q->gradient != (i == 1)) {
                // one colour begins as the end that was chosen; the gradient comes back as it was
                q->gradient = i == 1;
                if (i) q->from = q->stops[0], q->to = q->stops[1];
                else q->stops[0] = q->from, q->stops[1] = q->to, q->from = q->stops[e->stop];
                e->ends[0] = e->ends[1] = {}, e->marked = false;
                load();
            }
        p.Fill({8.4f, 8, 226.3f, 31.3f}, bar, 9);
        p.Fill({q->gradient ? 122.2f : 10.4f, 10.3f, 110.6f, 26.7f}, half, 7);
        for (int i = 0; i < 2; i++) {
            const bool on = q->gradient == (i == 1);
            p.Text(tab(i).Center().x + (i ? -.75f : .75f), tab(i).Center().y + .1f, i ? "Gradient" : "Color", on ? white : quiet, on ? fTabOn : fTab, .5f);
        }

        const Box area{left, 47.9f, inner, 154.4f};
        // another hue does not jump, it comes through grey
        Area(p, area, 8, Field, e->hue.To(Seen(Color::Hsv(std::min(e->h, .9999f), 1, 1)), p.ctx->dt).Pack());
        if (p.Drag(p.Id("area"), area)) {
            const ImVec2 m = p.Mouse();
            e->s = ramp(area.x, area.Right(), m.x), e->v = 1 - ramp(area.y, area.Bottom(), m.y);
            put();
        }
        const auto inside = [](float from, float to, float v) { return std::clamp(v, from + 8.2f, to - 8.2f); };
        p.Ring(inside(area.x, area.Right(), lerp(area.x, area.Right(), e->s)), inside(area.y, area.Bottom(), lerp(area.Bottom(), area.y, e->v)), 7.4f, white, 1.65f);

        const Color arriving = e->one.To(now(), p.ctx->dt);                  // the rail of the opacity takes its time as well
        if (q->gradient) {
            const Box way{30.2f, 210.5f, 182.8f, 15.4f};
            const Color ends[]{e->ends[0].To(q->from, p.ctx->dt), e->ends[1].To(q->to, p.ctx->dt)};
            PaintFill(p, way, {ends[0], ends[1], true, 90}, way.h / 2, {});
            for (int i = 0; i < 2; i++) {
                const Color& s = i ? q->to : q->from;
                const Box chip{i ? 219.2f : 8.4f, 210.5f, 15.45f, 15.4f};
                const float x = i ? way.Right() - 7.7f : way.x + 7.7f, y = way.Center().y;
                Paint one{s, s};
                PaintFill(p, chip, one, 3, {});
                if (i == e->stop) {
                    p.Frame(chip, white, 3, 2);
                    p.Disc(x, y, 7, alpha(ends[i].Pack(), .5f));
                    p.Ring(x, y, 7.92f, white, 2.75f);
                } else p.Ring(x, y, 7.05f, mix(s.Pack(), white, .4f), 1.5f);
                if (p.Click(p.Id("chip", i), chip.Grow(2)) || p.Click(p.Id("grip", i), Box::Around({x, y}, 22, 22))) e->stop = i, load();
            }
            if (Rail(p, "hue", {8.4f, 233.7f, 226.4f, 15.6f}, nullptr, e->h)) put();
            if (opacity) Rail(p, "opacity", {8.4f, 257.5f, 226.4f, 15.6f}, &arriving, now().a);
            // the dot shows where the gradient begins
            p.Text(8.4f, 301.4f, "Direction", white, fTabOn);
            const Box pad{157.7f, 276.8f, 79, 43.5f};
            p.Fill(pad, tone::track, 5);
            p.Begin();
            for (int i = 0; i < 7; i++) p.Fill({pad.x + 10.1f + 9.46f * float(i), pad.y, 1, pad.h}, hex(0x232228));
            for (int i = 0; i < 4; i++) p.Fill({pad.x, pad.y + 12.9f + 8.05f * float(i), pad.w, 1}, hex(0x232228));
            p.End({.box = pad, .left = 9, .top = 10, .right = 9, .bottom = 6});
            constexpr float rx = 33.3f, ry = 16.6f;
            if (p.Drag(p.Id("pad"), pad)) {
                const ImVec2 m = p.Mouse();
                q->angle = std::atan2(-(m.x - pad.Center().x) / rx, (m.y - pad.Center().y) / ry) * 180 / pi;
                if (q->angle < 0) q->angle += 360;
            }
            const float turn = q->angle * pi / 180;
            p.Disc(pad.Center().x - std::sin(turn) * rx, pad.Center().y + std::cos(turn) * ry, 3.6f, white);
        } else {
            // the ground alone beside the colour over it
            const Box both{8.4f, 210.6f, 49.3f, 51.2f};
            const Paint ground{{1, 1, 1, 0}, {1, 1, 1, 0}}, one{arriving, arriving};
            PaintFill(p, both, ground, 7.8f, pickerChecks);
            {
                const Clip right(p, {both.x + 24.7f, both.y, both.w, both.h});
                PaintFill(right, both, one, 7.8f, pickerChecks);
            }
            if (Rail(p, "hue", {66.4f, opacity ? 217.7f : 227.7f, 168.5f, 15.4f}, nullptr, e->h)) put();
            if (opacity) Rail(p, "opacity", {66.2f, 239.1f, 168.8f, 15.5f}, &arriving, now().a);

            const Box dropper{8.4f, 271.8f, 38.5f, 33}, line{59, 271.8f, 176, 33}, kind{59, 271.8f, 46, 33};
            p.Fill(dropper, e->looking || p.Hot(dropper) ? raised : button, 7);
            Icon(p, dropper.Center().x + .4f, dropper.Center().y - .85f, icon::eyedropper, e->looking ? accent.ring : white, 15);
            if (p.Click(p.Id("dropper"), dropper)) e->looking = me.keep = true;
            p.Fill(line, field, 7);
            p.Fill(kind, p.Hot(kind) ? raised : button, 7);
            p.Text(kind.Center().x - .9f, kind.Center().y - 1.4f, formats[e->format], white, fCode, .5f);
            if (p.Click(p.Id("kind"), kind)) e->format = (e->format + 1) % 3, e->typing = e->marked = false;

            // the text is chosen when the picker opens, so another value can be typed at once; a drag takes the keys for a while
            const Box code{114.4f, line.y - 1.3f, 118, line.h};
            if (opened || (!e->typing && !e->marked)) e->text = Written(now(), *e);
            if (opened) e->marked = true;
            if (e->marked && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) me.open = false;       // nothing was typed that the key could take back
            if (e->marked && !e->typing && !p.ctx->active) ImGui::SetKeyboardFocusHere();
            if (e->marked) {
                // the field itself would show its caret behind the marked text
                p.Fill({code.x - .3f, code.Center().y - 7, p.Width(e->text, fCode) + .9f, 13.8f}, hex(0x3F5A84));
                p.Text(code.x, code.Center().y, e->text, white, fCode);
            }
            if (p.Field(p.Id("code"), code, e->text, "", e->marked ? 0 : white, quiet, fCode, ImGuiInputTextFlags_CharsUppercase | ImGuiInputTextFlags_AutoSelectAll, 13) && !found && Understood(e->text, e->format, now())) load();
            const bool before = std::exchange(e->typing, ImGui::IsItemActive());
            if (const auto* state = before && e->typing ? ImGui::GetInputTextState(ImGui::GetActiveID()) : nullptr)
                e->marked = state->HasSelection() && std::abs(state->GetSelectionEnd() - state->GetSelectionStart()) == int(e->text.size());
        }

        for (size_t i = 0; i < kept.size(); i++) {
            const float x = 21.8f + 32.92f * float(i), y = 346.25f;
            const Box b = Box::Around({x, y}, 28, 28);
            p.Disc(x, y, 13.35f, kept[i].Opaque());
            if (int(i) == e->chosen) p.Ring(x, y, 12.33f, white, 2.05f);
            if (p.Click(p.Id("kept", int(i)), b)) {
                const float a = now().a;
                now() = kept[i], now().a = a, e->chosen = int(i), e->typing = e->marked = false;
                load();
            }
        }
        if (kept.size() < most) {
            const float x = 21.8f + 32.92f * float(kept.size()), y = 346.25f;
            const Box b = Box::Around({x, y}, 26, 26);
            const bool over = p.Hot(b);
            p.Ring(x, y, 12.5f, over ? hex(0x4A4A4E) : hex(0x2C2C2E), 1);
            Icon(p, x, y, icon::plusSwatch, over ? hex(0xA0A0A4) : hex(0x5C5B5F), 15);
            if (p.Click(p.Id("add"), b)) kept.push_back(now()), kept.back().a = 1, e->chosen = int(kept.size()) - 1;
        }
        p.End(Entrance(me, {w, h}));
    });
}
} // namespace reztools
