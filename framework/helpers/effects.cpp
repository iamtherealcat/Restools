#include "../headers/effects.hpp"
#include "../headers/host.hpp"
#include "../data/scene_ids.h"
#include "../headers/rifle.hpp"

namespace reztools {
namespace {
constexpr size_t room = 3600;
struct Habit {
    int count;                                  // members of a set
    float lifeMin, lifeMax, size;               // seconds, units of the world
    Vec3 around;                                // half the space in which they are born: along the barrel, across it, in depth
};
constexpr Habit habits[]{
    {46, 1.3f, 1.7f, .039f, {.37f, .19f, .16f}},            // Stardust
    {5, 5.2f, 5.8f, .62f, {.42f, .26f, .15f}},              // Mist
    {42, 1.1f, 2.1f, .030f, {.33f, .10f, .08f}},            // Embers
    {15, 2.4f, 4.2f, .050f, {.40f, .24f, .18f}},            // Fireflies
    {23, 1.6f, 2.6f, .034f, {.38f, .20f, .16f}},            // Frost
    {30, .28f, .38f, .030f, {.30f, .03f, .02f}},            // Energy
    {25, 1.4f, 1.9f, .031f, {.34f, .11f, .07f}},            // Sakura
    {16, 1.35f, 1.7f, .115f, {.36f, .17f, .12f}}};          // Void
Color Blend(const Color& c, float own, float light) { return {c.r * own + light, c.g * own + light, c.b * own + light, 1}; }
Color Dress(int kind, const Color& c, float luck) {
    switch (kind) {
    case 0: return Blend(c, .26f, .15f);
    case 1: return Blend(c, .32f, .50f);
    case 2: return {.95f, lerp(.30f, .62f, luck), lerp(.06f, .22f, luck * luck), 1};
    case 3: return Blend(c, .70f, .22f);
    case 4: return Blend(c, .14f, .76f);
    case 5: return Blend(c, .46f, .17f);
    case 6: return {lerp(.70f, .77f, luck), lerp(.49f, .55f, luck), lerp(.58f, .65f, luck), 1};
    default: return Blend(c, .335f, 0);
    }
}
// how strongly it is seen; t: the part of its life that is over
float Strength(int kind, float age, float left, float t, float phase) {
    switch (kind) {
    case 0: return unit(age / .30f) * unit(left / .35f) * (.72f + .28f * std::cos(4 * pi * (t - .27f)));        // it twinkles twice
    case 1: return .28f * unit((1 - t) / .7f);
    case 2: return unit(age / .12f) * unit(left / .5f) * (.75f + .25f * std::sin(age * 17 + phase));
    case 3: return smooth(std::sin(pi * t) * 1.3f) * (.55f + .45f * std::sin(age * 3.1f + phase));
    case 4: return .85f * unit(age / .25f) * unit(left / .4f);
    case 5: return 1 - t;
    case 6: return .88f * unit(age / .20f) * unit(left / .33f);
    default: return .52f * std::sin(pi * t);
    }
}
} // namespace

bool Effects::Start(Scene& scene) { return (look = scene.AddMaterial("motes", ResourceText(SCENE_MOTES))) >= 0; }

// The beginning of a life, the first or a further one
void Effects::Bear(Mote& m, const Particles& p, const Matrix& place) {
    const Habit& h = habits[m.kind];
    const float fast = p.speed / 100;
    m.life = dice(h.lifeMin, h.lifeMax), m.spin = 0;
    m.at = place.Point({dice(-1, 1) * h.around.x, dice(-1, 1) * h.around.y, dice(-1, 1) * h.around.z});
    m.size = h.size * p.size / 100 * dice(.8f, 1.2f), m.turn = dice(0, 2 * pi), m.phase = dice(0, 2 * pi);
    m.color = Dress(m.kind, p.color.gradient ? perceptual(p.color.from, p.color.to, dice()) : p.color.from, dice());
    const Vec3 any = dice.Direction();
    switch (m.kind) {
    case Stardust: m.way = any * dice(0, .04f); break;
    case Mist: m.way = any * dice(.01f, .022f); break;
    case Embers: m.way = {dice(-.05f, .05f), dice(.10f, .22f), dice(-.04f, .04f)}; break;
    case Fireflies: m.way = any * dice(.03f, .07f); break;
    case Frost: m.way = any * .02f + Vec3{0, -.03f, 0}, m.spin = dice(-.8f, .8f); break;
    case Energy: m.way = any * dice(.38f, .52f); break;
    case Sakura: m.way = {dice(.05f, .17f), -dice(.11f, .18f), dice(-.04f, .04f)}, m.spin = dice(-1.6f, 1.6f); break;
    default: m.way = {dice(-.02f, .02f), dice(.022f, .036f), 0}; break;
    }
    m.way = m.way * fast;
}

void Effects::Move(Mote& m, float dt) {
    m.at = m.at + m.way * dt, m.turn += m.spin * dt;
    if (m.kind == Energy) m.way = m.way * std::exp(-2.2f * dt);
    if (m.kind == Sakura) m.at.x += .05f * std::sin(m.age * 4 + m.phase) * dt;
    if (m.kind == Fireflies) m.at = m.at + Vec3{std::sin(m.age * 1.7f + m.phase), std::cos(m.age * 1.3f + 2 * m.phase), 0} * (.05f * dt);
    if (m.kind == Embers) m.at.x += .06f * std::sin(m.age * 5 + m.phase) * dt;
}

void Effects::Step(float dt, const State& state, const Matrix& place, bool seen) {
    const Particles& p = state.particles;
    const unsigned kinds = seen && p.on && state.weaponOn ? p.kinds : 0;
    const std::array<float, 8> now{float(kinds), p.color.from.r, p.color.from.g, p.color.from.b, p.color.gradient ? p.color.to.r + p.color.to.g * 2 + p.color.to.b * 4 : -1, p.amount, p.speed, p.size};
    if (now != was) {
        was = now, set++;
        for (int k = 0; k < Count; k++) {
            if (!(kinds >> k & 1)) continue;
            Mote m;
            m.kind = k, m.set = set;
            for (int i = int(float(habits[k].count) * p.amount / 100 + .5f); i > 0 && motes.size() < room; i--) {
                if (k == Mist) Bear(m, p, place), m.age = 0;
                else m.age = -dice(0, habits[k].lifeMax);           // waits for its first life
                motes.push_back(m);
            }
        }
    }
    for (auto& m : motes) {
        const bool waited = m.age < 0;
        m.age += dt;
        if (m.age < 0) continue;
        if (waited || (m.age >= m.life && m.set == set)) m.age = 0, Bear(m, p, place);
        else Move(m, dt);
    }
    std::erase_if(motes, [&](const Mote& m) { return m.age >= m.life || (m.age < 0 && !(kinds >> m.kind & 1)); });
}

void Effects::Draw(Scene& scene, const Matrix& lean, Vec3 eye) {
    sprites.clear();
    for (const auto& m : motes) {
        if (m.age < 0) continue;
        const float t = m.age / m.life, light = Strength(m.kind, m.age, m.life - m.age, t, m.phase);
        Sprite s;
        s.at = lean.Point(m.at), s.size = m.size * (m.kind == Mist ? .85f + .3f * t : 1), s.turn = m.turn, s.kind = float(m.kind);
        s.more = m.kind == Sakura ? m.age * 3.4f + m.phase : m.phase;
        if (m.kind == Energy) s.turn = std::atan2(m.way.y, m.way.x);
        Color c = m.color;
        c.a = unit(light);
        s.color = c.Pack();
        sprites.push_back(s);
    }
    const auto away = [&](const Sprite& s) { const Vec3 d = s.at - eye; return dot(d, d); };
    std::sort(sprites.begin(), sprites.end(), [&](const Sprite& a, const Sprite& b) { return away(a) > away(b); });
    Material m;
    m.shader = look, m.mode = Material::Over;
    scene.Draw(sprites, m);
}
} // namespace reztools
