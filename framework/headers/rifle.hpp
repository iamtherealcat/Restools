#pragma once
#include "../settings/state.hpp"
#include "space.hpp"

// The weapon: it floats above the middle of the floor, dressed with the layers the user has chosen.
namespace reztools {
class Rifle {
public:
    bool Start(Scene& scene);
    void Restart() { slide = 0; }                               // a new scene: the pattern begins anew
    void Step(double seconds, float dt, const State& state, float turned, float height);
    void Draw(Scene& scene, const Matrix& lean, const State& state) const;
    Matrix Place() const { return place; }                      // of the middle of the weapon, the barrel along -x
    static constexpr float length = .628f;                      // in units of the world

private:
    Model model;
    int look = -1;
    Matrix place;
    float slide = 0;                                            // how far the pattern has moved, in lengths of its tile
    float neon = 0;                                             // seconds since this material was chosen
    float turned = 0;                                           // about the upright
    std::array<int, 4> was{};                                   // what makes the pattern begin anew when it changes
};
} // namespace reztools
