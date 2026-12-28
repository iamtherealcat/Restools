#pragma once
#include "../settings/state.hpp"
#include "space.hpp"

// Snow, rain and dust of the world: particles that fall through a block of air around the figure and end on the floor.
namespace reztools {
class Weather {
public:
    Weather();
    void Step(float dt, const World& world);
    // the pictures of all that is in the air, the farthest first, moved with the world by `lean`
    void Show(std::vector<Sprite>& snow, std::vector<Sprite>& rain, std::vector<Sprite>& dust, const Matrix& lean, Vec3 eye) const;

private:
    struct Drop { Vec3 at, speed; float size, turn, spin, age, life; };
    struct Cloud { std::vector<Drop> drops; float owed = 0; };
    Dice dice{41};
    Cloud snow, rain, dust;
    int weather = -1, time = -1;                // as they were in the last picture
    Drop Flake(), Streak(), Mote();
    void Fill(Cloud& cloud, float rate, float height, Drop (Weather::*make)());
    void Run(Cloud& cloud, float dt, float rate, Drop (Weather::*make)());
};
} // namespace reztools
