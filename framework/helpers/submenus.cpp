#include "../headers/submenus.hpp"
#include "../headers/host.hpp"
#include "../settings/panels.hpp"
#include "../headers/market.hpp"
#include "../headers/controls.hpp"
#include "../headers/icons.hpp"

namespace reztools {
namespace {
constexpr float half = 13.9f;                                       // of the height of a line
struct Saved { std::string name; State state; std::any rows; };
struct Message { std::string text; bool mine; };
std::vector<Saved> saved;
std::vector<Message> chat;
std::string typed;
float answer = 0;                                                   // seconds until the chat answers
int shared = 0, page = 0, question = -1;                            // of the Help Center: 0 the list, 1 FAQ, 2 chat, 3 report
bool typing = false;                                                // a share code
double checked = -9, cleared = -9, asked = -9, reset = -9, loaded = -9, sent = -9;     // when it was clicked, seconds in the menu

const char* Checking(const State& s, const char* rest) {
    const double t = s.user.since - checked;
    return t < 0 || t > 3.6 ? rest : t < 1.2 ? "Checking..." : "Up to date";
}
bool Within(const State& s, double since, double seconds) { return s.user.since >= since && s.user.since - since < seconds; }

void Divider(const Canvas& c, float y, float w) { c.Fill({5, y - .5f, w - 8.5f, 1}, paper::line); }
void Label(const Canvas& c, float y, const Shape& shape, std::string_view text, ImU32 color = paper::text) {
    Icon(c, 13.4f, y, shape, paper::icon, 12);
    c.Text(26.7f, y - .45f, text, color, pItem);
}
bool Line(const Canvas& c, const char* id, float y, float w, const Shape& shape, std::string_view text) {
    const Box hit{3, y - half + .5f, w - 6, 2 * half - 1};
    Label(c.Fade(c.Hot(hit) ? paper::shade : 1), y, shape, text);
    return c.Click(c.Id(id), hit);
}
// a switch as in the rows of the menu, only smaller and with a track that is hardly seen
void MiniSwitch(const Canvas& c, const char* name, float right, float y, bool& on) {
    constexpr float w = 24.9f, h = 13.6f, end = 6.4f, margin = 4;
    const ImGuiID id = c.Id(name);
    const Box track{right - w, y - h / 2, w, h}, all = track.Grow(margin);
    Point(c, track.Grow(4));
    if (c.Click(id, track.Grow(4))) on = !on;
    const float at = lerp(track.x + end, track.Right() - end, c.Bounce(sub(id, 1), on ? 1.f : 0.f, motion::stiff, motion::damp));
    Quad q = c.Make(all, 0, c.ctx->gpu ? c.ctx->gpu->Shader("switch") : -1);
    const float lit = on ? 1.f : 0.f;                               // the light is switched, only the ring takes its time
    q.Set(0, hex(0x18171A)).Set(1, mix(hex(0x38383C), accent.ring, c.Go(sub(id, 2), lit, motion::ring))).Set(2, accent.ring).Set(3, (at - all.x) * c.z, (y - all.y) * c.z, lit, c.z);
    c.Effect(q.Set(4, 5.6f * c.z, 2.5f * c.z, .18f, .09f).Set(5, 2.6f * c.z, .35f, margin * c.z, h / 2 * c.z));
}
// a row of words with a plate under the chosen one; `first`: middle of the first word
bool Parts(const Canvas& c, const char* name, float first, float step, float y, ImVec2 plate, std::initializer_list<const char*> words, int& choice) {
    const ImGuiID id = c.Id(name);
    const int before = choice;
    int i = 0;
    for (; i < int(words.size()); i++) if (c.Click(sub(id, i), Box::Around(ImVec2(first + step * float(i), y), step, 23))) choice = i;
    c.Fill({first - step / 2 - 1.4f, y - 11.5f, step * float(words.size()) + 2.8f, 23}, paper::track, 5);
    c.Fill(Box::Around({c.Bounce(id, first + step * float(choice), motion::stiff, motion::damp), y}, plate.x, plate.y), paper::pill, 4);
    i = 0;
    for (const char* w : words) c.Text(first + step * float(i), y - .15f, w, i == choice ? white : paper::off, i == choice ? pPartOn : pPart, .5f), i++;
    return choice != before;
}

// what a config holds; the look of the menu and the user stay as they are
void Take(State& to, const State& from) {
    to.esp = from.esp, to.world = from.world, to.layers = from.layers, to.particles = from.particles;
    to.weaponOn = from.weaponOn, to.worn = from.worn, to.dressed = from.dressed;
}
void Save(const State& s, std::string name) { saved.push_back({std::move(name), s, s.keep ? s.keep() : std::any{}}); }

void DrawSettings(const Canvas& c, State& s) {
    const float w = SizeOf(MenuSettings).x;
    Label(c, 15.5f, icon::slidersSub, "Menu scale");
    if (Parts(c, "scale", 27.2f, 42.67f, 40.8f, {37, 18}, {"90%", "100%", "110%", "125%"}, s.scale)) leaving = 2;      // the menu jumps to its new size, then the popover goes
    for (float y : {55.4f, 83.f, 111.f, 138.8f, 166.1f, 194.1f}) Divider(c, y, w);
    Label(c, 69.1f, icon::sparkle2, "Menu sounds");
    MiniSwitch(c, "sounds", 172.3f, 69.1f, s.user.sounds);
    if (Line(c, "check", 96.9f, w, icon::clock, Checking(s, "Check for updates"))) checked = s.user.since;
    if (Line(c, "account", 124.5f, w, icon::userEdit, "Switch account")) s.user.signedIn = !s.user.signedIn, s.user.name = s.user.signedIn ? "Oni" : "Guest";
    if (Line(c, "login", 152.3f, w, icon::diamondDot, Within(s, cleared, 1.6) ? "Login cleared" : "Clear saved login")) cleared = s.user.since, s.user.signedIn = false, s.user.name = "Guest";
    const bool sure = Within(s, asked, 3);
    if (Line(c, "exit", 180, w, icon::restartArrow, sure ? "Click again to exit" : "Exit game")) {
        if (sure) s.quit = true;
        asked = s.user.since;
    }
    if (Line(c, "restart", 207.8f, w, icon::configsSub, "Restart overlay")) s.restarts++, s.user.since = 0, checked = cleared = asked = reset = loaded = sent = -9, leaving = 1;
}

bool DrawThemes(const Canvas& c, State& s) {
    struct Look { const char* name; ImU32 color; };
    static constexpr Look looks[]{{"Dark", hex(0x19181B)}, {"Light", hex(0xE8E7EA)}, {"Blue Neon", hex(0x1599C1)}, {"Red Carbon", hex(0x6E231A)}, {"Purple Matrix", hex(0x5D28C8)}};
    bool clicked = false;
    for (int i = 0; i < 5; i++) {
        const float y = 14.9f + 24.68f * float(i);
        const Box hit{3, y - 12, SizeOf(Themes).x - 6, 24};
        const Canvas l = c.Fade(c.Hot(hit) ? paper::shade : 1);
        l.Disc(14.7f, y, 7.1f, looks[i].color);
        if (s.theme == i || !i) l.Ring(14.7f, y, 6.3f, s.theme == i ? accent.ring : hex(0x252427), 1.6f);
        l.Text(30.35f, y - .35f, looks[i].name, paper::text, pLook);
        if (c.Click(c.Id("theme", i), hit)) s.theme = i, clicked = true;
    }
    return clicked;
}

void DrawUpdates(const Canvas& c, State& s) {
    const float w = SizeOf(Updates).x;
    for (float y : {27.9f, 55.7f}) Divider(c, y, w - 2);
    bool now = Line(c, "check", 13.9f, w, icon::clock, "Check for updates");
    const Box button{140, 2, 66, 24};
    c.Fade(c.Hot(button) ? paper::shade : 1).Text(201.7f, 13.3f, Checking(s, "Check now"), paper::text, pItemBold, 1);
    now |= c.Click(c.Id("now"), button);
    if (now) checked = s.user.since;
    Label(c, 41.6f, icon::cubeSub, "Auto check for updates");
    MiniSwitch(c, "auto", 206.8f, 41.6f, s.user.autoUpdate);
    Label(c, 69.5f, icon::sparkle2, "Update channel");
    Parts(c, "channel", 39.9f, 68.55f, 94.6f, {64, 18.5f}, {"Beta", "Stable", "Dev"}, s.user.channel);
}

void DrawConfigs(const Canvas& c, State& s) {
    const float w = SizeOf(Configs).x;
    float y = 13.7f;
    const auto next = [&] { Divider(c, y + 13.9f, w), y += 27.75f; };
    if (saved.empty()) Label(c, y, icon::configsSub, "No saved configs yet", paper::muted), next();
    int drop = -1;
    for (int i = 0; i < int(saved.size()); i++) {
        const Canvas l = c.In(i);
        const Box cross = Box::Around({w - 15, y}, 18, 18);
        if (l.Click(l.Id("drop"), cross)) drop = i;
        l.Symbol(cross.Center().x, y, icon::plus, l.Hot(cross) ? paper::text : paper::muted, 10, 1, 45);
        if (Line(l, "load", y, w - 24, icon::configsSub, saved[size_t(i)].name)) {
            Take(s, saved[size_t(i)].state);
            if (s.restore && saved[size_t(i)].rows.has_value()) s.restore(saved[size_t(i)].rows);
            loaded = s.user.since, question = i;
        }
        if (Within(s, loaded, 1.4) && question == i) c.Text(w - 28, y, "Loaded", paper::muted, pNote, 1);
        next();
    }
    if (Line(c, "save", y, w, icon::starSub, "Save current config")) Save(s, Format("Config %d", ++shared));
    next();
    if (Line(c, "import", y, w, icon::mailBadge, "Import from file")) {      // no file is read: the entry is a sample
        State other;
        other.theme = s.theme, other.esp.boxType = 2, other.world.time = 2, other.layers.pattern = 3;
        saved.push_back({"Sample import", other, {}});
    }
    next();
    if (!typing) {
        if (Line(c, "code", y, w, icon::chatMinus, "Paste share code")) typing = true, typed.clear(), c.Set(c.Id("focus"), 1);
    } else {
        Icon(c, 13.4f, y, icon::chatMinus, paper::icon, 12);
        if (c.Get(c.Id("focus")) > 0) ImGui::SetKeyboardFocusHere(), c.Set(c.Id("focus"), 0);
        c.Field(c.Id("code field"), {26.7f, y - 10, w - 38, 20}, typed, "Code, then Enter", paper::text, paper::muted, pItem, 0, 24);
        if (ImGui::IsItemDeactivated()) {
            if (!typed.empty() && !ImGui::IsKeyPressed(ImGuiKey_Escape, false)) Save(s, "Shared " + typed);
            typing = false;
        }
    }
    if (drop >= 0) saved.erase(saved.begin() + drop);
}

void Back(const Canvas& c, const char* title) {
    const Box hit{4, 4, SizeOf(HelpCenter).x - 8, 22};
    const Canvas l = c.Fade(c.Hot(hit) ? paper::shade : 1);
    Icon(l, 13.4f, 15.7f, icon::arrowLeft, paper::icon, 12);
    l.Text(26.7f, 15.7f, title, paper::text, pItem);
    Divider(c, 29.5f, SizeOf(HelpCenter).x);
    if (c.Click(c.Id("back"), hit)) page = 0, question = -1;
}

void DrawHelp(const Canvas& c, State& s) {
    const auto [w, h] = SizeOf(HelpCenter);
    const Box view{0, 30, w, h - 31};
    if (page == 1) {
        static constexpr const char* faq[][2]{{"How do I move the menu?", "Drag it at a free place in its upper part."}, {"How do I turn the model?", "Drag it in the preview. The wheel changes the distance."},
                                              {"How do I set a number?", "Drag the slider, or click the number and type."}, {"Where are my configs?", "In the list behind Configs until the menu ends."}};
        Back(c, "FAQ");
        const Clip k(c, view);
        const float from = c.Scroll(c.Id("faq"), view, c.Get(c.Id("faq height")), 40);
        float y = view.y + 13 - from;
        for (int i = 0; i < 4; i++) {
            const Box hit{4, y - 11, w - 8, 22};
            k.Fade(k.Hot(hit) ? paper::shade : 1).Text(10, y, k.Fit(faq[i][0], w - 20, pItem), paper::text, pItem);
            if (k.Click(k.Id("question", i), hit)) question = question == i ? -1 : i;
            y += 14;
            if (question == i) for (const auto& line : k.Wrap(faq[i][1], w - 22, pNote)) k.Text(10, y, line, paper::muted, pNote), y += 13;
            y += 10;
        }
        c.Set(c.Id("faq height"), y + from - view.y - 10);
        return;
    }
    if (page == 2 || page == 3) {
        const bool talk = page == 2;
        Back(c, talk ? "Support Chat" : "Report Bug");
        const Box field{8, h - 30, w - 16, 22};
        if (talk) {
            if (chat.empty()) chat.push_back({"Hello! How can we help?", false});
            if (answer > 0 && (answer -= c.ctx->dt) <= 0) chat.push_back({"This chat stays on your PC. Messages are never sent.", false});
            const Clip k(c, {0, 31, w, h - 64});
            float y = field.y - 13;
            for (size_t i = chat.size(); i-- > 0 && y > 20;) {
                const auto text = k.Wrap(chat[i].text, w - 44, pNote);
                for (size_t n = text.size(); n-- > 0; y -= 12.5f) k.Text(chat[i].mine ? w - 10 : 10, y, text[n], chat[i].mine ? paper::text : paper::note, pNote, chat[i].mine ? 1.f : 0.f);
                y -= 5;
            }
        } else {
            const bool done = Within(s, sent, 4);
            float y = 46;
            for (const auto& line : c.Wrap(done ? "Thank you. Your feedback stayed on this device." : "What went wrong? One sentence is enough.", w - 20, pNote)) c.Text(10, y, line, paper::note, pNote), y += 13;
        }
        c.Fill(field, paper::pill, 5);
        if (c.Get(c.Id("focus")) > 0) ImGui::SetKeyboardFocusHere(), c.Set(c.Id("focus"), 0);
        c.Field(c.Id("message"), {field.x + 7, field.y, field.w - 14, field.h}, typed, talk ? "Message, then Enter" : "Report, then Enter", paper::text, paper::muted, pNote, 0, 90);
        if (ImGui::IsItemDeactivated() && !typed.empty() && !ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
            if (talk) chat.push_back({typed, true}), answer = .9f, c.Set(c.Id("focus"), 1);
            else sent = s.user.since;
            typed.clear();
        }
        return;
    }
    for (float y : {29.5f, 57.3f, 84.9f, 112.8f, 140.9f}) Divider(c, y, w);
    int to = 0;
    if (Line(c, "faq", 15.7f, w, icon::questionCircle, "FAQ")) to = 1;
    if (Line(c, "chat", 43.05f, w, icon::chatMinus, "Support Chat")) to = 2;
    if (Line(c, "bug", 71.3f, w, icon::sparkle2, "Report Bug")) to = 3;
    if (to) page = to, typed.clear(), question = -1, c.Set(c.Id("focus"), 1);
    const bool sure = Within(s, reset, 3);
    if (Line(c, "reset", 98.8f, w, icon::restartArrow, sure ? "Click again to reset" : "Reset all settings")) {
        if (sure) Take(s, State{}), s.theme = State{}.theme, s.resets++, reset = -9;
        else reset = s.user.since;
    }
    if (Line(c, "default", 126.6f, w, icon::configsSub, Within(s, loaded, 1.6) ? "Default loaded" : "Load default config")) Take(s, State{}), s.resets++, loaded = s.user.since;
    Icon(c, 13.4f, 157.3f, icon::mailBadge, paper::icon, 12);
    c.Text(26.55f, 151.8f, "Contact support", paper::muted, pNote, 0, 9.25f);
    c.Text(26.55f, 163.2f, "support@example.com", paper::muted, pNote, 0, 9.25f);
}
} // namespace

ImVec2 SizeOf(SubMenu which) {
    switch (which) {
    case MenuSettings: return {180.2f, 223.5f};
    case Themes: return {121.9f, 129.7f};
    case Updates: return {217, 110.7f};
    case Configs: return {206, 112.5f + 27.75f * float(std::max<int>(0, int(saved.size()) - 1))};
    case Marketplace: return marketSize;
    default: return {157, 176.3f};
    }
}
void Reopened() { page = 0, question = -1, typing = false, typed.clear(); }
void Behind(const Canvas& c) { if (c.ctx->gpu) c.ctx->gpu->Snapshot(c.dl, 12 * c.z); }
void Sheet(const Canvas& c, Box b, float r) {
    if (!c.ctx->gpu) return c.Fill(b, paper::tint, r);
    Quad q = c.Make(b, r, c.ctx->gpu->Shader("sheet"));
    c.Effect(q.Set(0, paper::tint).Set(1, .97f));
}
bool DrawSubMenu(const Canvas& c, SubMenu which, State& state) {
    switch (which) {
    case MenuSettings: DrawSettings(c, state); break;
    case Themes: return DrawThemes(c, state);
    case Updates: DrawUpdates(c, state); break;
    case Configs: DrawConfigs(c, state); break;
    case Marketplace: Market(c, state); break;
    default: DrawHelp(c.At(-.15f, -.2f), state);
    }
    return false;
}
} // namespace reztools
