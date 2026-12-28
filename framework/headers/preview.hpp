#pragma once
#include "host.hpp"
#include "../settings/state.hpp"
#include "effects.hpp"
#include "figure.hpp"
#include "rifle.hpp"
#include "stage.hpp"
#include "overlay.hpp"

// The 3D view between the sidebar and the settings: figure, weapon or empty world, with everything that is drawn over it.
namespace reztools {
void PreviewFonts(FontSet& f);                                  // text roles from 96 on
class Preview {
public:
    bool Start(Gpu& gpu, Context& ctx);
    void Draw(const Canvas& c, Box pane, State& state);         // units of the window; also takes the input on the pane
    void Command(const std::vector<std::string>& words);        // "preview ..." lines of a script

private:
    Stage stage;
    Weather weather;
    Figure figure;
    Rifle rifle;
    Effects effects;
    Overlay overlay;
    float yaw = 15.5f * pi / 180;                               // how far the figure or the weapon shall be turned: one value for both
    float turned = yaw, follow = 9;                             // the turn that is seen comes after it with this speed
    float held = 0;                                             // the turn when the drag began
    float raised = 0;                                           // the figure stands on the floor, the weapon floats; both come from the place of the other
    View view;
    float range = 6.145f;                                       // chosen distance to the figure; the weapon is seen from nearer
    bool settled = true;                                        // the camera has arrived and follows the wheel at once
    float inspecting = 0;                                       // seconds since the weapon is inspected
    float statTrak = 0;                                         // how much of its line is seen
    Mode mode = Mode::Player;                                   // what stands in the scene
    Mode shown = Mode::Player;                                  // what the bar below shows
    float waiting = 0;                                          // seconds since the bar shows another one
    float loading = -1;                                         // seconds since something was installed: the models come anew; -1: nothing loads
    bool plated = false;                                        // after that the button keeps its ground until another mode is chosen

    void Input(const Canvas& p, State& state);
    float Follow(float dt);
    void Glide(float dt, State& state);
    void Labels(const Canvas& p, const State& state) const;
    void Loader(const Canvas& p) const;
};
} // namespace reztools
