#include "model.hpp"
#include "../headers/icons.hpp"

namespace reztools {
Row Toggle(std::string title, bool on) {
    Row r;
    r.title = std::move(title), *r.on = on;
    return r;
}
Row Slide(std::string title, float value, float min, float max, std::string unit) {
    Row r;
    r.kind = Row::Slide, r.title = std::move(title), *r.value = value, r.min = min, r.max = max, r.unit = std::move(unit);
    return r;
}
Row Pick(std::string title, int choice, std::vector<std::string> options) {
    Row r;
    r.kind = Row::Pick, r.title = std::move(title), *r.choice = choice, r.options = std::move(options);
    return r;
}
Row List(std::string title, int choice, std::vector<std::string> options) {
    Row r = Pick(std::move(title), choice, std::move(options));
    r.kind = Row::List;
    return r;
}
Row Tiles(std::string title, int kind, int& choice, std::vector<std::string> options) {
    Row r = List(std::move(title), 0, std::move(options));
    r.kind = Row::Tiles, r.tiles = kind, r.choice = &choice;
    return r;
}

namespace {
constexpr const char* degrees = "\xc2\xb0";
const std::vector<std::string> keys{"Mouse 1", "Mouse 2", "Mouse 3", "Mouse 4", "Mouse 5", "Shift", "Alt", "Always on"};
Row Key(int key) { return List("Key", key, keys); }
void Name(std::vector<Row>& rows, ImGuiID place) {
    for (size_t i = 0; i < rows.size(); i++) rows[i].key = sub(place, int(i)), Name(rows[i].more, rows[i].key);
}
} // namespace

std::vector<Page> Pages(State& s) {
    auto& e = s.esp;
    const std::vector<std::string> styles{"Bar", "Blocks", "Number", "Percent", "Segments", "Combined"};
    std::vector<Page> all{
        {"AimAssist", &icon::crosshair,
         {{Toggle("Enable aimbot").Note("Aim FOV, Aim speed, Aim nearest").Gear({Slide("FOV", 12, 0, 30, degrees), Slide("Speed", 60), Toggle("Aim nearest", true)}),
           List("Targeting", 0, {"Crosshair", "Lowest HP", "Highest damage", "Distance"}).Note("Who the aimbot picks first"),
           Toggle("Multipoints").Note("Head, body and feet points").Gear({Toggle("Auto scale").Info("Chooses the size of the points from the distance"), Slide("Head scale", 0), Slide("Body scale", 0), Toggle("Feet multipoint")}),
           Slide("Hit chance", 0).Info("The shot waits until this share of the bullets would hit"), Slide("Minimum damage", 81, 1, 120, " hp")},
          {Toggle("Refine shot", true).Gear({Slide("Strength", 50), Toggle("Only standing")}),
           Toggle("Extrapolation").Info("Continues the path of a target that moves").Gear({Slide("Ahead", 64, 0, 200, " ms")}),
           Toggle("Backtrack").Gear({Slide("Time", 120, 0, 200, " ms"), Toggle("Show record")}),
           Toggle("Quick stop").Note("Predictive, Edge quick stop").Gear({Toggle("Predictive", true), Toggle("Edge stop")}), Toggle("Quick scope", true)}},
         {{Toggle("Delay shot").Info("Waits for the moment of the best accuracy"),
           Toggle("Double precision").Note("Faster accuracy recovery").Gear({Slide("Recovery", 35), Toggle("Only crouched")}),
           List("Force shot", 0, {"Off", "On hold", "On toggle"}).Note("Shoot ignoring hit chance"), Toggle("Manual shot").Info("You pull the trigger, the aim follows"), Toggle("Duck peek assist")},
          {Toggle("Quick peek assist"), Toggle("Visual aimbot").Color(), Toggle("Leg movement"),
           Toggle("Anti-Aim").Gear({List("Pitch", 0, {"Off", "Down", "Up"}), Slide("Yaw", 90, 0, 180, degrees), Toggle("Jitter")}), Toggle("Knife bot").Info("Strikes when the back is in reach")}}},
        {"Triggerbot", &icon::viewfinderPlus,
         {{Toggle("Enable triggerbot").Note("Shoots when the crosshair rests on a target").Gear({Key(3), Toggle("Hold to use", true)}),
           Slide("Reaction time", 36, 0, 500, " ms"), Pick("Fire mode", 0, {"Single", "Burst", "Auto"}), Slide("Hit chance", 55).Info("The shot waits until this share of the bullets would hit"),
           Slide("Minimum damage", 24, 1, 120, " hp")},
          {Slide("Delay after shot", 90, 0, 500, " ms"), Slide("Burst length", 3, 1, 10, ""), Toggle("Magnet").Note("Pulls the aim to the target").Gear({Slide("FOV", 4, 0, 30, degrees), Slide("Strength", 30)})}},
         {{Toggle("Head", true), Toggle("Body", true), Toggle("Arms and legs"), Toggle("Visualize point").Color()},
          {Toggle("Scoped only", true).Info("Only for weapons with a scope"), Toggle("Not through smoke", true), Toggle("Not while flashed", true), Toggle("Team check", true)}}},
        {"Legit", &icon::clockUser,
         {{Toggle("Legit aim").Note("Human-like aim").Gear({Slide("FOV", 0, 0, 30, degrees), Key(0)}), Slide("Smooth", 15), Pick("Smooth curve", 2, {"Linear", "Ease out", "Curvature"}).Slot(90.05f),
           Slide("Curvature", 0).Info("How far the path bends away from a straight line"), Slide("Reaction time", 48, 0, 500, " ms")},
          {Slide("Recoil control", 0), Slide("RCS dampening", 0), Slide("Minimum damage", 1, 1, 120, " hp")}},
         {{Toggle("Prefer center").Info("Aims at the middle of the body first"), Toggle("Quick stop"), Toggle("Backtrack").Gear({Slide("Time", 80, 0, 200, " ms"), Toggle("Show record")}),
           Toggle("Visualize FOV").Color(), Toggle("Legit edge jump")},
          {Toggle("Legit bunny hop").Gear({Slide("Hit rate", 70), Slide("Delay", 12, 0, 100, " ms")}), Toggle("Auto pistol")}}},
        {"ESP", &icon::eye,
         {{Toggle("Box").Show(e.box).Color(e.boxPaint), Tiles("Box Type", 0, e.boxType, {"Default", "Rounded", "Corners", "3D", "3D Corners", "Cylinder"}).Note("Select ESP type"),
           Toggle("Box Fill").Show(e.fill).Color(e.fillPaint).Note("Color or gradient inside the box"), Toggle("Name").Show(e.name).Color(e.namePaint).Note("Drag in the preview to move"),
           Toggle("Team check").Show(e.team).Info("Shows only players of the other team"), Toggle("Weapon").Show(e.weapon).Color(e.weaponPaint).Note("Held weapon name"),
           Toggle("Grenades").Show(e.grenades).Color(e.grenadePaint), Toggle("Armor Bar").Show(e.armor).Color(e.armorPaint), Tiles("Armor Style", 1, e.armorStyle, styles),
           Toggle("HP Bar").Show(e.health).Color(e.healthPaint).Note("Click the bar in the preview for styles"), Tiles("HP Style", 1, e.healthStyle, styles)}},
         {{Pick("Time", 0, {"Day", "Sunset", "Night", "Neon"}).Slot(70.3f).Show(s.world.time), List("Weather", 0, {"Clear", "Rain", "Snow"}).Show(s.world.weather).Note("Falls over the playground"),
           Toggle("Fog").Show(s.world.fog), Toggle("Particles").Show(s.world.particles).Info("Small lights that float in the air")}}},
        {"Chams", &icon::funnelLines,
         {{Toggle("Enemy chams").Color(), Toggle("Chams overlay", true).Color(), Toggle("Visible color", true).Color(), Toggle("Hidden color", true).Color(), Toggle("Backtrack chams", true).Color()}},
         {{Slide("Opacity", 0), Toggle("Weapon chams").Color(), Toggle("Respect Skin Changer").Info("Keeps the material of the chosen skin"),
           List("Local transparency", 0, {"Always", "Scoped", "Moving", "Never"}).Note("When your model becomes transparent"), Toggle("Hide on intro screens").Note("Team Intro, Team Select, Match End")}}},
        {"Glow", &icon::sliders,
         {{Toggle("Glow ESP").Color(), Slide("Intensity", 79), Pick("Style", 0, {"Outline", "Full", "Pulse"}).Slot(72.5f), Toggle("Dropped bomb glow").Color(), Toggle("Hitchance flag").Info("Shows the hit chance beside the player")},
          {Toggle("Expected damage").Note("On the health bar"), Toggle("Grenade prediction").Gear({Slide("Line width", 2, 1, 6, " px"), Toggle("Show damage", true)}), Toggle("Bullet tracers").Color(), Toggle("Bullet impacts").Color(), Toggle("Sound ESP").Color()},
          {Toggle("World ESP").Note("Weapons, bomb, decoy timers").Gear({Toggle("Weapons", true), Toggle("Bomb", true), Toggle("Decoy timers"), Slide("Distance", 60, 0, 100, " m")}),
           Toggle("Inaccuracy overlay").Gear({Slide("Opacity", 40), Toggle("Fill")}), Toggle("Hit markers").Gear({Toggle("Sound", true), Slide("Volume", 45), Slide("Duration", 400, 100, 999, " ms")}),
           List("Crosshair", 0, {"Default", "Dot", "Cross", "Sniper only"})}},
         {{Toggle("Color correction"), Slide("Exposure", 0), Toggle("Depth of field"), Slide("Vignette", 0), Toggle("Screen tint").Color()},
          {List("Tonemapping", 0, {"Default", "Filmic", "Neutral", "Off"}), Slide("Contrast", 0), Slide("Bloom", 0), Toggle("Fog").Color(), Toggle("Gloves color").Color()},
          {List("Weather", 0, {"Off", "Rain", "Snow", "Ash"}), Toggle("Thirdperson").Gear({Slide("Distance", 120, 50, 250, " cm"), Key(3)}), Toggle("Vote reveal").Info("Shows who voted for what")}}},
        {"Removals", &icon::globeStand,
         {{Toggle("Skybox 2D", true), Toggle("Skybox 3D", true), Toggle("Dynamic shadows", true), Toggle("Carried hostage", true).Info("The model on your shoulder"), Toggle("HUD bottom gradient", true)},
          {Toggle("Flash").Info("The white screen after a flashbang"), Slide("Flash opacity", 59), Toggle("Smoke", true)}},
         {{Toggle("Fog", true), Toggle("Visual recoil", true), Toggle("Scope overlay", true), Toggle("Post processing"), Toggle("Sunlight")},
          {Toggle("Barnlights"), Toggle("Overhead").Info("Names above the players of your team")}}},
        {"Misc", &icon::dotsCircle,
         {{Toggle("Subtick mode", true).Info("Sends the exact time of an input"), Toggle("Bunny hop", true), Toggle("Air strafer", true).Gear({Slide("Smooth", 25), Toggle("Follow keys", true)}), Toggle("Air duck", true), Toggle("Edge jump", true)},
          {Toggle("Jump bug").Gear({Key(4)}), Slide("Slow walk", 100), Toggle("Quick stop").Note("Standalone, rage and legit")}},
         {{Toggle("Avoid collisions"), Toggle("Radar").Note("Enemies, hostages, bomb").Gear({Slide("Size", 60), Slide("Zoom", 40), Toggle("Rotate", true)}), Toggle("Death notices").Gear({Slide("Duration", 8, 1, 30, " s"), Toggle("Only own", true)}),
           Toggle("Event logs").Gear({Toggle("Damage", true), Toggle("Purchases"), Toggle("Votes", true)}), Toggle("Watermark").Color().Note("Offsets in-game HUD by its position")},
          {Toggle("Indicators").Color(), List("Language", 0, {"English", "Deutsch", "Espa\xc3\xb1ol", "Fran\xc3\xa7" "ais", "Polski"}).Note("Menu translation")}}},
    };
    for (Page& p : all)
        for (auto* cards : {&p.left, &p.right})
            for (size_t i = 0; i < cards->size(); i++) Name((*cards)[i], sub(ImHashStr(p.name), int(i * 2) + (cards == &p.right)));
    return all;
}
} // namespace reztools
