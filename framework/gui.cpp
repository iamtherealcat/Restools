#include "headers/menu.hpp"
#include "settings/layout.hpp"
#include "settings/motion.hpp"
#include "headers/panels.hpp"
#include "headers/profile.hpp"
#include "headers/skins.hpp"
#include "headers/weapon.hpp"
#include "headers/icons.hpp"
#include "headers/rows.hpp"

namespace reztools {
using namespace layout;
namespace {
// the values of all rows in a fixed order, for a config that is kept and loaded again
void Each(std::vector<Row>& rows, const std::function<void(Row&)>& f) {
    for (Row& r : rows) f(r), Each(r.more, f);
}
void Each(std::vector<Page>& pages, const std::function<void(Row&)>& f) {
    for (Page& p : pages) for (auto* cards : {&p.left, &p.right}) for (Card& card : *cards) Each(card, f);
}
} // namespace

float Menu::Scale() const {
    static constexpr float sizes[]{.9f, 1, 1.1f, 1.25f};
    return sizes[std::clamp(state.scale, 0, 3)] / unitScale;
}

void Menu::Command(const std::vector<std::string>& w) {
    if (w.empty()) return;
    const auto number = [&](size_t i) { return i < w.size() ? float(std::atof(w[i].c_str())) : 0.f; };
    if (w[0] == "panel") PanelCommand(w, state);
    else if (w[0] == "preview") preview.Command(w);
    else if (w[0] == "window") window.x = number(1), window.y = number(2);              // its upper left corner on the stage
    else if (w[0] == "scroll" && w.size() > 2) scroll[w[1] == "left" ? 0 : w[1] == "right" ? 1 : 2] = number(2);
    else if (w[0] == "page") state.page = std::clamp(int(number(1)), 0, int(Misc));
    else if (w[0] == "mode") state.mode = Mode(std::clamp(int(number(1)), 0, 2));
    else if (w[0] == "theme") state.theme = std::clamp(int(number(1)), 0, 4);
    else if (w[0] == "scale") state.scale = std::clamp(int(number(1)), 0, 3);
}

// what changed since the last frame, wherever it was changed
void Menu::Follow(float dt) {
    if (built != state.resets) {
        pages = Pages(state), built = state.resets;
        state.keep = [this] {
            std::vector<Values> all;
            Each(pages, [&](Row& r) { all.push_back(*r.own); });
            return std::any(all);
        };
        state.restore = [this](const std::any& kept) {
            const auto* all = std::any_cast<std::vector<Values>>(&kept);
            size_t i = 0;
            if (all) Each(pages, [&](Row& r) { if (i < all->size()) *r.own = (*all)[i++]; });
        };
    }
    state.user.active = Active(state, pages);
    View v{state.page, state.skins && state.page == EspPage && state.mode == Mode::Weapon, state.mode};
    if (v.page != EspPage) v.mode = now.mode;
    if (state.page != EspPage || state.mode != Mode::Weapon) state.skins = false;
    if (v == now) since += dt;
    else {
        change = state.loading >= 0 ? Cross : v.skins ? Under : Cut;
        before = now, now = v, since = change == Cross ? motion::begun : motion::head;
    }
    if (restarts != state.restarts) restarts = state.restarts, opened = -motion::closed;
    else opened += dt;
}

// the middle of the stage at first; then where it is dragged to
void Menu::Place(const Canvas& stage) {
    const float w = stage.ctx->size.x / stage.z, h = stage.ctx->size.y / stage.z;
    if (!placed) {
        if (w < windowW + 40 || h < windowH + 40) state.scale = 1;
        window.w = windowW * Scale(), window.h = windowH * Scale();
        window.x = std::round((w - window.w) / 2), window.y = std::round((h - window.h) / 2);
        placed = true, opened = 0;
    }
    window.x = std::clamp(window.x, 120 - window.w, w - 120), window.y = std::clamp(window.y, 0.f, std::max(0.f, h - 60));
}

// it opens as its small windows do, only around its middle; before that it is gone for a moment
LayerStyle Menu::Opening() const {
    const float gone = unit((opened + motion::closed) / motion::smallOut), decay = motion::damp / 2, w = std::sqrt(motion::stiff - decay * decay), a = std::max(0.f, opened);
    const float swing = std::exp(-decay * a) * (std::cos(w * a) + decay / w * std::sin(w * a));
    return {.box = Box{0, 0, windowW, windowH}.Grow(40), .opacity = opened < 0 ? 1 - motion::smallFade(gone) : unit(opened / motion::smallIn),
            .scale = opened < 0 ? 1 : lerp(1, motion::smallFrom, swing), .pivot = {windowW / 2, windowH / 2}};
}

void Menu::Ground(const Canvas& c) {
    const Box all{0, 0, windowW, windowH};
    c.Shadow(all, windowRound, 7, rgb(0, 0, 0, 71), {0, 4.5f});
    c.Frame(all.Grow(1), rgb(0, 0, 0, 102), windowRound + 1);
    c.Fill(all, tone::window, windowRound);
    c.Frame(all, hex(0x555558), windowRound, .6f);
}

void Menu::SearchField(const Canvas& c) {
    const Box field{sideX, searchY - navH / 2, sideW, navH};
    const ImGuiIO& io = ImGui::GetIO();
    const bool key = (io.KeyCtrl || io.KeySuper) && ImGui::IsKeyPressed(ImGuiKey_K, false);
    if (key) c.ctx->CloseAll();
    c.Fill(field, tone::card, navRound);
    Icon(c, 29.75f, searchY + .85f, icon::search, tone::icon, 15);
    const Box cross = Box::Around({field.Right() - 17, searchY}, 24, 24);
    const bool clear = !search.empty() && c.Click(c.Id("clear"), cross);
    if (clear || (!searching && c.ctx->popups.empty() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))) search.clear();
    if (key || clear || c.Click(c.Id("search"), field)) searching = true, ImGui::SetKeyboardFocusHere();
    if (searching || !search.empty()) {
        c.Field(c.Id("words"), {navText - .5f, field.y, field.Right() - navText - 30, field.h}, search, "Search", tone::text, tone::hint, fSearch, ImGuiInputTextFlags_EscapeClearsAll, 24);
        if (ImGui::IsItemDeactivated()) searching = false;
        if (!search.empty()) c.Glide(true, true).Symbol(cross.Center().x, searchY, icon::plus, c.Hot(cross) ? tone::text : tone::rest, 13, 1, 45);
        return;
    }
    c.Text(navText - .5f, searchY - .5f, "Search", tone::hint, fSearch);
    Icon(c, 118.35f, searchY - .25f, icon::command, hex(0x515255), 12.5f);
    c.Text(125.3f, searchY - .5f, "K", tone::hint, fSearch);
}

