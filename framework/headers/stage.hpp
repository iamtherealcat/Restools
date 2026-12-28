#pragma once
#include "../settings/state.hpp"
#include "grade.hpp"
#include "space.hpp"
#include "weather.hpp"
#include "canvas.hpp"

// The 3D picture of the pane: sky, floor with its lines, what stands on it, weather.
namespace reztools {
class Stage {
public:
    bool Start(Gpu& gpu);
    // before Begin: what stands on the floor is drawn once more, laid flat on it, for its shadow
    template <class Draw> void Shadow(Draw&& draw) {
        if (!mask.Begin(160, 160, Above(), 0, {0, 0, 0, 0})) return;
        Material m;
        m.shader = plain;
        draw(mask, m, Laid());
        mask.End(), shaded = true;
    }
    // begins the picture for the pane; between the two calls the figure or the weapon is drawn into `scene`
    bool Begin(const Canvas& c, Box pane, const View& view, const World& world, float dt);
    void End(const Canvas& c, Box pane, const Weather& weather);

    Scene scene;
    Grade grade;                                    // shows the finished picture
    Matrix lean;                                    // place of everything in the world
    float cell = 1;                                 // pixels per unit of the pane

private:
    static constexpr Vec3 shadowAt{-.3f, 0, -.15f};
    static constexpr float shadowSize = 3;          // units of the floor in the picture of the shadow
    Scene mask;
    int plain = -1;
    bool shaded = false;
    static Camera Above();
    static Matrix Laid();
    Gpu* gpu = nullptr;
    ImTextureID colors = 0;                         // of the sky, two columns for each time of the day
    int skyLook = -1, floorLook = -1, snowLook = -1, rainLook = -1, dustLook = -1;
    Mesh floor;
    Vec3 eye;
    float fog = 0;
    int w = 0, h = 0;
    ImVec2 corner{};                                // of the picture on the screen
    std::vector<Sprite> snow, rain, dust;
};
} // namespace reztools
