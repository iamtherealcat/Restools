#pragma once
#include "space.hpp"

// The dancer: a model of the shared skeleton in the proportions of the reference, with its dance; the hair hangs on springs.
namespace reztools {
class Figure {
public:
    bool Start(Scene& scene);                                   // without a model nothing is drawn
    void Step(double seconds, float dt);                        // seconds: since the start of the program
    void Rest() { hanging = false; }                            // it is not seen: later the hair begins without a swing
    void Draw(Scene& scene, const Matrix& place) const;
    void Flat(Scene& mask, const Material& look, const Matrix& floor) const;        // for the shadow
    bool Ready() const { return !model.bones.empty(); }

private:
    struct Strand {                                             // three bones that hang from the head
        int bones[3]{-1, -1, -1};
        Vec3 at[4], was[4], way[3];                             // way: from joint to joint without inertia, in the axes of the head bone
        float length[3]{};
        float radius = .045f;
    };
    Model model;
    Motion dance;
    std::vector<int> from;                                      // of every bone its place in the dance, -1: it rests
    std::vector<Matrix> local, size;                            // of every bone: its place at rest in its parent, its scale
    std::vector<Strand> strands;
    int hips = -1, chest = -1, head = -1;
    Pose pose;
    int look = -1;
    float left = 0;                                             // time that is not simulated yet
    bool hanging = false;

    void Bones(double seconds);
    void Swing();
    std::array<Vec3, 4> Hang(const Strand& s) const;            // where the strand would be without inertia
};
} // namespace reztools
