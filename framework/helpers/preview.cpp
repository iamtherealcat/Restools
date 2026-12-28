#include "../headers/preview.hpp"
#include "../settings/sharp.hpp"
#include "../settings/theme.hpp"
#include "../data/ids.h"
#include "../headers/icons.hpp"
#include <cstdlib>

namespace reztools {
namespace {
// places on the pane, in units from its corner
constexpr Box hint{10.16f, 10.52f, 131.6f, 45.9f}, button{316.76f, 10.07f, 94.6f, 28.4f}, bar{133.8f, 618.6f, 153.9f, 32.3f};
constexpr float segmentW = 45.1f, segmentH = 25.2f, segmentStep = 50.9f;
constexpr Box Segment(int i) { return {bar.x + 3.65f + segmentStep * float(i), bar.y + 3.55f, segmentW, segmentH}; }
constexpr Way fade{.24f, ease::css};                        // the chosen mode
constexpr float overlayGoes = .025f, sceneFollows = .042f;  // seconds after it: first the drawings leave, then the figure
constexpr float closeTime = 4.855f, spinTime = 4.895f;       // seconds until the camera goes back by itself and until the weapon stands
constexpr float spin = .975f;                               // radians in a second
constexpr float byHand = 40, byItself = 9;                  // how fast the turn seen follows the wanted one, in a second
constexpr float dragged = .01235f;                          // radians for one unit of the pointer
constexpr float hover = 1.2465f;                            // height of the weapon
constexpr float nearest = 2, farthest = 8;                  // of the distances to the figure
constexpr float sheetFrom = 1.17f, anewFrom = 1.435f, loaderFrom = 1.918f, sceneFrom = 2.334f, sceneFade = .41f;       // seconds after "Install"
constexpr float facing = 15.5f * pi / 180, aslant = -.35f;    // how the figure and the weapon stand in a new scene
constexpr int fLoader = 101, fKills = 102, fMark = 103, fAdvice = 104;
float Share(Mode mode) { return mode == Mode::Player ? 1.f : .63f; }        // the weapon and the empty floor are seen from this part of the distance
} // namespace

void PreviewFonts(FontSet& f) {
    Overlay::Fonts(f, 96);
    const auto add = [&](int face, int file, float size, float spacing) { f.Add(face, file, size, spacing - .0085f * size), Sharpen(f, face); };
    add(fLoader, FONT_450, 12.5f, 0);
    add(fKills, FONT_600, 13.5f, 0), f.Add(fMark, FONT_600, 6.7f, 0), Sharpen(f, fMark);
    add(fAdvice, FONT_600, 10.85f, .27f);
}
bool Preview::Start(Gpu& gpu, Context&) { return stage.Start(gpu) && figure.Start(stage.scene) && rifle.Start(stage.scene) && effects.Start(stage.scene) && Overlay::Start(gpu); }

void Preview::Command(const std::vector<std::string>& words) {
    const auto num = [&](size_t i, float other = 0) { return i < words.size() ? float(std::atof(words[i].c_str())) : other; };
    if (words.size() < 2) return;
    if (words[1] == "yaw") turned = yaw = num(2) * pi / 180;
    if (words[1] == "distance") view.distance = num(2), range = view.distance / Share(mode);
}

void Preview::Input(const Canvas& p, State& state) {
    for (int i = 0; i < 3; i++) if (p.Click(p.Id("mode", i), Segment(i))) state.mode = Mode(i);
    if (shown == Mode::Player && p.Click(p.Id("compare"), button)) state.compare = !state.compare;
    if (shown == Mode::Weapon && p.Click(p.Id("inspect"), button)) state.inspect = !state.inspect;
    if (mode == Mode::Player) overlay.Compare(p, state.compare), overlay.Input(p.In("overlay"), state.esp);
    const Box all{0, 0, paneW, paneH};
    if (p.Drag(p.Id("turn"), all)) {
        if (ImGui::IsMouseClicked(0)) held = turned;
        if (mode != Mode::World) yaw = held + (p.Mouse().x - p.ctx->grab.x) * dragged, follow = byHand;
    }
    if (p.ctx->wheel != 0 && p.Over(all)) range = std::clamp(range * std::exp(-p.ctx->wheel * .09f), nearest, farthest), p.ctx->wheel = 0;
}

// The scene changes a moment after the bar and then catches up. Returns the seconds it has to go on
float Preview::Follow(float dt) {
    waiting = shown != mode ? waiting + dt : 0;
    if (waiting <= sceneFollows) return dt;
    mode = shown, settled = false;
    waiting = 0;
    return sceneFollows;
}

void Preview::Glide(float dt, State& state) {
    if (state.inspect && (inspecting += dt) > spinTime) state.inspect = false;
    if (state.inspect) yaw += spin * dt, follow = byItself;
    else inspecting = 0;
    const bool player = mode == Mode::Player, close = state.inspect && inspecting < closeTime;
    raised = approach(raised, player ? 0 : hover, 6, dt);
    const float target = player ? .95f : 1.25f, lift = close ? .17f : .05f, distance = range * Share(mode) * (close ? .62f : 1);
    if (close) settled = false;
    const float rate = close ? 3.f : settled ? 25.f : 6.f;
    view.target = approach(view.target, target, rate, dt);
    view.lift = approach(view.lift, lift, rate, dt);
    view.distance = approach(view.distance, distance, rate, dt);
    if (!close && std::abs(view.distance - distance) + std::abs(view.target - target) + std::abs(view.lift - lift) < .01f) settled = true;
    statTrak = close ? 1 - std::exp(-10.5f * inspecting) : approach(statTrak, 0, 20, dt);
}

void Preview::Draw(const Canvas& c, Box pane, State& state) {
    const Canvas p = c.In("preview").At(pane.x, pane.y);
    const float dt = c.ctx->dt;
    const float before = loading;
    if (state.loading >= sheetFrom && loading < 0) loading = state.loading, plated = true;
    else if (loading >= 0 && (loading += dt) > sceneFrom + sceneFade) loading = -1;
    if (before < anewFrom && loading >= anewFrom) turned = yaw = state.mode == Mode::Player ? facing : aslant, rifle.Restart();
    if (shown != state.mode && loading < 0) plated = false;
    stage.grade.Set(state.ambience, state.world);
    view.tilt = stage.grade.On() ? 0 : .0103f;
    shown = state.mode;
    Input(p, state);
    const float step = Follow(dt);
    Glide(step, state);
    weather.Step(dt, state.world);
    turned = approach(turned, yaw, follow, dt);
    const Matrix place = Idle(c.ctx->clock) * Matrix::Turn({0, 1, 0}, turned) * Matrix::Move({0, raised, 0});
    if (mode == Mode::Player) figure.Step(c.ctx->clock, dt);
    else figure.Rest();
    rifle.Step(c.ctx->clock, step, state, turned, raised);
    effects.Step(dt, state, rifle.Place(), mode == Mode::Weapon);
    if (mode == Mode::Player && figure.Ready()) stage.Shadow([&](Scene& s, const Material& m, const Matrix& laid) { figure.Flat(s, m, place * laid); });
    if (stage.Begin(c, pane, view, state.world, dt)) {
        if (mode == Mode::Player) figure.Draw(stage.scene, place * stage.lean);
        if (mode == Mode::Weapon) rifle.Draw(stage.scene, stage.lean, state);
        effects.Draw(stage.scene, stage.lean, view.Eye());
        stage.End(c, pane, weather);
    }
    Clip inside(p, {0, 0, paneW, paneH});
    if (mode == Mode::Player && waiting < overlayGoes) {
        {
            const float left = state.compare ? overlay.Split() : 0;
            Clip after(inside, {left, 0, paneW - left, paneH});
            overlay.Draw(after.In("overlay"), state.esp, view, place);
        }
        if (state.compare) overlay.Divider(inside);
        if (overlay.Held()) yaw = 0, follow = byItself;             // the sides of the box are clear when the figure looks at the viewer
    }
    if (statTrak > .01f && state.counter && mode != Mode::Player) {
        const Canvas line = inside.Fade(statTrak);
        const ImU32 orange = hex(0xE28742);
        line.Text(104.6f, 583, "StatTrak", orange, fKills), line.Text(159.4f, 582, "TM", orange, fMark), line.Text(173.9f, 583, "Confirmed Kills: 1\u00a0337", orange, fKills);
    }
    if (loading >= 0) Loader(inside);
    Labels(inside, state);
}

// Covers the scene while the models come: a pulsing logo and a bar that runs full, then the sheet lets the scene through
void Preview::Loader(const Canvas& p) const {
    static constexpr Bezier run{.335f, .342f, .291f, .794f}, leave{.20f, .17f, .38f, 1.01f};
    const float done = std::clamp((loading - sceneFrom) / sceneFade, 0.f, 1.f);
    const Canvas s = p.Fade(1 - leave(done));
    s.Fill({0, 0, paneW, paneH}, hex(0x0D0E11), 12);
    const float since = loading - loaderFrom;
    if (since < 0) return;
    const int first = s.dl->VtxBuffer.Size;
    s.Fade(.75f + .25f * std::cos(2 * pi * since / 1.5f)).Symbol(210.4f, 315.4f, icon::logoReztools, hex(0xFF3B51), 60.5f);
    for (int i = first; i < s.dl->VtxBuffer.Size; i++) if (auto& v = s.dl->VtxBuffer[i]; v.pos.y < s.P(0, 315.4f).y) v.col = alpha(v.col, .28f);
    s.Text(209.9f, 363.3f, "Loading models...", hex(0x8A8B8E), fLoader, .5f);
    const Box rail{140.1f, 381.8f, 140.8f, 3.75f};
    s.Fill(rail, hex(0x1C1D20), 1.9f);
    s.Fill({rail.x, rail.y, std::max(rail.h, rail.w * run(std::min(1.f, since / .275f))), rail.h}, accent.right, 1.9f);
}

void Preview::Labels(const Canvas& p, const State& state) const {
    p.Fill(hint, rgb(0, 0, 0, 120), 8.5f);
    p.Symbol(30.96f, 33.9f, icon::mouse, white, 20);
    p.Text(49.76f, 25.83f, "Drag to rotate", white, fAdvice);
    p.Text(49.76f, 41.13f, "Scroll to zoom", white, fAdvice);
    if (shown != Mode::World) {
        const bool player = shown == Mode::Player;
        if (plated) p.Fill(button, rgb(0, 0, 0, 120), 8.7f);
        else if (p.Hot(button)) p.Fill(button, rgb(20, 24, 26, 128), 8.7f);
        else if (player && state.compare) p.Fill(button, rgb(0, 0, 0, 64), 8.7f);
        if (player && state.compare) p.Frame(button, alpha(accent.ring, .9f), 8.7f, 1.2f);
        if (player) p.Symbol(335.86f, 24.27f, icon::compare, white, 15);
        else p.Symbol(341.66f, 24.45f, icon::eyeOpen, white, 17.5f);
        p.Text(399.1f, 24.2f, player ? "Compare" : "Inspect", white, fButton, 1);
    }
    p.Fill(bar, hex(0x0E0F11, .95f), 11);
    static constexpr const Shape* icons[]{&icon::person, &icon::pistol, &icon::cube};
    static constexpr ImVec2 places[]{{158.96f, 635.17f}, {210.16f, 635.37f}, {261.16f, 634.87f}};
    for (int i = 0; i < 3; i++) {
        const bool on = int(state.mode) == i;
        const float t = p.Go(p.Id("segment", i), on ? 1.f : 0.f, fade);
        if (t > .002f) AccentFill(p.Fade(t), Segment(i), on || t == 1 ? 7.8f : 0);      // the one that leaves loses its round corners, as in the reference
        p.Symbol(places[i].x, places[i].y, *icons[i], white, 17.5f);
    }
}
} // namespace reztools
