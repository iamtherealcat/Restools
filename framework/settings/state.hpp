#pragma once
#include "seen.hpp"
#include <any>
#include <functional>
#include <unordered_map>

// Everything the menu shows and changes. The pages, the panels and the preview all work on this one object.
namespace reztools {
using namespace rez;

inline const Color violet = Seen(Color::From(hex(0x994EF1)));       // of every colour that nobody has changed
struct Paint {                              // a colour or a gradient of two
    Color from = violet, to = violet;
    bool gradient = false;
    float angle = 135;                      // degrees
    Color stops[2]{Color::From(hex(0x5B36F4)), violet};     // of the gradient while it shows one colour
};
enum class Mode { Player, Weapon, World };  // of the preview

struct Esp {
    bool box = true, fill = false, name = true, team = true, weapon = true, grenades = true, armor = true, health = true;
    int boxType = 4;                        // Default, Rounded, Corners, 3D, 3D Corners, cylinder
    int armorStyle = 1, healthStyle = 0;    // Bar, Blocks, Number, and three more without a name
    Paint boxPaint{Seen(Color::Hsv(.9473f, .887f, .9164f)), Seen(Color::Hsv(.4694f, .677f, .945f)), true, 135}, fillPaint{Seen(Color::From(hex(0xB40000, .31f))), Seen(Color::From(hex(0xB40000, .31f)))};
    int side[5]{0, 2, 0, 3, 1};             // where health, armor, weapon, name and grenades stand: left, top, right, bottom
    int rank[5]{0, 1, 2, 3, 4};             // on the same side the smaller one is nearer to the box
    Paint namePaint, weaponPaint, grenadePaint, armorPaint{Color::From(hex(0x21FF07)), Color::From(hex(0x21FF07))}, healthPaint;
};
struct World {
    int time = 1;                           // Day, Sunset, Night, Neon
    int weather = 2;                        // Clear, Rain, Snow
    bool fog = false, particles = false;
};
struct Layers {                             // "Custom Layers" of the weapon
    bool on = true, texture = true, material = true, chams = false;
    int pattern = 2;                        // Shards, Dots, Veins, Wave
    int loaded = -1;                        // the sample behind "Upload" that has set all values of the texture
    Paint color{Color::From(hex(0x02F9FD)), Color::From(hex(0x02F9FD))}, background{Color::From(black), Color::From(black)};
    float density = 24, size = 24;          // px
    bool trail = true;                      // else it stands still ("Statonare")
    int finish = 1;                         // Flat, Metal, Glass, Neon
    Paint tint{Color::From(hex(0x3F3F41)), Color::From(hex(0x3F3F41))};
    float metalness = 28, roughness = 30, opacity = 100;    // %
    Paint chamsPaint;                       // the whole weapon in one colour
    float chamsOpacity = 60;                // %
};
struct Particles {
    bool on = true;
    unsigned kinds = 1;                     // bits: Stardust, Mist, Embers, Fireflies, Frost, Energy, Sakura, Void
    Paint color{Seen(Color::From(hex(0x4EFF0A))), Seen(Color::From(hex(0x4EFF0A)))};
    float amount = 100, speed = 100, size = 100;            // %
};
struct User {                               // the popover at the foot of the sidebar
    std::string name = "Guest";
    bool signedIn = false, sounds = true, autoUpdate = true;
    int channel = 1;                        // Beta, Stable, Dev
    int active = 35;                        // features that are on
    double since = 0;                       // seconds in the menu
};
struct Skin { int category = 0, weapon = 0, skin = 4; };    // places in the lists of the Skin Changer
struct State {
    int page = 3;                           // AimAssist, Triggerbot, Legit, ESP, Chams, Glow, Removals, Misc
    bool skins = false;                     // the Skin Changer stands in the place of the settings beside the weapon
    int resets = 0;                         // counted up when all settings go back to their first values
    Mode mode = Mode::Player;
    Esp esp;
    World world;
    Layers layers;
    Particles particles;
    bool weaponOn = true;                   // the switch of the card "Weapon"
    bool counter = true, sway = true;       // behind its gear: the line of the kills while it is inspected; it floats up and down
    int category = 1, weapon = 2, skin = -1;        // of the Skin Changer; skin -1: none is chosen
    std::string words;                      // its search
    int order = 0;                          // of its cards: Popular, Rarity, Name
    Skin worn;                              // what the banner shows: the last weapon that was given a skin
    std::unordered_map<int, int> dressed{{0, 4}};           // the skins of all weapons that have one
    int& Dress(int list, int place) { return dressed.try_emplace(list * 100 + place, -1).first->second; }
    User user;
    bool quit = false;                      // the program is to end
    int restarts = 0;                       // counted up when the menu is to open anew
    std::function<std::any()> keep;         // the values of rows that are not in here, for a saved config
    std::function<void(const std::any&)> restore;
    int theme = 2;                          // Dark, Light, Blue Neon, Red Carbon, Purple Matrix
    int scale = 3;                          // 90, 100, 110, 125 %
    bool inspect = false, compare = false;
    float loading = -1;                     // seconds since "Install" was clicked, below 0: nothing loads
    int ambience = -1;                      // the look of the scene that was installed: Sunset Boulevard, Neon Nights, Arctic Silence, Rainy Dust
};
} // namespace reztools
