#include "../headers/weapon.hpp"
#include "../settings/layout.hpp"
#include "../headers/panels.hpp"
#include "../headers/icons.hpp"
#include "../headers/popups.hpp"
#include "../headers/tiles.hpp"

namespace reztools {
namespace {
constexpr float boxX = 10.2f, boxW = 379.2f, head = 49.6f, boxGap = 10.5f, boxRound = 9.5f;
constexpr float rowPitch = 39, cardGap = 12;

// What hangs on a switch: while it is off only the head is left. Folding, the body slides up under the head as one sheet and
// gets lighter; unfolding, it comes a short way down while the lower edge uncovers it. k: how much of its height is seen.
template <class Draw> void Fold(const Canvas& c, float k, bool on, Box b, float body, Draw draw) {
    if (k >= 1) return draw(c.At(b.x, b.y));
    if (k <= 0) return;
    const float seen = body * k;
    const Clip clip(c.Dead(), {b.x, b.y, b.w, head + seen});
    clip.Begin();
    draw(clip.At(b.x, b.y - (on ? motion::unfoldFrom * (1 - k) : body - seen)));
    clip.End({.box = {b.x, b.y - body, b.w, 2 * body + head}, .opacity = on ? std::pow(k, motion::unfoldFade) : k});
}
void Label(const Canvas& c, float x, float y, const Shape& shape, const char* text, float size = 15) {
    Icon(c, x, y, shape, white, size);
    c.Text(x + 23.45f, y, text, white, pLabel);
}
void Number(const Canvas& c, float right, float y, const char* name, float& value, float min, float max, const char* unit) {
    ValueField(c, c.Id(name), {right - 50.2f, y - 15.25f, 50.2f, 29.2f}, value, min, max, unit, pValue);
}
// the tiles of one row or more: which of them was clicked, -1: none
int Clicked(const Canvas& c, const char* name, int count, auto box) {
    int hit = -1;
    for (int i = 0; i < count; i++) {
        Point(c, box(i));
        if (c.Click(c.Id(name, i), box(i))) hit = i;
    }
    return hit;
}
// "Upload" reads no file: it offers pictures that are made of the patterns
struct Sample { const char* name; int pattern; ImU32 color, ground; float density, size; };
constexpr Sample samples[]{{"aurora.png", 3, hex(0x5CF2B8), hex(0x1B1140), 40, 30}, {"ember.png", 0, hex(0xFF8A3C), hex(0x230A06), 34, 20},
                           {"ice.png", 2, hex(0xBFE6FF), hex(0x0A1B2C), 46, 34}, {"candy.png", 1, hex(0xFF7AC8), hex(0x3A1450), 52, 26}};
void Upload(const Canvas& c, Box b, Layers& l) {
    Point(c, b);
    UploadTile(c, b, l.loaded < 0 ? "Upload" : samples[l.loaded].name);
    if (!c.Click(c.Id("upload"), b)) return;
    std::vector<std::string> names;
    for (const Sample& s : samples) names.push_back(s.name);
    OpenList(c, c.Id("samples"), {b.x, b.y, 107, b.h}, std::move(names), l.loaded, [&l](int i) {
        const Sample& s = samples[i];
        const auto paint = [](ImU32 color) { return Paint{Color::From(color), Color::From(color)}; };
        l.loaded = i, l.pattern = s.pattern, l.color = paint(s.color), l.background = paint(s.ground), l.density = s.density, l.size = s.size;
    });
}
void Choice(const Canvas& c, ImGuiID id, Box b, const Shape& shape, const char* text, bool on) {
    const float k = Turn(c, id, on ? 1.f : 0.f, motion::choice), w = 13.2f + 7 + c.Width(text, pButton), x = b.Center().x - w / 2;
    if (k < 1) Outline(c.Fade(1 - k), b, tone::outline, 10.4f, 1.25f);
    if (k > 0) AccentFill(c.Fade(k), b, 10.4f);
    Icon(c, x + 5.9f, b.Center().y + .1f, shape, white, 15);
    c.Text(x + 20.75f, b.Center().y + .1f, text, white, pButton);
}

void DrawTexture(const Canvas& c, Layers& l) {
    const auto tile = [](int i) { return Box{11.1f + 92.35f * float(i), 47.85f, 79.5f, 79.5f}; };
    if (const int hit = Clicked(c, "pattern", 4, tile); hit >= 0) l.pattern = hit, l.loaded = -1;
    for (int i = 0; i < 4; i++) PatternTile(c, tile(i), i, l, l.pattern == i);
    Upload(c, {10.95f, 140.35f, 79.1f, 79.1f}, l);
    float y = 244.25f;
    Label(c, 21.4f, y, icon::palette, "Color");
    const Box undo = Box::Around({331.9f, y - .2f}, 22, 22);
    Icon(c, undo.Center().x, undo.Center().y, icon::undo, c.Hot(undo) ? white : hex(0x797A7D), 15);
    if (c.Click(c.Id("undo"), undo)) l.color = Layers{}.color;
    Swatch(c, c.Id("color"), 359.45f, y + .3f, l.color, 16.4f, false);
    Label(c, 21.4f, y += rowPitch, icon::palette, "Background");
    Swatch(c, c.Id("background"), 359.45f, y, l.background, 16.4f, false);
    Label(c, 21.4f, y += rowPitch, icon::alignLeft, "Density");
    Number(c, 367.7f, y, "density", l.density, 4, 100, " px");
    Label(c, 21.4f, y += rowPitch, icon::expand, "Size");
    Number(c, 367.7f, y, "size", l.size, 4, 100, " px");
    const auto button = [](int i) { return Box{11.3f + 184.8f * float(i), 385.6f, 171.55f, 40.1f}; };
    if (const int hit = Clicked(c, "motion", 2, button); hit >= 0) l.trail = hit == 1;
    Choice(c, c.Id("still"), button(0), icon::circleCircle, "Statonare", !l.trail);
    Choice(c, c.Id("trail"), button(1), icon::stack, "Trail", l.trail);
}
void DrawMaterial(const Canvas& c, Layers& l) {
    const auto tile = [](int i) { return Box{11.1f + 92.35f * float(i), 48, 79.5f, 79.5f}; };
    if (const int hit = Clicked(c, "finish", 4, tile); hit >= 0) l.finish = hit;
    for (int i = 0; i < 4; i++) MaterialTile(c, c.Id("chosen", i), tile(i), i, l.finish == i);
    float y = 151.7f;
    Label(c, 21.4f, y, icon::palette, "Color");
    Swatch(c, c.Id("tint"), 359.45f, y, l.tint, 16.4f, false);
    Label(c, 21.4f, y += rowPitch, icon::material, "Metalness");
    Number(c, 367.7f, y, "metalness", l.metalness, 0, 100, " %");
    Label(c, 21.4f, y += rowPitch, icon::alignLeft, "Roughness");
    Number(c, 367.7f, y, "roughness", l.roughness, 0, 100, " %");
    Label(c, 21.4f, y += rowPitch, icon::eye, "Opacity", 17);
    Number(c, 367.7f, y, "opacity", l.opacity, 0, 100, " %");
}
void DrawChams(const Canvas& c, Layers& l) {
    float y = head + 14;
    Label(c, 21.4f, y, icon::palette, "Color");
    Swatch(c, c.Id("chams color"), 359.45f, y, l.chamsPaint, 16.4f, false);
    Label(c, 21.4f, y += rowPitch, icon::eye, "Opacity", 17);
    Number(c, 367.7f, y, "chams opacity", l.chamsOpacity, 0, 100, " %");
}
void DrawParticles(const Canvas& c, Particles& p) {
    const auto tile = [](int i) { return Box{10.25f + 98.05f * float(i % 4), 45.75f + 94.7f * float(i / 4), 84.6f, 84.6f}; };
    if (const int hit = Clicked(c, "kind", 8, tile); hit >= 0) p.kinds ^= 1u << hit;
    for (int i = 0; i < 8; i++) ParticleTile(c, c.Id("chosen", i), tile(i), i, p.kinds >> i & 1);
    float y = 249.9f;
    Label(c, 20.2f, y, icon::palette, "Color");
    Swatch(c, c.Id("color"), 381.1f, y, p.color, 16.4f, false);
    Label(c, 20.2f, y += rowPitch, icon::sparkles, "Amount");
    Number(c, 389, y, "amount", p.amount, 0, 200, " %");
    Label(c, 20.2f, y += rowPitch, icon::wind, "Speed");
    Number(c, 389, y, "speed", p.speed, 0, 200, " %");
    Label(c, 20.2f, y += rowPitch, icon::expand, "Size");
    Number(c, 389, y, "size", p.size, 0, 200, " %");
}
} // namespace

float WeaponColumn(const Canvas& column, float width, State& state, bool& skins) {
    constexpr float first = 160.6f, second = first + 11.8f, start = 46.6f, foot = 10.2f, bar = 43.2f;       // the cards from above, their heads
    constexpr float textureH = 387.4f, materialH = 244.6f, chamsH = 78.5f, particlesH = 345;                // what folds
    constexpr float sign = 24.8f, switchX = boxX + 354, end = 388.4f;
    const Canvas c = column.At(Pulled(column, {0, -1e4f, width, 2e4f}), 0);
    Layers& l = state.layers;
    Particles& p = state.particles;

    // The switches come first: all heights of a frame have to be those after its click
    struct Part { ImGuiID id; bool& on; float k; };
    const auto part = [&](const char* name, bool& on) { const ImGuiID id = c.Id(name); return Part{id, on, c.Seen(id, on ? 1.f : 0.f)}; };
    Part layers = part("layers", l.on), texture = part("texture", l.texture), material = part("material", l.material), chams = part("chams", l.chams), particles = part("particles", p.on);
    const auto below = [](float top, const Part& part, float body) { return top + head + body * part.k + boxGap; };
    float materialY = 0, chamsY = 0, bodies = 0, third = 0;
    const auto measure = [&] {
        materialY = below(second + start, texture, textureH), chamsY = below(materialY, material, materialH);
        bodies = below(chamsY, chams, chamsH) - boxGap + foot - second - start;
        third = second + start + bodies * layers.k + cardGap;
    };
    const auto click = [&](Part& part, float x, float y, float w, float h) {
        Point(c, Box::Around({x, y}, w, h));
        if (c.Click(sub(part.id, 1), Box::Around({x, y}, w, h))) part.on = !part.on;
        part.k = Turn(c, part.id, part.on ? 1.f : 0.f, motion::fold);
    };
    measure();
    click(layers, end - 22.5f, second + 22.7f, 51, 31);
    if (layers.k >= 1) {
        click(texture, switchX, second + start + sign, 28, 28);
        click(material, switchX, materialY + sign, 28, 28);
        click(chams, switchX, chamsY + sign, 28, 28);
    }
    click(particles, end - 22.5f, third + 21.6f, 51, 31);
    measure();

    // the banner; what is worn may have been taken from a config
    const auto& arsenal = Arsenal();
    const Category& category = arsenal[size_t(std::clamp(state.worn.category, 0, int(arsenal.size()) - 1))];
    const Weapon& weapon = category.weapons[size_t(std::clamp(state.worn.weapon, 0, int(category.weapons.size()) - 1))];
    const Finish& finish = FinishOf(state.worn.skin);
    c.Fill({0, 0, width, first}, tone::card, layout::cardRound);
    c.Text(12.9f, 25.2f, "Weapon", white, pWeapon);
    static const Row settings = Toggle("Weapon").Gear({Toggle("StatTrak line").Show(state.counter), Toggle("Idle sway").Show(state.sway)});
    if (Gear(c, c.Id("gear"), 317.5f, 25.6f, c.IsOpen(c.Id("settings")))) OpenSettings(c, c.Id("settings"), 317.5f, 25.6f, settings);
    Switch(c, c.Id("weapon"), 386.3f, 25.7f, state.weaponOn);
    const Box banner{12.5f, 48.75f, 374.5f, 100};
    SkinBanner(c, banner, weapon, finish);
    if (c.Click(c.Id("banner"), banner)) skins = true;
    c.Text(204.95f, 77.75f, "Skin Changer", hex(0xFAE3EA), pBannerNote);
    c.Text(205, 98.6f, weapon.name, white, pBanner);
    c.Text(205, 119.7f, finish.name, white, pBanner);
    Icon(c, 365.3f, 99.2f, icon::chevronRightBanner, white, 15);

    const auto box = [&](const Canvas& k, float y, Part& part, float body, const Shape& shape, const char* text, auto draw) {
        const Box b{boxX, y, boxW, head + body * part.k};
        Outline(k, b, tone::outline, boxRound, 1.25f);
        Icon(k, b.x + 21.4f, y + sign, shape, white, 17.5f);
        k.Text(b.x + 44.9f, y + sign - .25f, text, white, pLabel);
        RoundSwitch(k.Dead(), sub(part.id, 2), switchX, y + sign, part.on);
        Fold(k.In(text), part.k, part.on, b, body, draw);
    };
    c.Fill({0, second, width, start + bodies * layers.k}, tone::card, layout::cardRound);
    Icon(c, 20.2f, second + 23.1f, icon::squareDashed, white, 17.5f);
    c.Text(43.8f, second + 22.8f, "Custom Layers", white, pSection);
    Switch(c.Dead(), sub(layers.id, 2), end, second + 22.7f, l.on);
    const float under = second + start - head;                                                              // what folds begins at `head`
    Fold(c, layers.k, l.on, {0, under, width, 0}, bodies, [&](const Canvas& e) {
        const Canvas k = e.At(0, -under);
        box(k, second + start, texture, textureH, icon::paletteLarge, "Texture", [&](const Canvas& d) { DrawTexture(d, l); });
        box(k, materialY, material, materialH, icon::material, "Material", [&](const Canvas& d) { DrawMaterial(d, l); });
        box(k, chamsY, chams, chamsH, icon::eyeCircle, "Chams", [&](const Canvas& d) { DrawChams(d, l); });
    });

    const float h = bar + particlesH * particles.k;
    c.Fill({0, third, width, h}, tone::card, layout::cardRound);
    Icon(c, 19, third + 22.75f, icon::sparkles, white, 17.5f);
    c.Text(43.7f, third + 22, "Particles", white, pSection);
    Switch(c.Dead(), sub(particles.id, 2), end, third + 21.6f, p.on);
    Fold(c.In("Particles"), particles.k, p.on, {0, third + bar - head, width, 0}, particlesH, [&](const Canvas& d) { DrawParticles(d.At(0, head - bar), p); });
    return third + h + 3;                               // the way to scroll in the reference ends 3 below the last card
}
} // namespace reztools
