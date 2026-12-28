#include "../headers/market.hpp"
#include "../settings/model.hpp"
#include "../settings/panels.hpp"
#include "../headers/submenus.hpp"
#include "../headers/controls.hpp"
#include "../headers/icons.hpp"

namespace reztools {
namespace {
struct Offer { const char *name, *author, *rating, *kind; ImU32 from, to; };
constexpr Offer offers[]{
    {"Sunset Boulevard", "Dusk", "4.9", "AMBIENCE", hex(0xEE7D46), hex(0x672770)}, {"Neon Nights", "Nova", "4.8", "AMBIENCE", hex(0xFC34C1), hex(0x29184A)},
    {"Arctic Silence", "dev", "4.6", "AMBIENCE", hex(0xB6E2FF), hex(0x375480)},            {"Rainy Dust", "Creator", "4.5", "AMBIENCE", hex(0x515E73), hex(0x1F222D)},
    {"Clean Legit", "Reztools", "4.9", "CONFIG", hex(0x36DA33), hex(0x1A442A)},            {"Visual Pack", "guest", "4.7", "CONFIG", hex(0x8D43EF), hex(0x341B5C)},
    {"Tournament HUD", "Contributor", "4.4", "CONFIG", hex(0xEEB744), hex(0x463412)},      {"Movement King", "user01234", "4.6", "CONFIG", hex(0x19B9E0), hex(0x163447)}};
int busy = -1;                          // the card that is being installed
unsigned installed = 0;                 // bits

// An ambience is a look of the scene, a config a set of values for the box around the figure and for the weapon
struct Config { int boxType, health; bool fill; ImU32 from, to; int pattern; ImU32 color; unsigned particles; };
constexpr Config configs[]{{0, 0, false, hex(0xF2F4F5), hex(0x36DA33), 2, hex(0x7CF29A), 0}, {4, 1, true, hex(0x8D43EF), hex(0xFC34C1), 3, hex(0xB45CFF), 1u | 1u << 6},
                           {2, 2, false, hex(0xEEB744), hex(0xFFF1C4), 0, hex(0xEEB744), 1u << 2}, {5, 4, true, hex(0x19B9E0), hex(0x5CF2E8), 1, hex(0x19B9E0), 1u << 5}};
void Equip(State& s, int offer) {
    if (offer < 4) { s.ambience = offer; return; }
    const Config& k = configs[offer - 4];
    const auto paint = [](ImU32 a, ImU32 b) { Paint p; p.from = Color::From(a), p.to = Color::From(b), p.gradient = a != b; return p; };
    s.esp.boxType = k.boxType, s.esp.healthStyle = k.health, s.esp.fill = k.fill, s.esp.boxPaint = paint(k.from, k.to);
    s.layers.pattern = k.pattern, s.layers.loaded = -1, s.layers.color = paint(k.color, k.color), s.particles.kinds = k.particles;
}
} // namespace

void InstallStep(float dt, State& s) {
    if (s.loading < 0) return;
    if (busy >= 0 && installed >> busy & 1) busy = -1;               // "Installed" is dimmed for one more frame
    const float before = s.loading;
    s.loading += dt;
    const auto at = [&](float t) { return before < t && s.loading >= t; };
    if (at(motion::leading)) {
        if (busy >= 0) Equip(s, busy);
        s.page = EspPage, s.skins = false, s.mode = Mode::Weapon;                        // the menu draws it from the next frame on
    }
    if (busy >= 0 && at(motion::installing)) installed |= 1u << busy;
    if (at(motion::installed)) leaving = 1;
    if (s.loading >= motion::loaded) s.loading = -1;
}

void Market(const Canvas& c, State& s) {
    c.Text(6.25f, 7.85f, "Marketplace", paper::text, pMarket);
    for (int i = 0; i < 8; i++) {
        const Offer& o = offers[i];
        const Box b{i % 2 ? 172.9f : 6.2f, 21.6f + 100.77f * float(i / 2), 160.5f, 94.8f};
        Quad q = c.Make(b, 6, c.ctx->gpu ? c.ctx->gpu->Shader("offer") : -1);
        c.Effect(q.Set(0, o.from).Set(1, o.to));
        c.Text(b.x + 8.5f, b.y + 11.8f, o.kind, white, pTag);
        c.Text(b.x + 8.2f, b.y + 69, o.name, white, pOffer);
        const float end = b.x + 8.4f + c.Text(b.x + 8.4f, b.y + 81.5f, o.author, alpha(white, .75f), pAuthor);
        Icon(c, end + 9, b.y + 81.2f, icon::starFilled, alpha(white, .75f), 10);
        c.Text(end + 15.5f, b.y + 81.5f, o.rating, alpha(white, .75f), pAuthor);
        // the button grows to the left when it says "Installed"
        const bool have = installed >> i & 1;
        const float w = have ? 62.3f : 40.8f;
        const Box button{b.x + 153.9f - w, b.y + 5.6f, w, 15.8f};
        if (c.Click(c.Id("install", i), button.Grow(2)) && s.loading < 0) busy = i, s.loading = 0;
        const Canvas k = c.Fade(busy == i ? .8f : 1);
        k.Fill(button, hex(0x111116), 3.5f);
        if (have) k.Text(button.x + 7.8f, button.Center().y - .5f, "Installed", white, pInstall), k.Symbol(button.Right() - 11.4f, button.Center().y + .1f, icon::check, white, 7.4f, 1.5f);
        else k.Text(button.Center().x, button.Center().y - .5f, "Install", white, pInstall, .5f);
    }
}
} // namespace reztools
