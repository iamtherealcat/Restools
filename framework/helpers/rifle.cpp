#include "../headers/rifle.hpp"
#include "../headers/host.hpp"
#include "../data/panels_ids.h"
#include "../data/scene_ids.h"
#include <cstring>

namespace reztools {
namespace {
constexpr float scale = .7466f, tilt = .5f;                          // size and slope of the model as in the reference
constexpr Vec3 middle{-.1496f, .0333f, -.016f};                    // the axis of its turning runs a little behind it
constexpr float unit = .001f / scale;                               // in which the shader counts
constexpr float slideSpeed = .3485f;                                // tiles in a second
constexpr Way neonOn{.267f, ease::css};
// the shader of the pattern tiles reads its colours from `p` and the size of a pixel from `box`; here both are made for every point
constexpr std::string_view before = "struct Px { float2 at, uv; };\nstatic float4 box, tile[4];\n#define p tile\nnamespace pattern {\n", after = "\n}\n#undef p\n";
// The stock of the reference is a little higher and shorter than the one of the model: moves its points before they are loaded
std::vector<std::byte> Fitted(std::span<const std::byte> file) {
    std::vector<std::byte> out(file.begin(), file.end());
    uint32_t parts = 0, bones = 0;
    if (out.size() < 12) return out;
    std::memcpy(&parts, &out[4], 4), std::memcpy(&bones, &out[8], 4);
    size_t at = 12 + size_t(parts) * 72 + size_t(bones) * 100;
    for (uint32_t i = 0; i < parts && 12 + (i + 1) * size_t(72) <= out.size(); i++) {
        uint32_t points = 0, order = 0;
        std::memcpy(&points, &out[12 + i * size_t(72) + 64], 4), std::memcpy(&order, &out[12 + i * size_t(72) + 68], 4);
        for (uint32_t k = 0; k < points && at + (k + 1) * sizeof(Vertex) <= out.size(); k++) {
            Vertex v;
            std::memcpy(&v, &out[at + k * sizeof(Vertex)], sizeof v);
            const float along = (v.p.x - middle.x) / unit, up = (v.p.y - middle.y) / unit;
            if (along < 140) continue;
            const float t = std::clamp((up - 40) / 14, 0.f, 1.f);
            v.p.y += (3.6f * t * t * (3 - 2 * t) - .05f * std::min(up, 0.f)) * unit;
            std::memcpy(&out[at + k * sizeof(Vertex)], &v, sizeof v);
        }
        at += points * sizeof(Vertex) + size_t(order) * 4;
    }
    return out;
}
} // namespace

bool Rifle::Start(Scene& scene) {
    look = scene.AddMaterial("rifle", std::string(before) + std::string(ResourceText(PANEL_PATTERN)) + std::string(after) + std::string(ResourceText(SCENE_RIFLE_LOOK)));
    return look >= 0 && scene.Load(model, Fitted(Resource(SCENE_RIFLE)));
}

void Rifle::Step(double seconds, float dt, const State& state, float angle, float height) {
    turned = angle;
    const Layers& l = state.layers;
    const float bob = state.sway ? .0151f * float(std::sin(1.3556 * seconds - .639)) : 0;
    place = Matrix::Turn({0, 0, 1}, -tilt) * Matrix::Turn({0, 1, 0}, turned) * Matrix::Move({0, height + bob, 0});
    const std::array<int, 4> now{l.on && l.texture ? l.pattern : -1, l.trail, l.finish, l.on && l.material};
    slide = now == was && l.trail ? slide + slideSpeed * dt : 0;
    neon = l.on && l.material && l.finish == 3 ? neon + dt : 0;
    was = now;
}

void Rifle::Draw(Scene& scene, const Matrix& lean, const State& state) const {
    const Layers& l = state.layers;
    const bool dressed = state.weaponOn && l.on, textured = dressed && l.texture;
    const Paint& ink = l.color;
    const float turn = ink.angle * pi / 180, x = std::sin(turn), y = -std::cos(turn), way = std::abs(x) + std::abs(y);
    const Layers plain;
    const Layers& material = dressed && l.material ? l : plain;
    Material m;
    m.shader = look;
    const auto set = [&](int row, const Color& c, float last) { m.Set(row, c.r, c.g, c.b, last); };
    set(0, ink.from, textured ? float(l.pattern) : -1.f);
    set(1, ink.gradient ? ink.to : ink.from, slide);
    set(2, l.background.from, std::max(l.size, 1.f) / 24);
    set(3, material.tint.from, std::max(l.density, 1.f) / 24);
    m.Set(4, float(material.finish), material.finish == 3 ? neonOn.curve(neon / neonOn.seconds) : 0, material.metalness / 100, material.roughness / 100);
    set(5, l.chamsPaint.from, dressed && l.chams ? l.chamsOpacity / 100 : 0.f);
    m.Set(7, x / way, y / way, turned);
    const Matrix stand = Matrix::Move(middle * -1) * Matrix::Scale({scale, scale, scale}) * place * lean;
    for (const auto& part : model.parts) {
        set(6, l.chamsPaint.gradient ? l.chamsPaint.to : l.chamsPaint.from, part.name == "paint2" ? 1.f : 0.f);
        scene.Draw(part.mesh, m, stand);
    }
}
} // namespace reztools
