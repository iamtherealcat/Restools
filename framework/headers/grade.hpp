#pragma once
#include "../settings/state.hpp"
#include "scene.hpp"
#include "canvas.hpp"

// The looks that the Marketplace offers as "AMBIENCE": they set the world and change the colours of the finished picture.
namespace reztools {
class Grade {
public:
    bool Start(Gpu& gpu);
    void Set(int ambience, World& world);                       // a new one sets time and weather
    bool On() const { return look >= 0; }
    // shows the picture of the scene; uv0, uv1: the part of it that lies on the pane
    void Show(const Canvas& c, Box pane, float radius, const Scene& scene, ImVec2 uv0, ImVec2 uv1);

private:
    Scene bright, across, down;                                 // small pictures: what glows, blurred along both ways
    int pick = -1, blurAcross = -1, blurDown = -1;
    int look = -1;
};
} // namespace reztools
