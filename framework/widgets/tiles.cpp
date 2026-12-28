#include "../headers/tiles.hpp"
#include "../headers/host.hpp"
#include "../settings/motion.hpp"
#include "../settings/panels.hpp"
#include "../headers/controls.hpp"
#include "../headers/icons.hpp"
#include "../data/panels_ids.h"

namespace reztools {
namespace {
// what the shader of the weapons reads: a square around the tile with the distance to the outline and the shape out of focus
struct Side { ImTextureID texture = 0; Box box; };              // box: of the weapon, from the middle of the tile
constexpr int grid = 256;
constexpr float margin = 6, wide = 75 + 2 * margin, dots = grid / wide;      // units; dots per unit
std::unordered_map<const Shape*, Side> sides;

int Shader(const Canvas& c, const char* name) { return c.ctx->gpu ? c.ctx->gpu->Shader(name) : -1; }

// squared distance to the nearest place where `f` is 0, along one line (Felzenszwalb and Huttenlocher)
void Nearest(float* f, int n, int step) {
    static thread_local float g[grid], z[grid + 1];
    static thread_local int v[grid];
    for (int i = 0; i < n; i++) g[i] = f[i * step];
    int k = 0;
    v[0] = 0, z[0] = -1e20f, z[1] = 1e20f;
    for (int i = 1; i < n; i++) {
        float s;
        do s = (g[i] - g[v[k]] + float(i * i - v[k] * v[k])) / float(2 * (i - v[k])); while (s <= z[k] && --k >= 0);
        v[++k] = i, z[k] = s, z[k + 1] = 1e20f;
    }
    for (int i = 0, j = 0; i < n; i++) {
        while (z[j + 1] < float(i)) j++;
        f[i * step] = float((i - v[j]) * (i - v[j])) + g[v[j]];
    }
}
const Side& SideOf(const Canvas& c, const Shape& shape) {
    Side& s = sides[&shape];
    if (s.box.w > 0) return s;
    std::vector<float> cover;
    Cover(shape, dots, 1, margin * dots, margin * dots, grid, grid, cover);
    std::vector<float> out(cover.size()), in(cover.size()), soft(cover), pass(cover.size());
    float x0 = grid, y0 = grid, x1 = 0, y1 = 0;
    for (int y = 0; y < grid; y++)
        for (int x = 0; x < grid; x++) {
            const size_t i = size_t(y) * grid + size_t(x);
            const float a = cover[i], away = 1e6f, o = std::max(0.f, .5f - a), n = std::max(0.f, a - .5f);
            out[i] = a >= 1 ? 0 : a <= 0 ? away : o * o, in[i] = a >= 1 ? away : a <= 0 ? 0 : n * n;
            if (a > .5f) x0 = std::min(x0, float(x)), y0 = std::min(y0, float(y)), x1 = std::max(x1, float(x + 1)), y1 = std::max(y1, float(y + 1));
        }
    for (auto* field : {&out, &in}) {
        for (int x = 0; x < grid; x++) Nearest(field->data() + x, grid, grid);
        for (int y = 0; y < grid; y++) Nearest(field->data() + y * grid, grid, 1);
    }
    // three passes of a box come close to a Gaussian of 1.5 units
    constexpr int r = int(1.5f * dots + .5f);
    for (int turn = 0; turn < 6; turn++) {
        const int step = turn % 2 ? grid : 1, line = turn % 2 ? 1 : grid;
        for (int l = 0; l < grid; l++) {
            const float* from = soft.data() + l * line;
            float sum = 0;
            for (int i = 0; i < r; i++) sum += from[i * step];
            for (int i = 0; i < grid; i++) {
                if (i + r < grid) sum += from[(i + r) * step];
                if (i - r - 1 >= 0) sum -= from[(i - r - 1) * step];
                pass[size_t(l * line + i * step)] = sum / float(2 * r + 1);
            }
        }
        soft.swap(pass);
    }
    std::vector<uint32_t> rgba(cover.size());
    for (size_t i = 0; i < rgba.size(); i++) {
        const float d = (std::sqrt(in[i]) - std::sqrt(out[i])) / dots;          // units, positive inside
        rgba[i] = hex(0) | rgb(int(unit(.5f + d / 5) * 255 + .5f), int(unit(soft[i]) * 255 + .5f), 0);
    }
    s.box = {x0 / dots - wide / 2, y0 / dots - wide / 2, std::max(1.f, (x1 - x0) / dots), std::max(1.f, (y1 - y0) / dots)};
    if (c.ctx->gpu) s.texture = c.ctx->gpu->Create(grid, grid, rgba.data());
    return s;
}

// the middle of the tile it stands on is at (x, y)
void Picture(const Canvas& c, float x, float y, float scale, const Weapon& weapon, const Finish& f, float shadow) {
    const Side& s = SideOf(c, weapon.Picture());
    Quad q = c.Make(Box::Around({x, y}, wide * scale, wide * scale), 0, Shader(c, "weapon"));
    q.texture[0] = s.texture;
    q.Set(0, float(f.work), scale * c.z, shadow, .285f * weapon.edge).Set(1, s.box.y, s.box.h, f.line, weapon.lit).Set(2, f.above).Set(3, f.below).Set(4, f.mark);
    for (int i = 0; i < 3; i++) q.Set(5 + i, f.band[i]);
    c.Effect(q);
}
void Ground(const Canvas& c, Box b, Rarity r, float round, bool banner) {
    const RarityTone tone = ToneOf(r);
    Quad q = c.Make(b, round, Shader(c, "rarity"));
    c.Effect(q.Set(0, tone.from).Set(1, tone.ground).Set(2, banner ? 1.f : 0.f, c.z));
}
void Art(const Canvas& c, const char* shader, Box b, float round, int kind) {
    Quad q = c.Make(b, round, Shader(c, shader));
    c.Effect(q.Set(0, float(kind), c.z));
}
void Mark(const Canvas& c, Box b) { Icon(c, b.Right() - 13.9f, b.y + 14, icon::radioTex, white, 17.5f); }
// The frame of a chosen tile is there at once, its mark fades in; when another one is chosen the mark stays for one frame more
void Chosen(const Canvas& c, ImGuiID id, Box b, bool on) {
    const float k = ramp(.04f, 1, c.Tween(id, on, motion::mark, 1e-3f));
    if (on) Outline(c, b, tone::second, 6, 2.1f);
    if (on || c.Get(sub(id, 1)) > 0) Mark(on ? c.Fade(ease::cssOut(k)) : c, b);
    c.Set(sub(id, 1), on ? 1.f : 0.f);
}
} // namespace

bool StartTiles(Gpu& gpu) {
    sides.clear();
    return gpu.AddShader("pattern", ResourceText(PANEL_PATTERN)) && gpu.AddShader("ball", ResourceText(PANEL_BALL)) && gpu.AddShader("sparks", ResourceText(PANEL_SPARKS)) &&
           gpu.AddShader("rarity", ResourceText(PANEL_RARITY)) && gpu.AddShader("weapon", ResourceText(PANEL_WEAPON));
}

void Outline(const Canvas& c, Box b, ImU32 color, float r, float width) {
    const float half = .5f / c.z;                       // ImGui draws the lines of a rectangle half a pixel further inside
    c.Frame(b.Grow(half), color, r + half, width);
}
void PatternTile(const Canvas& c, Box b, int pattern, const Layers& layers, bool on) {
    const Paint& p = layers.color;
    const float turn = p.angle * pi / 180, x = std::sin(turn), y = -std::cos(turn), length = std::abs(x) + std::abs(y);
    Quad q = c.Make(b, 6, Shader(c, "pattern"));
    q.Set(0, p.from.Pack()).Set(1, (p.gradient ? p.to : p.from).Pack()).Set(2, layers.background.from.Pack());
    c.Effect(q.Set(3, float(pattern), 0, x / length, y / length));
    if (on) Outline(c, b, tone::second, 6, 2.1f), Mark(c, b);
}
void UploadTile(const Canvas& c, Box b, std::string_view text) {
    // dashes that begin in the middle of the right side and run around clockwise; the last one is cut where the first begins
    constexpr float dash = 4.6f, pitch = 9, round = 6.5f, half = .7f;
    const Box l = b.Grow(-half);
    const float r = round - half, side = l.w - 2 * r, turn = pi * r / 2, all = 4 * (side + turn);
    const auto at = [&](float d) -> ImVec2 {
        d = std::fmod(d + turn + 1.5f * side - .8f, all);
        const int n = int(d / (side + turn));
        d -= float(n) * (side + turn);
        ImVec2 p = d < side ? ImVec2(r + d, 0) : ImVec2(r + side + r * std::sin((d - side) / r), r - r * std::cos((d - side) / r));
        for (int i = 0; i < n; i++) p = {l.w - p.y, p.x};
        return {l.x + p.x, l.y + p.y};
    };
    const ImU32 color = c.Hot(b) ? hex(0x4A4B4F) : hex(0x343538);
    for (float from = 0; from < all; from += pitch) {
        const float piece = std::min(dash, all - from) / 3;
        for (int i = 0; i < 3; i++) {
            const ImVec2 p = at(from + piece * float(i)), q = at(from + piece * float(i + 1));
            c.Line(p.x, p.y, q.x, q.y, color, 1.4f);
        }
    }
    Icon(c, b.x + 38.9f, b.y + 31.3f, icon::plus, hex(0x797A7D), 15);
    c.Text(b.Center().x + .2f, b.y + 47.85f, text, hex(0x7E7F82), pUpload, .5f);
}
void MaterialTile(const Canvas& c, ImGuiID id, Box b, int finish, bool on) {
    static constexpr const char* names[]{"Flat", "Metal", "Glass", "Neon"};
    c.Fill(b, tone::well, 6);
    Art(c, "ball", Box::Around({b.x + 39.85f, b.y + 35.9f}, 74, 71), 0, finish);
    c.Text(b.Center().x, b.y + 67.85f, names[finish], hex(0xEDEDF0), pMaterial, .5f);
    Chosen(c, id, b, on);
}
void ParticleTile(const Canvas& c, ImGuiID id, Box b, int kind, bool on) {
    static constexpr const char* names[]{"Stardust", "Mist", "Embers", "Fireflies", "Frost", "Energy", "Sakura", "Void"};
    c.Fill(b, tone::well, 6);
    Art(c, "sparks", b, 6, kind);
    c.Text(b.Center().x, b.Bottom() - 12.4f, names[kind], hex(0xF4F4F7), pParticle, .5f);
    Chosen(c, id, b, on);
}

void CategoryTile(const Canvas& c, ImGuiID id, Box b, const Category& category, bool on) {
    c.Fill(b, hex(0x17181C), 6.2f);
    const float k = Turn(c, id, on ? 1.f : 0.f, motion::choice);
    if (k > 0) AccentFill(c.Fade(k), b, 6.2f);
    c.Glide(true, true).Symbol(b.Center().x, b.Center().y, *category.sign, white, 75);
}
void WeaponTile(const Canvas& c, Box b, const Weapon& weapon, bool on) {
    if (on) AccentFill(c, b, 6);
    else Outline(c, b, tone::outline, 6, 1.3f);
    c.Glide(true, true).Symbol(b.Center().x, b.Center().y, *weapon.side, white, 75);
    Icon(c, b.Right() - 12.9f, b.y + 12.6f, on ? icon::radioOn : icon::radioOff, on ? white : hex(0x2F2E31), 15);
}
void SkinCard(const Canvas& c, Box b, const Weapon& weapon, const Finish& finish, bool on) {
    const RarityTone tone = ToneOf(finish.rarity);
    Ground(c, b, finish.rarity, 5.5f, false);
    c.Glide(true, true).Symbol(b.x + 45.8f, b.y + 45.75f, icon::logoReztools, tone.logo, 41.6f);
    Picture(c, b.x + 45.9f, b.y + 45.15f, 1.23f, weapon, finish, .25f);
    c.Fill4({b.x + 17.7f, b.Bottom() - 2.8f, 55.4f, 2.8f}, tone.bar, 2.5f, 2.5f, 0, 0);
    if (on) Outline(c, b.Grow(-.5f), tone.bar, 5, 1.8f);
}
void SkinBanner(const Canvas& c, Box b, const Weapon& weapon, const Finish& finish) {
    const Rarity ground = Rarity::Red;                  // whatever the finish is
    Ground(c, b, ground, 5.7f, true);
    {
        // the logo is strewn over the ground, hardly to be seen
        const Clip k(c, b);
        for (int i = 0; i < 18; i++) {
            const int row = i / 6;
            k.Glide(true, true).Symbol(b.x + (row == 1 ? 58 : 26.5f) + 68 * float(i % 6), b.y + 21.5f + 32 * float(row), icon::logoReztools, alpha(ToneOf(ground).from, .035f), 20.5f);
        }
    }
    const Side& side = SideOf(c, weapon.Picture());
    const float scale = std::min(2.76f, 150 / side.box.w);
    Picture(c, b.x + 86.95f, b.y + 50.3f - side.box.Center().y * scale, scale, weapon, finish, .62f);
}
} // namespace reztools
