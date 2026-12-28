#include "../headers/profile.hpp"
#include "../settings/layout.hpp"
#include "../settings/panels.hpp"
#include "../headers/market.hpp"
#include "../headers/panels.hpp"
#include "../headers/submenus.hpp"
#include "../headers/controls.hpp"
#include "../headers/icons.hpp"

namespace reztools {
namespace {
constexpr ImVec2 popover{218.2f, 324.5f};
constexpr float round = 6.5f, firstLine = 115.95f, pitch = 29.83f, reachUp = 12, reachH = 22.7f;     // reach: the part of a line that feels the pointer
struct Line { const char* text; const Shape* icon; ImVec2 at; };                        // at: corner of its panel, from that of the popover
const Line lines[]{{"Menu Settings", &icon::slidersPop, {225.3f, 98.8f}}, {"Theme", &icon::grid, {-129.3f, 129.3f}}, {"Update", &icon::star, {225.3f, 160.1f}},
                   {"Configs", &icon::configs, {225.3f, 190.3f}}, {"Marketplace", &icon::cubePop, {225.8f, 220}}, {"Help Center", &icon::userQuestion, {-164.3f, 249.6f}}};
struct {
    int over = -1, last = -1, sub = -1; // line under the pointer, the last one that was, open panel
    float rest = 0;                     // seconds the pointer has been on the line, or away from all lines
    float wait = 0;                     // so long it has to rest there until the panel of the line opens
    float left = 0;                     // since it has left the panel
    float closed = 9;                   // since the last panel was closed
    bool entered = false;
    Box area;                           // the popover in pixels
    float low = 0;                      // lower end of the window, pixels
} pop;

// both kinds of panels grow out of their lower left corner like a spring; the first picture of the original shows them half a frame old
LayerStyle Swing(const Popup& me, ImVec2 size) {
    const float t = std::max(0.f, me.age - .008f), turn = motion::panelTurn * t;
    const float gap = motion::panelFrom * std::exp(-motion::panelRate * t) * (std::cos(turn) + motion::panelRate / motion::panelTurn * std::sin(turn));
    return {.box = {-12, -12, size.x + 24, size.y + 24}, .opacity = unit(t / motion::panelFade), .scale = 1 - gap, .pivot = {0, size.y}};
}

void DrawPanel(const Canvas& c, Popup& me, State& state) {
    if (pop.sub < 0) return;
    const auto which = SubMenu(pop.sub);
    const ImVec2 size = SizeOf(which);
    if (c.Over({0, 0, size.x, size.y}) || c.ctx->active || ImGui::GetIO().WantTextInput) pop.left = 0, pop.entered = true;
    else if (pop.entered || !pop.area.Has(ImGui::GetIO().MousePos)) pop.left += c.ctx->dt;
    if (pop.left > motion::leaveAfter && which != Marketplace && !leaving) {                // the Marketplace stays while the pointer is elsewhere
        pop.sub = -1, pop.closed = 0, me.open = false;
        return;
    }
    const LayerStyle style = Swing(me, size);
    Behind(c);
    c.Begin();
    Sheet(c, {0, 0, size.x, size.y}, round);
    if (DrawSubMenu(c.In(which), which, state)) me.age = c.ctx->dt / 2;                    // it opens anew with the accent, from the next frame on
    c.End(style);
}

// p: the canvas of the popover
void Place(const Canvas& p, State& state, bool anew) {
    const auto which = SubMenu(pop.sub);
    const ImVec2 size = SizeOf(which);
    float x = lines[which].at.x;
    if (x < 0 && p.P(x, 0).x < 8) x = lines[MenuSettings].at.x;                          // no room beside the window
    const float y = std::min(lines[which].at.y, (pop.low - p.pos.y) / p.z - 8.3f - size.y);
    Popup& panel = p.Open(p.Id("panel"), {x, y, size.x, size.y}, [s = &state](Canvas& c, Popup& me) { DrawPanel(c.Glide(true, false), me, *s); });
    panel.keep = true, panel.out = 0, panel.in = 0;
    if (anew) panel.age = 0, pop.left = 0, pop.entered = false, Reopened();
}

void DrawPopover(const Canvas& c, Popup& me, State& state) {
    pop.area = me.Pixels();
    Behind(c);
    c.Begin();
    Sheet(c, {0, 0, popover.x, popover.y}, round);
    c.Image(avatar, {10.5f, 7.1f, 41.8f, 41.8f}, 8);
    c.Text(64.4f, 21, state.user.name, paper::text, pName);
    c.Text(64.35f, 35.85f, state.user.signedIn ? "Signed in" : "Not signed in", paper::note, pNote);
    const int minutes = int(state.user.since / 60);
    const std::string time = minutes < 60 ? Format("%dm", minutes) : Format("%dh %dm", minutes / 60, minutes % 60);
    static constexpr const char* names[]{"in menu", "favorite", "active"};
    for (int i = 0; i < 3; i++) {
        const float x = 10.3f + 67 * float(i);
        c.Fill({x, 56.3f, 63.5f, 33}, paper::box, 6);
        if (i == 1) c.Fill({x + 7.2f, 66.2f, 9.3f, 1.8f}, paper::text, .6f);             // nothing is marked as a favourite
        else c.Text(x + 6.9f, 65.9f, i ? Format("%d", state.user.active) : time, paper::text, pStat);
        c.Text(x + 6.8f + .15f * float(i), 77.6f, names[i], paper::caption, pStatNote);
    }
    c.Fill({10.3f, 95.9f, 197.5f, 1}, paper::line);
    c.Fill({10.3f, 283.2f, 197.5f, 1}, paper::line);

    int over = -1;
    bool now = false;
    for (int i = 0; i < subMenus; i++) {
        const float y = firstLine + pitch * float(i);
        const Box hit{4, y - reachUp, popover.x - 8, reachH};
        if (c.Hot(hit)) over = i;
        if (c.Click(c.Id("line", i), hit)) now = true;
        const Canvas l = c.Fade(over == i ? paper::shade : 1);
        Icon(l, 19.55f, y - .5f, *lines[i].icon, paper::icon, 14);
        l.Text(34.95f, y - .75f, lines[i].text, paper::text, pLine);
        Icon(l, 201.8f, y, icon::chevronRightPop, paper::icon, 14);
    }
    const Box out{4, 302.65f - reachUp, popover.x - 8, reachH};
    const Canvas l = c.Fade(c.Hot(out) ? paper::shade : 1);
    Icon(l, 19.75f, 302.7f, icon::logout, paper::leave, 14);
    l.Text(35.9f, 302.35f, "Log Out", paper::text, pLine);
    if (c.Click(c.Id("log out"), out)) state.user.name = "Guest", state.user.signedIn = false, leaving = 1;
    c.End(Swing(me, popover));

    if (over != pop.over) {
        // decided when the pointer comes: not long while a panel is open or was just closed, or when it comes back to its line.
        // A panel that closes while the pointer is on its line stays closed.
        const bool soon = pop.sub >= 0 || pop.closed < motion::justNow || (over == pop.last && pop.rest < motion::justNow);
        pop.wait = over == pop.sub ? motion::never : pop.sub == Marketplace ? motion::restShop : !soon ? motion::restFirst : over == Marketplace ? motion::restBig : motion::restNext;
        if (over >= 0) pop.last = over;
        pop.over = over, pop.rest = 0;
    } else pop.rest += c.ctx->dt;
    pop.closed += c.ctx->dt;
    const bool other = over >= 0 && over != pop.sub && (now || pop.rest >= pop.wait);
    if (other) pop.sub = over;
    if (pop.sub >= 0) Place(c, state, other);
}
} // namespace

void ProfileBlock(const Canvas& stage, const Canvas& c, Box block, State& state) {
    const ImGuiID id = stage.Id("profile");
    Context& ctx = *c.ctx;
    state.user.since += ctx.dt;
    InstallStep(ctx.dt, state);
    const auto close = [&] { ctx.Close(sub(id, "panel")), ctx.Close(id), pop.sub = -1, pop.closed = 9, leaving = 0; };
    if (leaving > 0 && --leaving == 0) close();

    const Canvas b = c.At(block.x, block.y).In("user");
    const Box all{0, 0, block.w, block.h};
    if (b.Hot(all)) b.Fill(all, hex(0x16151A), 8);
    b.Image(avatar, {3.25f, 4.05f, 43.2f, 43.4f}, 10);
    b.Text(57.35f, 17.05f, state.user.name, white, pUser);
    b.Text(57.5f, 34.95f, state.user.signedIn ? "Signed in" : "Not signed in", hex(0x77787E), pUserNote);
    Icon(b, 242.75f, 26.35f, icon::chevronRight, hex(0xE3E3E5), 15);

    bool open = stage.IsOpen(id);
    if (!open) Point(b, all);
    if (open && (ImGui::IsMouseClicked(0) || ImGui::IsMouseClicked(1))) {
        const ImVec2 m = ImGui::GetIO().MousePos;
        const Popup* panel = ctx.Find(sub(id, "panel"));
        if (!ctx.Find(id)->Pixels().Has(m) && !(panel && panel->open && panel->Pixels().Has(m)) && !b.Pixels(all).Has(m)) close(), open = false;
    }
    if (open && !ctx.taken && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        ctx.taken = true;
        if (pop.sub >= 0) ctx.Close(sub(id, "panel")), pop.sub = -1;
        else close(), open = false;
    }
    if (b.Click(b.Id("block"), all)) {
        if (open) close();
        else pop.over = pop.last = pop.sub = -1, pop.closed = 9;
        open = !open;
    }
    if (!open) return;
    if (stage.IsOpen(id) && leaving) return;                                             // the window may already have its new size
    pop.low = c.P(0, layout::windowH).y;
    const ImVec2 corner = stage.Local(b.P(0, 0));
    const float part = c.z / stage.z, gap = 9.1f + 2.2f * part;                               // the popover itself keeps its size in both scales
    Popup& p = stage.Open(id, {corner.x - 1.05f - 1.25f * part, corner.y - gap - popover.y, popover.x, popover.y}, [s = &state](Canvas& k, Popup& me) { DrawPopover(k.Glide(true, false), me, *s); });
    p.keep = true, p.in = p.out = 0;
}
} // namespace reztools
