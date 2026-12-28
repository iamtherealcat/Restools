#include "../headers/controls.hpp"
#include "../settings/motion.hpp"
#include "../headers/icons.hpp"
#include "../headers/popups.hpp"

namespace reztools {
namespace {
int Shader(const Canvas& c, const char* name) { return c.ctx->gpu ? c.ctx->gpu->Shader(name) : -1; }
} // namespace

void Rule(const Canvas& c, float x, float y, float w, ImU32 color, float h) {
    h = std::max(h, 1 / c.z);
    c.Fill({x, y - h / 2, w, h}, color);
}
void Point(const Canvas& c, Box b, ImGuiMouseCursor shape) { if (c.Hot(b)) ImGui::SetMouseCursor(shape); }
void Icon(const Canvas& c, float x, float y, const Shape& shape, ImU32 color, float size, float stroke) { c.Glide(true, true).Symbol(x, y, shape, color, size, stroke); }
float Turn(const Canvas& c, ImGuiID id, float goal, const Way& way) {
    const auto it = c.ctx->moves.find(id);
    const bool anew = it != c.ctx->moves.end() && it->second.goal != goal;
    const float now = c.Go(id, goal, way);
    if (!anew) return now;
    auto& m = c.ctx->moves[id];
    m.t = unit(motion::head / way.seconds);
    return m.now = lerp(m.from, m.goal, way.curve(m.t));
}
std::string Amount(float value, std::string_view unit) { return Format("%.0f%.*s", double(value), int(unit.size()), unit.data()); }

void PaintFill(const Canvas& c, Box b, const Paint& paint, float r, const Checks& ground, float steep) {
    const Color& to = paint.gradient ? paint.to : paint.from;
    const float turn = paint.angle * pi / 180;                      // as in CSS: 0 up, 90 to the right
    Quad q = c.Make(b, r, Shader(c, "paint"));
    q.Set(0, paint.from.Pack()).Set(1, to.Pack()).Set(2, std::sin(turn), -std::cos(turn), paint.from.a < 1 || to.a < 1 ? ground.cell * c.z : 0, 0);
    c.Effect(q.Set(3, ground.first).Set(4, ground.second).Set(5, steep));
}

bool Switch(const Canvas& c, ImGuiID id, float right, float y, bool& on) {
    constexpr float w = 45, h = 25, end = 12.1f, margin = 6;
    const Box track{right - w, y - h / 2, w, h};
    const bool hit = c.Click(id, track.Grow(3));
    if (hit) on = !on;
    Point(c, track.Grow(3));
    const float goal = on ? 1.f : 0.f;
    c.Bounce(sub(id, 1), goal, motion::stiff, motion::damp);
    if (hit) c.ctx->springs[sub(id, 1)].Step(goal, motion::stiff, motion::damp, motion::head);
    const float at = lerp(track.x + end, track.Right() - end, c.ctx->springs[sub(id, 1)].x);
    const Box all = track.Grow(margin);
    Quad q = c.Make(all, 0, Shader(c, "switch"));
    // the light is switched, only the ring takes its time
    q.Set(0, tone::track).Set(1, mix(tone::ring, accent.ring, Turn(c, sub(id, 2), goal, motion::ring))).Set(2, accent.ring).Set(3, (at - all.x) * c.z, (y - all.y) * c.z, goal, c.z);
    c.Effect(q.Set(4, 9.23f * c.z, 3.74f * c.z, .18f).Set(5, 14 * c.z, .1f, margin * c.z, h / 2 * c.z));
    return hit;
}

bool RoundSwitch(const Canvas& c, ImGuiID id, float x, float y, bool& on) {
    const Box all = Box::Around({x, y}, 28, 28);
    const bool hit = c.Click(id, all);
    if (hit) on = !on;
    Point(c, all);
    if (on) {
        // the disc is there at once, the ring grows and takes on its colour
        const float k = c.Tween(sub(id, 1), true, motion::ringGrow), lit = c.Go(sub(id, 2), 1, motion::ring);
        const float outer = lerp(7.1f, 8.8f, ease::cssOut(k)), hole = lerp(3.15f, 5.35f, ease::cssOut(k));
        c.Disc(x, y, 13.4f, mix(tone::track, accent.ring, .07f));
        c.Disc(x, y, hole + .5f, mix(tone::track, accent.ring, .15f));
        c.Ring(x, y, (outer + hole) / 2, mix(tone::ring, accent.ring, lit), outer - hole);
    } else {
        c.Set(sub(id, 1), 0), c.Put(sub(id, 2), 0);
        c.Disc(x, y, 13, tone::track);
        c.Disc(x, y, 3.2f, hex(0x33313C));
    }
    return hit;
}

float ValueSpace(const Canvas& c, std::string_view text, int faces) { return std::max(faces ? 44.8f : 43.7f, 6 + c.Width(text, fValue + faces)); }
bool Slider(const Canvas& c, ImGuiID id, float x, float y, float w, float& value, float min, float max, std::string_view unit, int faces) {
    constexpr float h = 19.45f, grip = 9.65f;
    const Box rail{x, y - h / 2, w, h};
    const float before = value;
    if (c.ctx->active == id) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    else Point(c, rail.Grow(0, 3), ImGuiMouseCursor_ResizeEW);
    if (c.Drag(id, rail.Grow(0, 3))) value = std::round(lerp(min, max, ramp(x + h - grip, x + w - grip, c.Mouse().x)));
    const float fill = lerp(h, w, ramp(min, max, value));
    c.Fill(rail, tone::track, h / 2);
    AccentFill(c, {rail.x, rail.y, fill, h}, h / 2);
    c.Ring(x + fill - grip, y, 6.5f, white, 2.1f);
    const std::string text = Amount(value, unit);
    c.Text(x - ValueSpace(c, text, faces), y - 1, text, tone::text, fValue + faces);
    return value != before;
}

bool Selector(const Canvas& c, ImGuiID id, Box track, const std::vector<std::string>& options, int& choice, int face) {
    constexpr float round = 7.7f, pad = 12.5f;
    struct Plate { float fromX = 0, fromW = 0, x = 0, w = 0, since = 9; int goal = -1; };
    static std::unordered_map<ImGuiID, Plate> plates;
    Plate& p = plates[id];
    const int n = int(options.size()), before = choice;
    const float slot = track.w / float(n);
    c.Fill(track, tone::track, round);
    for (int i = 0; i < n; i++) if (c.Click(sub(id, i), {track.x + slot * float(i), track.y, slot, track.h})) choice = i;
    const Box to{track.x + slot * float(choice), track.y, slot, track.h};
    if (p.goal < 0) p.goal = choice;
    if (p.goal != choice) p.goal = choice, p.fromX = p.x, p.fromW = p.w, p.since = motion::head;
    else p.since += c.ctx->dt;
    // the plate first reaches from the old place to the new one, then it shrinks to it
    const float left = std::min(p.fromX, to.x), right = std::max(p.fromX + p.fromW, to.Right()), first = motion::reach.seconds;
    const Box old{p.fromX, track.y, p.fromW, track.h}, both{left, track.y, right - left, track.h};
    Box plate = to, seen = to.Grow(1);
    if (p.since < first) plate = lerp(old, both, motion::reach.curve(p.since / first)), seen = plate.Grow(1);
    else if (p.since < first + motion::follow.seconds) {
        plate = lerp(both, to, motion::follow.curve((p.since - first) / motion::follow.seconds));
        seen = {plate.x, plate.y - 1, to.w, plate.h + 2};           // it is cut to its final width, so one end is square for a moment
    }
    p.x = plate.x, p.w = std::min(plate.w, seen.w);
    {
        const Clip k(c, seen);
        AccentFill(k, plate, round);
    }
    for (int i = 0; i < n; i++) c.Text(track.x + slot * float(i) + pad, track.Center().y - .8f, options[size_t(i)], i == choice ? tone::text : tone::option, face);
    return choice != before;
}

bool ListField(const Canvas& c, ImGuiID id, Box f, const std::vector<std::string>& options, int choice, bool open, int faces, float pad, float arrow) {
    const bool hit = c.Click(id, f);
    open |= hit;
    Point(c, f);
    c.Fill(f, tone::track, 7.7f);
    if (choice >= 0 && choice < int(options.size())) {
        const Clip k(c, {f.x, f.y, f.w - 35, f.h});       // a long name is cut without a sign
        k.Text(f.x + pad, f.Center().y - .6f, options[size_t(choice)], tone::text, fField + faces);
    }
    // the original turns the arrow around the middle of a box in which it does not stand in the middle
    Icon(c, f.Right() - (faces ? 17.4f : arrow) + (open ? 2.4f : 0), f.Center().y + (faces ? 0 : .7f) - (open ? 2.3f : 0), open ? icon::chevronUp : icon::chevronDown, tone::text, 13.3f, 1.35f);
    return hit;
}

bool Swatch(const Canvas& c, ImGuiID id, float x, float y, Paint& paint, float size, bool opacity) {
    const Box b = Box::Around({x, y}, size, size);
    PaintFill(c, b.Move(.13f, 0), paint, 2.6f, swatchChecks, 1.25f);
    Point(c, b.Grow(4));
    if (!c.Click(id, b.Grow(4))) return false;
    OpenPicker(c, sub(id, 1), b, paint, opacity);
    return true;
}

bool Gear(const Canvas& c, ImGuiID id, float x, float y, bool open) {
    const Box b = Box::Around({x, y}, 24, 24);
    Icon(c, x, y, icon::gear, !open && c.Hot(b) ? tone::gearOver : tone::gear, 17.5f);
    return c.Click(id, b);
}

float Info(const Canvas& c, ImGuiID id, float x, float y, std::string_view text) {
    const float at = x + 12.3f;
    const Box b = Box::Around({at, y}, 16, 16);
    const bool hot = c.Hot(b);
    Icon(c, at, y, icon::info, hot ? tone::gearOver : tone::info, 12.5f);
    float* rest = c.ctx->store.GetFloatRef(sub(id, 2), 0);
    *rest = hot ? *rest + c.ctx->dt : 0;
    if (*rest > motion::tipWait) Hint(c, sub(id, 3), {at, y - 8}, text);
    return at + 6;
}

bool ValueField(const Canvas& c, ImGuiID id, Box b, float& value, float min, float max, std::string_view unit, int face) {
    const ImGuiID typing = sub(id, 1), held = sub(id, 2), slid = sub(id, 3);
    const float before = value;
    Point(c, b, ImGuiMouseCursor_ResizeEW);
    const Box frame = b.Move(0, .7f);                                       // the text stands above the middle of its field
    c.Fill(frame, hex(0x131417), 5.5f);
    c.Frame(frame, c.Hot(b) || c.ctx->active == id || c.Get(typing) > 0 ? hex(0x3A3B40) : tone::outline, 5.5f, 1.25f);
    auto& text = c.ctx->texts[id];
    if (c.Get(typing) > 0) {
        if (c.Get(typing) < 2) ImGui::SetKeyboardFocusHere(), c.Set(typing, 2);
        const float left = b.Center().x - c.Width(text, face) / 2;           // to the end of the box, so that another digit does not push the text away
        c.Field(sub(id, 5), {left, b.y, b.Right() - left, b.h}, text, "", tone::text, 0, face, ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_AutoSelectAll, 5);
        if (ImGui::IsItemDeactivated()) {
            if (!text.empty()) value = std::clamp(float(std::atof(text.c_str())), min, max);
            c.Set(typing, 0);
        }
        return value != before;
    }
    // drag it sideways, or click it and type
    if (c.Drag(id, b)) {
        if (ImGui::IsMouseClicked(0)) c.Set(held, value), c.Set(slid, 0);
        const float way = c.Mouse().x - c.ctx->grab.x;
        if (std::abs(way) > 3) c.Set(slid, 1);
        if (c.Get(slid) > 0) value = std::clamp(std::round(c.Get(held) + way * (max - min) / 200), min, max);
    } else if (c.ctx->dropped == id && c.Get(slid) <= 0) text = Format("%.0f", double(value)), c.Set(typing, 1);
    c.Text(b.Center().x, b.Center().y, Amount(value, unit), tone::text, face, .5f);
    return value != before;
}
} // namespace reztools
