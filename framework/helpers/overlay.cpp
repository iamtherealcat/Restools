#include "../headers/overlay.hpp"
#include "../headers/host.hpp"
#include "../settings/sharp.hpp"
#include "../settings/theme.hpp"
#include "../data/ids.h"
#include "../data/scene_ids.h"
#include "../headers/popups.hpp"

namespace reztools {
namespace {
constexpr float halfW = .3215f, halfD = .2396f, tall = 1.738f;      // of the box around the figure
constexpr float health = .75f, armor = .5f;                     // the values of the sample player
constexpr float gap = 6.5f, between = 5;                        // from the box to the first part, from part to part
constexpr float border = 1, dim = .6f;                          // dark edge of all parts
constexpr float rate = 15;                                      // 1 / s: a part glides to its place
constexpr float front = 9;                                      // 1 / s: the figure turns to the viewer while a part is moved
constexpr float gunH = 15, nameH = 16.8f, valueH = 14.4f, dot = 7.2f, dots = 31.2f;
int boxShader = -1, fName = 0, fGun = 0, fNumber = 0, fMini = 0, fSide = 0;

enum Style { Bar, Blocks, Number, Plain, Strip, NumberStrip };
bool Long(int style) { return style <= Blocks; }                // as long as the side it stands on

// The colours of the parts belong to what they show until another one is chosen
Paint Own(const Paint& chosen, ImU32 usual) {
    const Paint first;
    const auto same = [](const Color& a, const Color& b) { return a.Pack() == b.Pack(); };
    if (chosen.gradient || !same(chosen.from, first.from)) return chosen;
    Paint p;
    p.from = p.to = Color::From(usual);
    return p;
}
ImVec2 Way(const Paint& p) { return {std::sin(p.angle * pi / 180), -std::cos(p.angle * pi / 180)}; }
ImU32 At(const Paint& p, float u, float v) {
    if (!p.gradient) return p.from.Pack();
    const ImVec2 d = Way(p);
    return mix(p.from.Pack(), p.to.Pack(), unit((u - .5f) * d.x + (v - .5f) * d.y + .5f));
}
// gives everything that was drawn since `first` the colours of a paint that runs over the box (pixels)
void Dye(const Canvas& c, int first, Box b, const Paint& paint) {
    b = c.Pixels(b);
    for (int i = first; i < c.dl->VtxBuffer.Size; i++) {
        ImDrawVert& v = c.dl->VtxBuffer[i];
        const ImU32 color = At(paint, (v.pos.x - b.x) / b.w, (v.pos.y - b.y) / b.h);
        v.col = alpha(color, float(v.col >> 24) / 255);
    }
}
void Say(const Canvas& c, float x, float y, std::string_view text, const Paint& paint, int face) {
    const float w = c.Width(text, face);
    c.Text(x, y + 1, text, rgb(0, 0, 0, 200), face);
    const int first = c.dl->VtxBuffer.Size;
    c.Text(x, y, text, white, face);
    Dye(c, first, {x, y - 6, w, 12}, paint);
}
std::string NameOf(const Esp& e) { return e.name && e.team ? "Mint \xC2\xB7 Enemy" : e.name ? "Mint" : "Enemy"; }
constexpr ImU32 low = hex(0xE03A3C), fair = hex(0xECDD45), good = hex(0x3FDC40), empty = rgb(255, 255, 255, 56);
} // namespace

bool Overlay::Start(Gpu& gpu) { return gpu.AddShader("scene_box", ResourceText(SCENE_BOX)) && (boxShader = gpu.Shader("scene_box")) >= 0; }

void Overlay::Fonts(FontSet& f, int first) {
    const auto add = [&](int& face, int file, float size, float spacing) { f.Add(face = first++, file, size, spacing - .0085f * size), Sharpen(f, face); };
    f.floating = true;                                          // the whole overlay floats up and down
    add(fName, FONT_600, 12.4f, .4f);
    add(fGun, FONT_500, 11.4f, .4f);
    add(fNumber, FONT_600, 12.4f, .3f);
    add(fMini, FONT_600, 9, 0);
    f.floating = false;
    add(fSide, FONT_600, 10.5f, .6f);
}

// ---------------------------------------------------------------- places
void Overlay::Arrange(const Canvas& p, const Esp& esp) {
    const bool on[parts]{esp.health, esp.armor, esp.weapon, esp.name || esp.team, esp.grenades};
    for (int i = 0; i < parts; i++) items[i].on = on[i];
    for (int side = 0; side < 4; side++) {
        const bool upright = side == Left || side == Right;
        // bars stand next to the box; below it the texts do
        std::vector<int> order;
        for (int i = 0; i < parts; i++) if (items[i].on && i != held && esp.side[i] == side) order.push_back(i);
        const auto key = [&](int i) { return (i <= Armor ? side == Bottom ? 100 : 0 : i == Grenades ? 40 : 50) + esp.rank[i]; };
        std::sort(order.begin(), order.end(), [&](int a, int b) { return key(a) < key(b); });
        float out = gap, column = 0, line = 0;                  // distance from the box; beside it texts stand below each other
        bool any = false;
        for (int i : order) {
            const int style = i == Health ? esp.healthStyle : i == Armor ? esp.armorStyle : -1;
            Box& g = items[i].goal;
            if (style >= 0 && Long(style)) {
                const float thick = style == Bar ? 4 : 6.44f;
                g = upright ? Box{side == Left ? box.x - out - thick : box.Right() + out, box.y, thick, box.h} : Box{box.x, side == Top ? box.y - out - thick : box.Bottom() + out, box.w, thick};
                out += thick + between, any = true;
                continue;
            }
            ImVec2 size;
            if (style >= 0) size = style == Strip ? ImVec2{42, 6.4f} : ImVec2{style == NumberStrip ? 38.f : p.Width("75", fNumber), style == NumberStrip ? 18.f : valueH};
            else if (i == Grenades) size = {dots, upright ? gunH : dot};
            else size = {p.Width(i == Weapon ? "M4A4" : NameOf(esp), i == Weapon ? fGun : fName), i == Weapon ? gunH : nameH};
            if (style >= 0) {                                   // a value stands in the middle of the side
                g = upright ? Box{side == Left ? box.x - out - size.x : box.Right() + out, box.Center().y - size.y / 2, size.x, size.y}
                            : Box{box.Center().x - size.x / 2, side == Top ? box.y - out - size.y : box.Bottom() + out, size.x, size.y};
                if (!upright) out += size.y + 2;
                else column = std::max(column, size.x);
            } else if (upright) {
                g = {side == Left ? box.x - out - size.x : box.Right() + out, box.y + line, size.x, size.y};
                line += size.y, column = std::max(column, size.x);
            } else {
                g = {box.Center().x - size.x / 2, side == Top ? box.y - out - size.y : box.Bottom() + out, size.x, size.y};
                out += size.y + (i == Grenades ? 4 : side == Bottom ? between : 0);
            }
            any = true;
        }
        const float edge = !any ? 2 : upright ? (column > 0 ? out + column + 2.5f : out - between + 2.5f) : out - (side == Bottom ? 4 : 2);
        const float deep = 15, more = 4;
        zones[side] = side == Left ? Box{box.x - edge - deep, box.y - more, deep, box.h + 2 * more} : side == Right ? Box{box.Right() + edge, box.y - more, deep, box.h + 2 * more}
                    : side == Top ? Box{box.x - more, box.y - edge - deep, box.w + 2 * more, deep} : Box{box.x - more, box.Bottom() + edge, box.w + 2 * more, deep};
    }
}

// ---------------------------------------------------------------- moving the parts
void Overlay::Input(const Canvas& p, Esp& esp) {
    const ImVec2 mouse = p.Mouse();
    if (held < 0)
        for (int i = 0; i < parts; i++) {
            const Box hit = items[i].shown.Grow(5);
            if (!items[i].on || !items[i].placed || !p.Hot(hit)) continue;
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
            if (p.Drag(p.Id("part", i), hit)) held = i, gone = 0;
            break;
        }
    if (held < 0) return;
    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
    Item& it = items[held];
    const ImGuiID id = p.Id("part", held);
    int target = 0;
    float best = 1e9f;
    for (int s = 0; s < 4; s++) {
        const Box& z = zones[s];
        const float dx = std::max({z.x - mouse.x, 0.f, mouse.x - z.Right()}), dy = std::max({z.y - mouse.y, 0.f, mouse.y - z.Bottom()});
        if (const float d = std::hypot(dx, dy); d < best) best = d, target = s;
    }
    if (p.ctx->active == id) {
        const ImVec2 way{mouse.x - p.ctx->grab.x, mouse.y - p.ctx->grab.y};
        gone = std::max(gone, std::hypot(way.x, way.y));
        p.ctx->grab = mouse;
        if (gone > 2) it.shown = it.shown.Move(way.x, way.y), p.Set(p.Id("target"), float(target));
        return;
    }
    if (gone > 2) {
        if (esp.side[held] != target) {
            esp.side[held] = target;
            esp.rank[held] = 1 + *std::max_element(std::begin(esp.rank), std::end(esp.rank));
        }
    } else if (held <= Armor)
        OpenTiles(p, p.Id("styles", held), it.shown.Grow(3), Tiles("", 1, held == Health ? esp.healthStyle : esp.armorStyle, {"Bar", "Blocks", "Number", "", "", ""}));
    held = -1;
}

void Overlay::Zones(const Canvas& p, int target) const {
    for (int s = 0; s < 4; s++) {
        const bool on = s == target;
        const ImU32 color = on ? hex(0xB58CFF, .6f) : rgb(255, 255, 255, 64);
        p.Fill(zones[s], on ? hex(0x8250FF, .33f) : rgb(255, 255, 255, 8), 5);
        // the dashes run once around
        const Box b = zones[s].Grow(-.5f);
        std::vector<ImVec2> path;
        for (int c = 0; c < 4; c++) {
            const ImVec2 m{c == 0 || c == 3 ? b.x + 5 : b.Right() - 5, c < 2 ? b.y + 5 : b.Bottom() - 5};
            for (int k = 0; k <= 6; k++) { const float a = (180 + 90 * float(c) + 15 * float(k)) * pi / 180; path.push_back({m.x + 5 * std::cos(a), m.y + 5 * std::sin(a)}); }
        }
        path.push_back(path.front());
        constexpr float dash = 4.5f, pitch = 6.9f;
        float at = 0;
        for (size_t i = 1; i < path.size(); i++) {
            const ImVec2 a = path[i - 1], d{path[i].x - a.x, path[i].y - a.y};
            const float l = std::hypot(d.x, d.y);
            for (float t = 0; t < l - 1e-3f;) {
                const float phase = std::fmod(at + t, pitch), step = std::min(l - t, (phase < dash ? dash : pitch) - phase + 1e-3f);
                if (phase < dash) p.Line(a.x + d.x * t / l, a.y + d.y * t / l, a.x + d.x * (t + step) / l, a.y + d.y * (t + step) / l, color, 1);
                t += step;
            }
            at += l;
        }
    }
}

// ---------------------------------------------------------------- comparison
void Overlay::Compare(const Canvas& p, bool on) {
    constexpr float margin = 20.56f;                            // it stays this far from the edges of the pane
    if (!on) { split = margin; return; }
    const Box hit{split - 17, 0, 34, paneH};                  // as wide as its disc
    const ImGuiID id = p.Id("divider");
    if (p.Hot(hit) || p.ctx->active == id) ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
    if (!p.Drag(id, hit)) return;
    split = std::clamp(split + p.Mouse().x - p.ctx->grab.x, margin, paneW - margin);
    p.ctx->grab.x = std::clamp(p.Mouse().x, margin, paneW - margin);
}

void Overlay::Divider(const Canvas& p) const {
    const float y = paneH / 2;
    p.Fill({split - 1.25f, 0, 2.5f, paneH}, rgb(255, 255, 255, 242));
    p.Disc(split, y, 16.8f, rgb(255, 255, 255, 250));
    p.Disc(split, y, 14.1f, hex(0x0F1416));
    for (const float side : {-1.f, 1.f}) {                      // two small arrows
        const float x = split + side * 4.5f, tip = side * 1.5f;
        p.Line(x - tip, y - 2.25f, x + tip, y, hex(0xB4B4B4), 1.2f), p.Line(x + tip, y, x - tip, y + 2.25f, hex(0xB4B4B4), 1.2f);
    }
    p.Text(split - 16, 65.8f, "BEFORE", rgb(255, 255, 255, 191), fSide, 1);
    p.Text(split + 16, 65.8f, "AFTER", rgb(255, 255, 255, 191), fSide);
}

// ---------------------------------------------------------------- drawing
void Overlay::Lines(const Canvas& p, const Esp& esp, bool fill) const {
    const Paint& paint = fill ? esp.fillPaint : esp.boxPaint;
    const float px = p.z;
    Quad q = p.Make(box.Grow(6), 0, boxShader);
    const Box r = p.Pixels(box);
    const ImVec2 way = Way(paint);
    const auto from = paint.from.Pack(), to = paint.gradient ? paint.to.Pack() : from;
    static constexpr int kinds[]{1, 1, 2, 3, 3, 4};
    const int kind = fill ? 0 : kinds[esp.boxType];
    q.Set(0, float(kind), .8f * px, px, esp.boxType == 1 ? 9 * px : 0).Set(1, from).Set(2, to).Set(3, r.x, r.y, 1 / r.w, 1 / r.h).Set(4, way.x, way.y, esp.boxType == 3 ? 1.f : .22f);
    if (kind == 3)
        for (int i = 0; i < 8; i++) { const ImVec2 at = p.P(corners[i].x, corners[i].y); q.Set(5 + i, at.x, at.y, corners[i].z); }
    if (kind == 4) {
        // rings on the floor and above the head, from the middles of the edges of the box
        const auto flat = [&](int a, int b) { const ImVec2 at = p.P(0, 0); const float d = (corners[a].z + corners[b].z) / 2;
            return Vec3{at.x * d + px * (corners[a].x * corners[a].z + corners[b].x * corners[b].z) / 2, at.y * d + px * (corners[a].y * corners[a].z + corners[b].y * corners[b].z) / 2, d}; };
        ImVec2 left[2], right[2];
        for (int k = 0; k < 2; k++) {
            const int up = k * 2;
            const Vec3 m = (flat(up, up + 5) + flat(up + 1, up + 4)) * .5f, a = flat(up + 1, up + 5) - m, b = flat(up + 4, up + 5) - m;
            q.Set(5 + 3 * k, m.x, m.y, m.z).Set(6 + 3 * k, a.x, a.y, a.z).Set(7 + 3 * k, b.x, b.y, b.z);
            left[k] = {1e9f, 0}, right[k] = {-1e9f, 0};
            for (int i = 0; i < 96; i++) {
                const Vec3 v = m + a * std::cos(float(i) * pi / 48) + b * std::sin(float(i) * pi / 48);
                const ImVec2 at{v.x / v.z, v.y / v.z};
                if (at.x < left[k].x) left[k] = at;
                if (at.x > right[k].x) right[k] = at;
            }
        }
        q.Set(11, left[0].x, left[0].y, left[1].x, left[1].y).Set(12, right[0].x, right[0].y, right[1].x, right[1].y);
    }
    p.Effect(q);
}

void Overlay::Gauge(const Canvas& p, const Esp& esp, int part) const {
    const bool life = part == Health;
    const int style = life ? esp.healthStyle : esp.armorStyle;
    const float value = life ? health : armor;
    const Paint paint = life ? Own(esp.healthPaint, hex(0x60E043)) : esp.armorPaint;
    const bool levels = life && !paint.gradient && paint.from.Pack() == hex(0x60E043);      // low values are red until a colour is chosen
    Box b = items[part].shown;
    const std::string text = life ? "75" : "50";
    if (style == Number || style == Plain) {
        Paint words = paint;
        if (style == Plain) words = Paint{Color::From(white), Color::From(white)};
        return Say(p, b.x, b.Center().y, text, words, fNumber);
    }
    if (style == NumberStrip) Say(p, b.Center().x - p.Width(text, fMini) / 2, b.y + 5, text, Paint{Color::From(white), Color::From(white)}, fMini), b = {b.x, b.Bottom() - 6, b.w, 6};
    const bool upright = b.h > b.w;
    const float length = upright ? b.h : b.w, thick = upright ? b.w : b.h;
    p.Fill(b.Grow(border), rgb(0, 0, 0, style == Bar ? 163 : 153), 2.2f);
    if (style == Bar) {
        const int first = p.dl->VtxBuffer.Size;
        p.Fill(upright ? Box{b.x, b.Bottom() - length * value, b.w, length * value} : Box{b.x, b.y, length * value, b.h}, white, 2);
        return Dye(p, first, b, paint);
    }
    // the number of blocks follows from the thickness, so that they stay square while the bar changes its size
    constexpr float slit = 1.6f;
    const int count = style == Blocks ? std::max(5, int(std::lround(length / (thick * 1.25f)))) : 10, full = int(std::floor(float(count) * value + .5f));
    const float one = (length - slit * float(count - 1)) / float(count);
    for (int i = 0; i < count; i++) {
        const float at = float(i) * (one + slit), share = (float(i) + .5f) / float(count);
        const Box k = upright ? Box{b.x, b.Bottom() - at - one, b.w, one} : Box{b.x + at, b.y, one, b.h};
        const ImU32 color = levels ? (share < 1 / 3.f ? low : share < 2 / 3.f ? fair : good) : At(paint, upright ? .5f : share, upright ? 1 - share : .5f);
        p.Fill(k, i < full ? color : empty, 1.2f);
    }
}

void Overlay::Words(const Canvas& p, const Esp& esp, int part) const {
    const Box b = items[part].shown;
    if (part == Weapon) return Say(p, b.x, b.Center().y, "M4A4", Own(esp.weaponPaint, hex(0xF2E8E6)), fGun);
    if (part == Name) return Say(p, b.x, b.Center().y + .4f, NameOf(esp), Own(esp.namePaint, hex(0xE75A6C)), fName);
    const Paint paint = Own(esp.grenadePaint, hex(0xEABB48));
    for (int i = 0; i < 3; i++) {
        const float x = b.x + dot / 2 + 12 * float(i), y = b.Center().y;
        p.Disc(x, y, dot / 2 + 1.2f, rgb(0, 0, 0, 153));
        p.Disc(x, y, dot / 2, i < 2 ? At(paint, (float(i) + .5f) / 3, .5f) : empty);
    }
}

void Overlay::Draw(const Canvas& p, const Esp& esp, const View& view, const Matrix& place) {
    float left = 1e9f, top = 1e9f, right = -1e9f, bottom = -1e9f;
    for (int i = 0; i < 8; i++) {
        const Vec3 at = corners[i] = view.See(place.Point({i & 1 ? halfW : -halfW, i & 2 ? tall : 0, i & 4 ? halfD : -halfD}));
        left = std::min(left, at.x), top = std::min(top, at.y), right = std::max(right, at.x), bottom = std::max(bottom, at.y);
    }
    box = {left, top, right - left, bottom - top};
    Arrange(p, esp);
    const float t = 1 - std::exp(-rate * p.ctx->dt);
    for (int i = 0; i < parts; i++) {
        Item& it = items[i];
        if (i == held) continue;
        if (it.on) it.shown = it.placed ? lerp(it.shown, it.goal, t) : it.goal;
        it.placed = it.on;
    }
    if (esp.fill) Lines(p, esp, true);
    if (esp.box) Lines(p, esp, false);
    const bool moves = held >= 0 && gone > 2;
    if (moves) Zones(p, int(p.Get(p.Id("target"))));
    for (int i = 0; i < parts; i++) {
        if (!items[i].on) continue;
        const Canvas c = p.Fade(moves && i == held ? .75f : 1).Moving();
        if (i <= Armor) Gauge(c, esp, i);
        else Words(c, esp, i);
    }
}
} // namespace reztools
