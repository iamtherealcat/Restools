#include "../headers/figure.hpp"
#include "../headers/host.hpp"
#include "../data/scene_ids.h"

namespace reztools {
namespace {
constexpr double danceStart = 60 / 59.94, danceTime = 1383 / 59.94;             // seconds: when the first pose is shown, until it comes back
// Width and length of the bones against the model: long legs, a short body and a large head as in the reference.
// The dance was solved for these lengths.
struct Size { std::string_view bone; float wide, length; };
constexpr Size sizes[]{{"hips", .86f, .78f}, {"spine", .86f, .76f}, {"chest", .86f, .76f}, {"neck", .86f, .42f}, {"head", 1.08f, 1.08f}, {"shoulder", .86f, .84f}, {"arm", .84f, .813f},
                       {"forearm", .84f, .863f}, {"thigh", .92f, .93f}, {"shin", .94f, 1.24f}, {"foot", .95f, .95f}, {"toe", .95f, .95f}, {"root", 1, 1}, {"tail", 1.02f, .94f}};
Vec3 SizeOf(std::string_view bone) {
    bone = bone.substr(0, bone.find('.'));
    while (!bone.empty() && bone.back() >= '0' && bone.back() <= '9') bone.remove_suffix(1);
    for (const auto& s : sizes) if (s.bone == bone) return {s.wide, s.length, s.wide};
    return {.84f, .84f, .84f};                                  // hands and fingers
}
Vec3 Along(const Matrix& m) { return {m.m[4], m.m[5], m.m[6]}; }        // the bone lies along its y
// the same frame turned the shortest way so that its y points along `to`, at a new place
Matrix Aim(const Matrix& m, Vec3 to, Vec3 place) {
    const Vec3 y = unit(Along(m)), axis = cross(y, to);
    const float s = std::sqrt(dot(axis, axis));
    Matrix r = m;
    r.m[12] = r.m[13] = r.m[14] = 0;
    if (s > 1e-5f) r = r * Matrix::Turn(axis, std::atan2(s, dot(y, to)));
    r.m[12] = place.x, r.m[13] = place.y, r.m[14] = place.z;
    return r;
}
// out of a capsule between two points
Vec3 Outside(Vec3 p, Vec3 a, Vec3 b, float radius) {
    const Vec3 way = b - a, d = p - (a + way * std::clamp(dot(p - a, way) / std::max(dot(way, way), 1e-6f), 0.f, 1.f));
    const float l = std::sqrt(dot(d, d));
    return l < radius && l > 1e-4f ? p + d * ((radius - l) / l) : p;
}
} // namespace

bool Figure::Start(Scene& scene) {
    look = scene.AddMaterial("figure", ResourceText(SCENE_FIGURE_LOOK));
    if (look < 0) return false;
    const auto file = Resource(SCENE_FIGURE);
    if (file.empty()) return true;
    if (!scene.Load(model, file) || !Load(dance, Resource(SCENE_DANCE))) return false;
    from.assign(model.bones.size(), -1), local.resize(model.bones.size()), size.resize(model.bones.size());
    for (size_t i = 0; i < model.bones.size(); i++) {
        const Bone& b = model.bones[i];
        for (size_t k = 0; k < dance.names.size(); k++) if (dance.names[k] == b.name) from[i] = int(k);
        size[i] = Matrix::Scale(SizeOf(b.name)), local[i] = b.rest;
        if (b.parent < 0) continue;
        const Bone& up = model.bones[size_t(b.parent)];
        const Vec3 k = SizeOf(up.name);
        Matrix m = b.rest * up.back;
        m.m[12] *= k.x, m.m[13] *= k.y, m.m[14] *= k.z, local[i] = m;
    }
    hips = model.Find("hips"), chest = model.Find("chest"), head = model.Find("head");
    if (hips < 0 || chest < 0 || head < 0) return false;
    for (const char* side : {".L", ".R"}) {
        Strand s;
        for (int k = 0; k < 3; k++) s.bones[k] = model.Find("tail" + std::to_string(k + 1) + side);
        if (std::min({s.bones[0], s.bones[1], s.bones[2]}) < 0) continue;
        // the hair stands off to the back, as in the reference
        const float aside = side[1] == 'L' ? -.10f : .10f;
        Matrix home = model.bones[size_t(head)].rest.Back();
        home.m[12] = home.m[13] = home.m[14] = 0;
        for (int k = 0; k < 3; k++) {
            const int n = std::min(k, 1);
            const Vec3 here = local[size_t(s.bones[n + 1])].Place(), way = model.bones[size_t(s.bones[n + 1])].rest.Place() - model.bones[size_t(s.bones[n])].rest.Place();
            s.length[k] = std::sqrt(dot(here, here));
            s.way[k] = (Matrix::Turn({1, 0, 0}, .62f) * Matrix::Turn({0, 0, 1}, aside) * home).Point(unit(way)) * s.length[k];
        }
        strands.push_back(s);
    }
    pose.bones.resize(model.bones.size()), pose.skin.resize(model.bones.size());
    return true;
}

void Figure::Bones(double seconds) {
    double t = std::fmod(seconds - danceStart, danceTime);
    if (t < 0) t += danceTime;
    const Joints now = dance.At(float(t / danceTime * dance.Seconds()));
    for (size_t i = 0; i < model.bones.size(); i++) {
        Matrix m = local[i];
        if (model.bones[i].parent >= 0) m = m * pose.bones[size_t(model.bones[i].parent)];
        pose.bones[i] = from[i] < 0 ? m : now[size_t(from[i])].Turn() * m;
    }
}

std::array<Vec3, 4> Figure::Hang(const Strand& s) const {
    Matrix m = pose.bones[size_t(head)];
    std::array<Vec3, 4> at{(local[size_t(s.bones[0])] * m).Place()};
    m.m[12] = m.m[13] = m.m[14] = 0;
    for (size_t k = 0; k < 3; k++) at[k + 1] = at[k] + m.Point(s.way[k]);
    return at;
}

// Only the dance swings the hair, not the pointer that turns the figure: all of this happens in the axes of the model, as in the reference
void Figure::Swing() {
    constexpr float step = 1 / 120.f, pull[]{0, 5.4f, 3.1f, 1.15f}, drag = .897f, weight = 3.6f;       // fitted to the swing of the hair in the reference
    const Vec3 low = pose.bones[size_t(hips)].Place(), high = pose.bones[size_t(chest)].Place(), neck = pose.bones[size_t(head)].Place();
    const Vec3 middle = pose.bones[size_t(head)].Point({0, .13f, .01f}), knees = low + Vec3{0, -.45f, 0};
    for (auto& s : strands) {
        const auto rest = Hang(s);
        if (!hanging) for (size_t k = 0; k < 4; k++) s.at[k] = s.was[k] = rest[k];
        const int count = int(left / step);
        for (int n = 0; n < count; n++) {
            s.at[0] = s.was[0] = rest[0];
            for (int k = 1; k < 4; k++) {
                const Vec3 now = s.at[k];
                s.at[k] = now + (now - s.was[k]) * drag + ((rest[size_t(k)] - now) * pull[k] + Vec3{0, -weight, 0}) * (step * step), s.was[k] = now;
            }
            for (int again = 0; again < 3; again++)
                for (int k = 1; k < 4; k++) {
                    s.at[k] = s.at[k - 1] + unit(s.at[k] - s.at[k - 1]) * s.length[k - 1];
                    s.at[k] = Outside(Outside(Outside(s.at[k], low, high, .125f + s.radius), high, neck, .10f + s.radius), low, knees, .11f + s.radius);
                    if (k > 1) s.at[k] = Outside(s.at[k], middle, middle, .12f + s.radius);
                }
        }
        Matrix m = pose.bones[size_t(head)];
        for (int k = 0; k < 3; k++) {
            m = pose.bones[size_t(s.bones[k])] = Aim(local[size_t(s.bones[k])] * m, unit(s.at[k + 1] - s.at[k]), s.at[k]);
        }
    }
    left -= float(int(left / step)) * step, hanging = true;
}

void Figure::Step(double seconds, float dt) {
    if (!Ready()) return;
    Bones(seconds);
    left = std::min(left + dt, .1f);
    Swing();
    for (size_t i = 0; i < model.bones.size(); i++) pose.skin[i] = model.bones[i].back * size[i] * pose.bones[i];
}

void Figure::Draw(Scene& scene, const Matrix& place) const {
    if (!Ready()) return;
    Material m;
    m.shader = look;
    for (const auto& part : model.parts) {
        auto l = part.look;
        // the eyes of the reference are deep pink, lighter towards the bottom
        if (part.name == "iris") l[0] = .67f, l[1] = .16f, l[2] = .31f;
        else if (part.name == "iris_dark") l[0] = .40f, l[1] = .07f, l[2] = .18f;
        else if (part.name == "iris_light") l[0] = .87f, l[1] = .36f, l[2] = .51f;
        const bool hair = part.name.starts_with("hair"), skin = part.name.starts_with("skin");
        m.Set(0, l[0], l[1], l[2], 1).Set(1, hair ? .30f : skin ? .07f : .12f, l[5], hair ? 1.f : 0.f, l[4]).Set(2, .48f, .72f, .62f);
        scene.Draw(part.mesh, m, place, pose.skin);
    }
}
void Figure::Flat(Scene& mask, const Material& all, const Matrix& floor) const {
    for (const auto& part : model.parts) mask.Draw(part.mesh, all, floor, pose.skin);
}
} // namespace reztools
