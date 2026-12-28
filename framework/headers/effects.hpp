#pragma once
#include "../settings/state.hpp"
#include "space.hpp"

// What flies around the weapon: eight kinds, several at once. Every change of a setting brings
// a new set, whose members are born one after the other and again and again; those of the old sets stay in the world until their life ends.
namespace reztools {
class Effects {
public:
    bool Start(Scene& scene);
    // place: of the weapon; seen: it is there, so new ones come
    void Step(float dt, const State& state, const Matrix& place, bool seen);
    void Draw(Scene& scene, const Matrix& lean, Vec3 eye);

private:
    enum Kind { Stardust, Mist, Embers, Fireflies, Frost, Energy, Sakura, Void, Count };
    struct Mote {
        int kind = 0, set = 0;
        Vec3 at, way;
        float age = 0, life = 1, size = 0, turn = 0, spin = 0, phase = 0;
        Color color;
    };
    std::vector<Mote> motes;
    std::vector<Sprite> sprites;
    int set = 0;                                // the newest one
    std::array<float, 8> was{};                 // the settings it was made for
    Dice dice{61};
    int look = -1;

    void Bear(Mote& m, const Particles& p, const Matrix& place);
    static void Move(Mote& m, float dt);
};
} // namespace reztools
