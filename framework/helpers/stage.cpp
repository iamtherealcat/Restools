#include "../headers/stage.hpp"
#include "../headers/host.hpp"
#include "../data/scene_ids.h"
#include "../headers/sky.hpp"

namespace reztools {
namespace {
constexpr int rows = 256;
// the colours of all times of the day in one picture: columns side, middle for each
std::vector<uint8_t> Colors() {
    std::vector<uint8_t> out(size_t(rows) * 8 * 4, 255);
    for (int y = 0; y < rows; y++)
        for (int t = 0; t < 4; t++) {
            const auto& stops = *sky::times[t];
            const float at = (float(y) + .5f) / rows * paneH;
            size_t i = 1;
            while (i + 1 < stops.size() && stops[i].y < at) i++;
            const auto &a = stops[i - 1], &b = stops[i];
            const float k = ramp(a.y, b.y, at);
            for (int side = 0; side < 2; side++) {
                const unsigned p = side ? a.middle : a.side, q = side ? b.middle : b.side;
                for (int n = 0; n < 3; n++)
                    out[(size_t(y) * 8 + size_t(t) * 2 + size_t(side)) * 4 + size_t(n)] =
                        uint8_t(lerp(float(p >> (16 - 8 * n) & 255), float(q >> (16 - 8 * n) & 255), k) + .5f);
            }
        }
    return out;
}
} // namespace

// The floor stands upright before the camera of the shadow: x stays x, away from the viewer is up
Camera Stage::Above() {
    Camera c;
    c.eye = {0, 0, 10}, c.at = {}, c.fov = 2 * std::atan(shadowSize / 20), c.near_ = 5, c.far_ = 20;
    return c;
}
Matrix Stage::Laid() {
    const Vec3 lamp = unit({.62f, 1, .30f});                // from the front right above
    return {{1, 0, 0, 0, -lamp.x / lamp.y, lamp.z / lamp.y, .02f, 0, 0, -1, 0, 0, -shadowAt.x, shadowAt.z, 0, 1}};
}

bool Stage::Start(Gpu& g) {
    gpu = &g;
    if (!scene.Create(g) || !mask.Create(g, 1) || !grade.Start(g)) return false;
    plain = mask.AddMaterial("plain", "float4 shade(Point i) { return 1; }");
    skyLook = scene.AddMaterial("sky", ResourceText(SCENE_SKY)), floorLook = scene.AddMaterial("floor", ResourceText(SCENE_FLOOR));
    snowLook = scene.AddMaterial("snow", ResourceText(SCENE_SNOW)), rainLook = scene.AddMaterial("rain", ResourceText(SCENE_RAIN));
    dustLook = scene.AddMaterial("dust", "float4 shade(Point i) { float d = length(i.uv * 2 - 1); return float4(i.color.rgb, 1) * i.color.a * saturate((1 - d) * 1.6); }");
    if (std::min({skyLook, floorLook, snowLook, rainLook, dustLook, plain}) < 0) return false;
    colors = g.Create(8, rows, Colors().data());
    // the far edge of the floor is seen when the camera looks down on it
    const Vertex corners[]{{{-30, 0, -26}, {0, 1, 0}, {}}, {{30, 0, -26}, {0, 1, 0}, {}}, {{30, 0, 12}, {0, 1, 0}, {}}, {{-30, 0, 12}, {0, 1, 0}, {}}};
    const uint32_t order[]{0, 1, 2, 0, 2, 3};
    return colors && scene.Make(floor, corners, order);
}

bool Stage::Begin(const Canvas& c, Box pane, const View& view, const World& world, float dt) {
    // whole pixels around the pane, so that nothing is blurred by its place
    const Box px = c.Pixels(pane);
    w = int(std::ceil(px.w)) + 1, h = int(std::ceil(px.h)) + 1;
    corner = {std::floor(px.x + (px.w - float(w)) / 2 + .5f), std::floor(px.y + (px.h - float(h)) / 2 + .5f)};
    cell = c.z, lean = view.Lean(), eye = view.Eye();
    fog = approach(fog, world.fog ? 1.f : 0.f, 14, dt);
    if (!scene.Begin(UINT(w), UINT(h), view.Lens(float(h), cell), float(c.ctx->clock), {0, 0, 0, 1})) return false;

    Material m;
    m.shader = skyLook, m.texture[0] = colors;
    m.Set(0, 1 / cell, px.x - corner.x, px.y - corner.y, float(std::clamp(world.time, 0, 3)) * 2).Set(1, paneH, sky::horizon, cell);
    scene.Backdrop(m);
    m.shader = floorLook;
    const float near_ = ramp(.95f, 1.25f, view.target);     // the lines end a little farther away in front of the weapon
    m.Set(2, lerp(lerp(15.f, 16.4f, near_), 12, fog), lerp(lerp(6.5f, 8.f, near_), 6.5f, fog), lerp(1, .85f, fog));
    m.Set(3, world.time == 1 ? .27f : .3f, shaded ? .30f : 0);
    if (shaded) m.texture[1] = mask.Picture(), m.Set(4, shadowAt.x, shadowAt.z, 1 / shadowSize, .016f);
    shaded = false;
    scene.Draw(floor, m, lean);
    return true;
}
void Stage::End(const Canvas& c, Box pane, const Weather& weather) {
    weather.Show(snow, rain, dust, lean, eye);
    Material m;
    m.mode = Material::Over;
    m.shader = dustLook, scene.Draw(dust, m);
    m.shader = snowLook, scene.Draw(snow, m);
    m.shader = rainLook, scene.Draw(rain, m);
    scene.End();
    const Box px = c.Pixels(pane);
    const float u = float(w), v = float(h);
    grade.Show(c, pane, 15, scene, {(px.x - corner.x) / u, (px.y - corner.y) / v}, {(px.Right() - corner.x) / u, (px.Bottom() - corner.y) / v});
}
} // namespace reztools