void Menu::Sidebar(const Canvas& c) {
    // the logo keeps its own red in every theme: one picture with other colours at its upper and lower corners
    const int first = c.dl->VtxBuffer.Size;
    Icon(c, 48.28f, 41.66f, icon::logoReztools, white, 43.4f);
    for (int i = first; i < c.dl->VtxBuffer.Size; i++) {
        ImDrawVert& v = c.dl->VtxBuffer[i];
        const float t = (v.pos.y - c.P(0, 24.2f).y) / (34.95f * c.z);
        v.col = c.C(mix(hex(0x571620), hex(0xFE3957), unit(t)));
    }
    c.Text(88.25f, 35.3f, "Reztools", tone::text, fTitle);
    c.Text(88, 54.26f, "Workspace", hex(0x565658), fWorkspace);
    SearchField(c);
    for (int i = 0; i < int(pages.size()); i++) {
        const float y = navY[i];
        const Box plate{sideX, y - navH / 2, sideW, navH};
        const bool on = i == now.page && search.empty();
        if (on || c.Hot(plate)) c.Fill(plate, on ? tone::card : tone::over, navRound);
        Icon(c, navIcon + navShift[i].x, y + navShift[i].y, *pages[size_t(i)].icon, on ? tone::text : tone::icon, 15);
        c.Text(navText + (on ? -.3f : .3f), y - .6f, pages[size_t(i)].name, on ? tone::text : tone::rest, on ? fNavOn : fNav);
        if (c.Click(c.Id("page", i), plate)) state.page = i, search.clear();
    }
    for (float y : {faintLine, line}) Rule(c, 10.55f, y, 258, hex(0x17181B), 1.2f);
}

