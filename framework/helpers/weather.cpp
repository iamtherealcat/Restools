#include "../headers/weather.hpp"
#include <algorithm>

namespace reztools {
namespace {
// the block of air: it reaches past the camera, so now and then a flake passes close before it
constexpr float wide = 2.7f, back = -4.5f, front = 6.2f, top = 4.4f;
constexpr float low = 1.7f;                                 // a new weather is there at once down to this height
constexpr float flakes = 90, streaks = 500, motes = 12;    // new ones in a second
constexpr float rainy[]{.077f, .068f, .108f, .090f};        // how strong the rain is by day, at sunset, at night, with neon light
} // namespace

Weather::Drop Weather::Flake() {
    const float fall = dice(.55f, .7f), depth = lerp(back, front, std::pow(dice(), 1.35f));             // more of them far away
    return {{dice(-wide, wide), top, depth}, {fall * dice(-.2f, .2f) + fall * .02f, -fall, 0}, dice(.034f, .05f), dice(0, 2 * pi), dice(.12f, 2.1f), 0, 99};
}
Weather::Drop Weather::Streak() {
    return {{dice(-wide, wide), top, dice(back, front)}, {.18f, -dice(6.1f, 6.9f), 0}, dice(.17f, .23f), 0, 0, 0, 99};
}
Weather::Drop Weather::Mote() {
    return {{dice(-wide, wide), dice(.1f, top), dice(back, front)}, {dice(-.02f, .02f), dice(-.09f, -.025f), dice(-.02f, .02f)}, dice(.012f, .02f), 0, 0, 0, dice(5, 9)};
}
Weather::Weather() { Fill(snow, flakes, top, &Weather::Flake); }         // it snows already when the menu opens

// the drops that would have come in the time one needs to fall through this height
void Weather::Fill(Cloud& cloud, float rate, float height, Drop (Weather::*make)()) {
    for (float filled = 0; filled < height;) {
        Drop d = (this->*make)();
        filled -= d.speed.y / rate;
        d.age = dice(0, height / -d.speed.y), d.at = d.at + d.speed * d.age, d.turn += d.spin * d.age;
        cloud.drops.push_back(d);
    }
}
void Weather::Run(Cloud& cloud, float dt, float rate, Drop (Weather::*make)()) {
    for (auto& d : cloud.drops) d.at = d.at + d.speed * dt, d.turn += d.spin * dt, d.age += dt;
    std::erase_if(cloud.drops, [](const Drop& d) { return d.at.y < -d.size || d.age > d.life; });
    cloud.owed = rate > 0 ? cloud.owed + rate * dt : 0;
    for (; cloud.owed >= 1; cloud.owed -= 1) {
        Drop d = (this->*make)();
        d.at = d.at + d.speed * (dt * dice());
        cloud.drops.push_back(d);
    }
}
void Weather::Step(float dt, const World& world) {
    // another time of day also makes the weather anew: what is in the air falls on, so for some seconds there is more of it
    const bool anew = world.weather != weather || world.time != time;
    if (anew && weather >= 0 && world.weather == 2) Fill(snow, flakes, top - low, &Weather::Flake);
    if (anew && weather >= 0 && world.weather == 1) Fill(rain, streaks, top - low, &Weather::Streak);
    weather = world.weather, time = world.time;
    Run(snow, dt, weather == 2 ? flakes : 0, &Weather::Flake);
    Run(rain, dt, weather == 1 ? streaks : 0, &Weather::Streak);
    Run(dust, dt, world.particles ? motes : 0, &Weather::Mote);
}
void Weather::Show(std::vector<Sprite>& flakesOut, std::vector<Sprite>& rainOut, std::vector<Sprite>& dustOut, const Matrix& lean, Vec3 eye) const {
    const auto put = [&](const Cloud& cloud, std::vector<Sprite>& out, auto look) {
        out.clear();
        for (const auto& d : cloud.drops) if (d.at.z < eye.z - .55f) out.push_back(look(d));      // nearer ones would fill the picture
        std::sort(out.begin(), out.end(), [](const Sprite& a, const Sprite& b) { return a.at.z < b.at.z; });
        for (auto& s : out) s.at = lean.Point(s.at);
    };
    const ImU32 bright = time == 2 ? hex(0xFFFFFF) : hex(0xE2E2E7);                                                             // brighter at night
    put(snow, flakesOut, [&](const Drop& d) { return Sprite{d.at, d.size * 1.5f, d.turn, bright}; });
    const float strong = rainy[size_t(std::clamp(time, 0, 3))];
    put(rain, rainOut, [&](const Drop& d) { return Sprite{d.at, d.size, std::atan2(d.speed.x, -d.speed.y), hex(0xFAFBFF, strong), .05f}; });
    put(dust, dustOut, [](const Drop& d) { return Sprite{d.at, d.size, 0, hex(0xE8DDB8, .55f * std::min({d.age * 1.5f, (d.life - d.age) * 1.5f, 1.f}))}; });
}
} // namespace reztools
