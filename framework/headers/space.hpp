#pragma once
#include "scene.hpp"
#include <random>

// The world of the preview: one unit is one cell of the floor, y points up, the camera looks along -z.
namespace reztools {
using namespace rez;
constexpr float paneW = 421.70f, paneH = 666.62f;           // of the pane, in units of the window

// The camera stands in front of a point above the middle of the floor and a little above it. The whole picture leans to the right.
struct View {
    static constexpr float focus = 1163.3f;                 // units of the pane for one unit of the world at distance 1
    float tilt = .0103f;                                    // radians; an installed ambience stands upright
    float target = .95f, lift = .05f, distance = 6.145f;     // height of that point, how much higher the camera is, how far away

    Vec3 Eye() const { return {0, target + lift, distance}; }
    Matrix Lean() const {                                   // the world turned about the axis of the view
        const Vec3 eye = Eye();
        return Matrix::Move(eye * -1) * Matrix::Turn({0, lift, distance}, -tilt) * Matrix::Move(eye);
    }
    Camera Lens(float height, float scale) const {          // for a picture `height` pixels high at `scale` pixels per unit
        Camera c;
        c.eye = Eye(), c.at = {0, target, 0};
        c.fov = 2 * std::atan(height / 2 / (focus * scale));
        c.near_ = .08f, c.far_ = 60;
        return c;
    }
    // where a point is seen: x and y on the pane, z its distance
    Vec3 See(Vec3 p) const {
        const Vec3 q = Matrix::Look(Eye(), {0, target, 0}).Point(Lean().Point(p));
        const float d = -q.z, k = focus / std::max(d, .05f);
        return {paneW / 2 + q.x * k, paneH / 2 - q.y * k, d};
    }
};

// The figure rises and sinks and leans to and fro a little all the time, with everything that is drawn around it
inline Matrix Idle(double seconds) {
    return Matrix::Turn({1, 0, 0}, .0287f * float(std::sin(.9386 * seconds - 1.344))) * Matrix::Move({0, .0152f * float(std::sin(1.3574 * seconds - .671)), 0});
}

struct Dice {                                               // random numbers that are the same in every run
    std::minstd_rand engine;
    explicit Dice(unsigned seed) : engine(seed) {}
    float operator()(float a = 0, float b = 1) { return a + (b - a) * float(engine() % 65536) / 65536.f; }
    Vec3 Direction() {
        const float y = (*this)(-1, 1), a = (*this)(0, 2 * pi), r = std::sqrt(1 - y * y);
        return {r * std::cos(a), y, r * std::sin(a)};
    }
};
} // namespace reztools