void Menu::Beside(const Canvas& c, const View& v) {
    const Column column{ImHashStr("beside", 0, ImGuiID(v.mode)), {sideColumn, viewTop, sideColumnW, scrollH}, {weaponBar, viewTop + .3f, 7.2f, viewH}, true};
    if (v.skins) {
        bool back = false;
        SkinChanger(c.In("skins"), {sideColumn, viewTop, sideColumnW, viewH}, state, back);
        if (back) state.skins = false;
    } else if (v.mode == Mode::Weapon) {
        const float offset = Scrolled(c, column, weaponH, scroll[2]);
        DrawBar(c, column, weaponH);
        const Clip k(c, column.view);
        weaponH = WeaponColumn(k.At(sideColumn, cardsTop - offset).In("weapon"), weaponW, state, state.skins);
    } else DrawCards(c, column, v.mode == Mode::Player ? pages[EspPage].left : pages[EspPage].right);
}

void Menu::Content(const Canvas& c, const View& v) {
    if (v.page == EspPage) Beside(c, v), preview.Draw(c.In("preview"), layout::preview, state);     // it shows a click beside it in the same picture
    else DrawSettings(c, pages[size_t(v.page)], scroll);
}

void Menu::Draw(const Canvas& stage, bool played) {
    const float dt = stage.ctx->dt;
    Follow(dt);
    if (!played) Place(stage);
    window.w = windowW * Scale(), window.h = windowH * Scale();
    const Canvas c = stage.At(window.x, window.y).Scaled(Scale()).Glide(true, false).Dead(opened < 0);
    shell = {c.Pixels({0, 0, windowW, windowH}), c.z};
    noteH = NoteHeight(c.z);
    MoveAccent(c, state.theme);
    const bool moving = opened < motion::opening;
    if (moving) c.Begin();

    // while two pages change into each other the window itself lets some light through
    const float t = change == Cross ? motion::enter.curve(unit(since / motion::enter.seconds)) : 1;
    const bool crossing = t < 1;
    if (crossing) c.Begin();
    Ground(c);
    Sidebar(c);
    if (!crossing) ProfileBlock(stage, c.In("profile"), userBlock, state);
    if (crossing) {
        c.End({.box = Box{0, 0, windowW, windowH}.Grow(40), .opacity = 1 - motion::shine * t * (1 - t)});
        ProfileBlock(stage, c.In("profile").Fade(1 - motion::shine * t * (1 - t)), userBlock, state);
        const float old = 1 - motion::leave.curve(unit(since / motion::leave.seconds));
        const Box all{0, 0, windowW, windowH};
        if (old > 0) {
            c.Begin();
            Content(c.Dead(), before);
            c.End({.box = all, .opacity = old});
        }
        c.Begin();
        Content(c, now);
        c.End({.box = all, .opacity = t});
    } else if (!search.empty()) DrawResults(c, pages, search);
    else {
        if (change == Under && since < motion::skins.seconds) {
            const Box column{sideColumn, viewTop, windowW - sideColumn, viewH};
            c.Begin();
            Beside(c.Dead(), before);
            c.End({.box = column, .opacity = 1 - motion::skins.curve(since / motion::skins.seconds)});
        }
        Content(c, now);
    }
    for (auto& s : scroll) s.reset();
    if (moving) c.End(Opening());

    // what is left of its upper part moves the window
    if (!played && c.Drag(c.Id("window"), {0, 0, windowW, handleH})) {
        const ImVec2 m = c.Mouse(), grip = c.ctx->grab;
        window.x += (m.x - grip.x) * Scale(), window.y += (m.y - grip.y) * Scale();
    }
}
} // namespace reztools
