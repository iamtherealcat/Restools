#include "../headers/canvas.hpp"
#include <cstdarg>

namespace rez {
std::string Format(const char* format, ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    const int n = std::vsnprintf(text, sizeof text, format, args);
    va_end(args);
    return {text, size_t(std::clamp(n, 0, int(sizeof text) - 1))};
}

// ---------------------------------------------------------------- frame and popups
void Context::Begin(float step) {
    dt = step;
    clock += step;
    frame++;
    auto& io = ImGui::GetIO();
    // when the window loses the pointer in the middle of a drag, what is dragged stays where it is
    if (ImGui::IsMousePosValid(&io.MousePos)) seen = io.MousePos;
    else if (io.MouseDown[0] || io.MouseReleased[0]) io.MousePos = seen;
    size = io.DisplaySize;
    if (!scripted) pointer = io.MousePos;
    swallow = taken = false;
    dropped = 0;
    wheel = io.MouseWheel;
    claim = claimed, claimer = claiming, claimed = {}, claiming = 0;
    if (active && !io.MouseDown[0]) dropped = active, active = 0;
    if (!io.MouseDown[0] && !io.MouseReleased[0]) pressed = 0;
    if (full) Forget();
    // a click outside closes the popups that do not hold the pointer, from the top down
    if (io.MouseClicked[0] || io.MouseClicked[1])
        for (size_t i = popups.size(); i-- > 0;) {
            auto& p = popups[i];
            if (!p.open) continue;
            if (p.Pixels().Has(io.MousePos) || p.keep) break;
            p.open = false;
            swallow |= p.swallow;
        }
}
Popup* Context::Find(ImGuiID id) {
    for (auto& p : popups) if (p.id == id) return &p;
    return nullptr;
}
void Context::Close(ImGuiID id) { if (auto* p = Find(id)) p->open = false; }
void Context::CloseAll() { for (auto& p : popups) p.open = false; }

Popup& Canvas::Open(ImGuiID id, Box b, std::function<void(Canvas&, Popup&)> draw, float over) const {
    Popup* p = ctx->Find(id);
    if (!p) {
        ctx->popups.emplace_back();
        p = &ctx->popups.back();
        p->id = id;
    } else if (!p->open) p->age = 0;
    p->open = true;
    p->pos = P(b.x, b.y), p->size = {b.w, b.h}, p->z = z;
    p->draw = std::move(draw);
    constexpr float margin = 8;
    const float tall = b.h * z, wide = b.w * z, low = ctx->size.y - margin;
    p->foot = 0;
    if (p->pos.y + tall > low) {
        const float above = p->pos.y - over * z;
        if (over > 0 && above - tall >= margin) p->foot = above, p->pos.y = above - tall;
        else p->pos.y = std::max(margin, low - tall);
    }
    p->pos.x = std::max(margin, std::min(p->pos.x, ctx->size.x - margin - wide));
    return *p;
}

void DrawPopups(Context& ctx, ImDrawList* dl) {
    for (size_t i = 0; i < ctx.popups.size(); i++) {
        auto& p = ctx.popups[i];
        p.age += ctx.dt;
        p.t = p.open ? (p.in > 0 ? std::min(1.f, p.t + ctx.dt / p.in) : 1) : (p.out > 0 ? std::max(0.f, p.t - ctx.dt / p.out) : 0);
        if (!p.draw || p.t <= 0) continue;
        Canvas c;
        c.ctx = &ctx, c.dl = dl, c.pos = p.pos, c.z = p.z, c.depth = int(i) + 1, c.live = p.open, c.seed = p.id;
        const auto draw = p.draw;       // the popup may replace itself
        draw(c, p);
    }
    // Escape closes the popup on top, unless a control has used the key or a text field is being edited
    if (!ctx.taken && !ImGui::GetIO().WantTextInput && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        for (size_t i = ctx.popups.size(); i-- > 0;) if (ctx.popups[i].open && !ctx.popups[i].keep) { ctx.popups[i].open = false; break; }
    std::erase_if(ctx.popups, [](const Popup& p) { return !p.open && p.t <= 0; });
}

// ---------------------------------------------------------------- input
bool Canvas::Over(Box b) const {
    const ImVec2 m = ImGui::GetIO().MousePos;
    if (!live || !ImGui::IsMousePosValid(&m) || !Pixels(b).Has(m)) return false;
    if (m.x < clip.x || m.y < clip.y || m.x >= clip.z || m.y >= clip.w) return false;
    for (size_t i = size_t(depth); i < ctx->popups.size(); i++) {
        const auto& p = ctx->popups[i];
        if (p.open && (p.modal || p.Pixels().Has(m))) return false;
    }
    return true;
}
bool Canvas::Hot(Box b) const { return !ctx->active && Over(b); }
bool Canvas::Press(Box b, int button) const {
    if (ctx->swallow || ctx->taken || !ImGui::IsMouseClicked(button) || !Hot(b)) return false;
    return ctx->taken = true;
}
bool Canvas::Click(ImGuiID id, Box b) const {
    if (Press(b)) ctx->pressed = id;
    if (ctx->pressed != id || !ImGui::IsMouseReleased(0)) return false;
    ctx->pressed = 0;
    return Over(b);
}
bool Canvas::Drag(ImGuiID id, Box b) const {
    if (Press(b)) ctx->active = id, ctx->grab = Mouse();
    return ctx->active == id;
}
float Canvas::Scroll(ImGuiID id, Box view, float content, float step) const {
    constexpr float momentum = .21f, back = 9, stop = .035f;        // seconds until the speed fell to 1 / e; 1 / s; seconds beyond an end
    const float most = std::max(0.f, content - view.h), dt = ctx->dt;
    float at = Get(id), speed = Get(sub(id, 1));
    if (ctx->wheel != 0 && most > 0 && Hot(view) && (ctx->claimer == id || !ctx->claim.Has(ImGui::GetIO().MousePos))) {
        speed -= ctx->wheel * step / momentum;
        ctx->wheel = 0;
        if (!depth) ctx->CloseAll();                 // what hangs on a row would stay behind
    }
    const float end = std::clamp(at, 0.f, most);
    const bool beyond = at != end;
    if (beyond) at = end + (at - end) * std::exp(-back * dt);
    const float slow = std::exp(-dt / (beyond ? stop : momentum));
    at += speed * (beyond ? stop : momentum) * (1 - slow);
    speed *= slow;
    if (std::abs(speed) < 3) speed = 0;
    if (beyond && speed == 0 && std::abs(at - end) < .1f) at = end;
    Set(id, at), Set(sub(id, 1), speed);
    return at;
}

// ---------------------------------------------------------------- motion
float Canvas::Ease(ImGuiID id, float goal, float rate) const {
    float* v = ctx->store.GetFloatRef(id, goal);
    return *v = approach(*v, goal, rate, ctx->dt);
}
float Canvas::Go(ImGuiID id, float goal, const Way& way) const {
    const auto [it, fresh] = ctx->moves.try_emplace(id);
    auto& m = it->second;
    if (fresh) m = {goal, goal, goal, 1};
    if (goal != m.goal) {
        m = {m.now, goal, m.now, 0};
        if (way.seconds > 0) return m.now;      // this frame still shows the old value
    }
    if (m.t < 1) {
        m.t = way.seconds > 0 ? std::min(1.f, m.t + ctx->dt / way.seconds) : 1;
        m.now = m.t < 1 ? lerp(m.from, m.goal, way.curve(m.t)) : m.goal;
    }
    return m.now;
}
float Canvas::Bounce(ImGuiID id, float goal, float stiffness, float damping) const {
    auto [it, fresh] = ctx->springs.try_emplace(id);
    if (fresh) it->second.x = it->second.last = goal;
    it->second.Step(goal, stiffness, damping, ctx->dt);
    return it->second.x;
}
float Canvas::Tween(ImGuiID id, bool on, float in, float out) const {
    if (out <= 0) out = in;
    float* v = ctx->store.GetFloatRef(id, on ? 1.f : 0.f);
    return *v = unit(*v + (on ? ctx->dt / std::max(in, 1e-4f) : -ctx->dt / std::max(out, 1e-4f)));
}

// ---------------------------------------------------------------- shapes
// the outline of a box with smooth corners: superellipses that reach up to 1.33 times the radius; without that room they are circles
static void Smooth(ImDrawList* dl, ImVec2 a, ImVec2 e, float r, ImDrawFlags corners = 0) {
    static constexpr ImDrawFlags flags[]{ImDrawFlags_RoundCornersTopLeft, ImDrawFlags_RoundCornersTopRight, ImDrawFlags_RoundCornersBottomRight, ImDrawFlags_RoundCornersBottomLeft};
    const float half = std::min(e.x - a.x, e.y - a.y) / 2, own = std::min(r, half);
    r = std::min(1.33f * own, half);
    const float power = 2 / (2 + 2.515f * (r / std::max(own, 1e-3f) - 1));
    const auto put = [&](ImVec2 p) {        // two points on one place would spoil the soft edge
        const auto& path = dl->_Path;
        if (path.empty() || ImLengthSqr(ImVec2(path.back().x - p.x, path.back().y - p.y)) > 1e-3f) dl->PathLineTo(p);
    };
    const int n = std::clamp(int(r * .9f), 6, 48);
    for (int k = 0; k < 4; k++) {
        const float sx = k == 0 || k == 3 ? -1.f : 1.f, sy = k < 2 ? -1.f : 1.f;
        if (corners && !(corners & flags[k])) { put({sx < 0 ? a.x : e.x, sy < 0 ? a.y : e.y}); continue; }
        const ImVec2 c{sx < 0 ? a.x + r : e.x - r, sy < 0 ? a.y + r : e.y - r};
        for (int i = 0; i <= n; i++) {
            const float t = float(k % 2 ? n - i : i) / float(n) * pi / 2;
            put({c.x + sx * r * std::pow(std::max(std::cos(t), 0.f), power), c.y + sy * r * std::pow(std::sin(t), power)});
        }
    }
    if (dl->_Path.Size > 2 && ImLengthSqr(ImVec2(dl->_Path.back().x - dl->_Path[0].x, dl->_Path.back().y - dl->_Path[0].y)) <= 1e-3f) dl->_Path.pop_back();
}
void Canvas::Fill(Box b, ImU32 color, float r, ImDrawFlags corners) const {
    if (b.w <= 0 || b.h <= 0 || !(C(color) >> 24)) return;
    if (r < 0) return Smooth(dl, P(b.x, b.y), P(b.Right(), b.Bottom()), -r * z, corners), dl->PathFillConvex(C(color));
    dl->AddRectFilled(P(b.x, b.y), P(b.Right(), b.Bottom()), C(color), r * z, corners);
}
void Canvas::Fill4(Box b, ImU32 color, float tl, float tr, float br, float bl) const {
    if (b.w <= 0 || b.h <= 0 || !(C(color) >> 24)) return;
    const ImVec2 a = P(b.x, b.y), e = P(b.Right(), b.Bottom());
    dl->PathArcTo({a.x + tl * z, a.y + tl * z}, tl * z, pi, pi * 1.5f);
    dl->PathArcTo({e.x - tr * z, a.y + tr * z}, tr * z, pi * 1.5f, pi * 2);
    dl->PathArcTo({e.x - br * z, e.y - br * z}, br * z, 0, pi * .5f);
    dl->PathArcTo({a.x + bl * z, e.y - bl * z}, bl * z, pi * .5f, pi);
    dl->PathFillConvex(C(color));
}
void Canvas::Frame(Box b, ImU32 color, float r, float width) const {
    const float h = width / 2;
    if (b.w <= width || b.h <= width || !(C(color) >> 24)) return;
    if (r < 0) return Smooth(dl, P(b.x + h, b.y + h), P(b.Right() - h, b.Bottom() - h), std::max(0.f, -r - h) * z), dl->PathStroke(C(color), ImDrawFlags_Closed, width * z);
    dl->AddRect(P(b.x + h, b.y + h), P(b.Right() - h, b.Bottom() - h), C(color), std::max(0.f, r - h) * z, 0, width * z);
}
void Canvas::Gradient(Box b, ImU32 from, ImU32 to, float r, float dx, float dy, ImDrawFlags corners) const {
    const int first = dl->VtxBuffer.Size;
    Fill(b, white, r, corners);
    const float length = std::max(1e-3f, std::abs(dx) * b.w + std::abs(dy) * b.h);
    const ImVec2 start{dx < 0 ? b.Right() : b.x, dy < 0 ? b.Bottom() : b.y};
    for (int i = first; i < dl->VtxBuffer.Size; i++) {
        auto& v = dl->VtxBuffer[i];
        const ImVec2 p = Local(v.pos);
        const float edge = float(v.col >> 24) / std::max(1.f, 255 * opacity);      // the soft edge of the fill
        v.col = alpha(mix(C(from), C(to), ((p.x - start.x) * dx + (p.y - start.y) * dy) / length), edge);
    }
}
void Canvas::Shadow(Box b, float r, float sigma, ImU32 color, ImVec2 shift) const {
    if (!(C(color) >> 24) || b.w <= 0 || b.h <= 0) return;
    const int shader = ctx->gpu ? ctx->gpu->Shader("kit.shadow") : -1;
    if (shader < 0) {
        dl->AddShadowRect(P(b.x, b.y), P(b.Right(), b.Bottom()), C(color), 2.4f * sigma * z, {shift.x * z, shift.y * z}, ImDrawFlags_ShadowCutOutShapeBackground, std::abs(r) * z);
        return;
    }
    const float far = 3 * sigma + 1;
    const Box all{b.x - far + std::min(0.f, shift.x), b.y - far + std::min(0.f, shift.y), b.w + 2 * far + std::abs(shift.x), b.h + 2 * far + std::abs(shift.y)};
    const ImVec2 at{(b.x - all.x) * z, (b.y - all.y) * z}, size{b.w * z, b.h * z};
    Quad q = Make(all, 0, shader);
    q.Set(0, color).Set(1, at.x + shift.x * z, at.y + shift.y * z, at.x + shift.x * z + size.x, at.y + shift.y * z + size.y);
    q.Set(2, std::min(std::abs(r), std::min(b.w, b.h) / 2) * z, sigma * z, r * z).Set(3, at.x, at.y, at.x + size.x, at.y + size.y);
    Effect(q);
}
void Canvas::Line(float x, float y, float u, float v, ImU32 color, float width) const {
    if (C(color) >> 24) dl->AddLine(P(x, y), P(u, v), C(color), width * z);
}
void Canvas::Disc(float x, float y, float r, ImU32 color) const {
    if (r > 0 && C(color) >> 24) dl->AddCircleFilled(P(x, y), r * z, C(color), r * z > 14 ? 64 : 32);
}
void Canvas::Ring(float x, float y, float r, ImU32 color, float width) const {
    if (r > 0 && C(color) >> 24) dl->AddCircle(P(x, y), r * z, C(color), r * z > 14 ? 72 : 40, width * z);
}
void Canvas::Arc(float x, float y, float r, float from, float to, ImU32 color, float width) const {
    if (r <= 0 || !(C(color) >> 24)) return;
    dl->PathArcTo(P(x, y), r * z, from * pi / 180, to * pi / 180, std::max(6, int(std::abs(to - from) / 6)));
    dl->PathStroke(C(color), 0, width * z);
}
void Canvas::Image(ImTextureID texture, Box b, float r, ImU32 tint, ImVec2 uv0, ImVec2 uv1) const {
    if (texture && b.w > 0 && b.h > 0 && C(tint) >> 24)
        dl->AddImageRounded(texture, P(b.x, b.y), P(b.Right(), b.Bottom()), uv0, uv1, C(tint), std::abs(r) * z);
}

void Canvas::Picture(ImTextureID texture, Box b, float r, ImU32 tint, ImVec2 uv0, ImVec2 uv1) const {
    if (!texture || !ctx->gpu || b.w <= 0 || b.h <= 0) return;
    const ImVec4 c = ImGui::ColorConvertU32ToFloat4(tint);
    Quad q = Make(b, r, ctx->gpu->Shader("kit.picture"));
    q.texture[0] = texture;
    q.Set(0, uv0.x, uv0.y, uv1.x, uv1.y).Set(1, c.x * c.w, c.y * c.w, c.z * c.w, c.w);
    Effect(q);
}

// ---------------------------------------------------------------- text
namespace {
struct Run {                            // one face at one size
    ImFont* font;
    float k, track, middle;             // scale of the baked glyphs, letter spacing, middle of the capitals below the top
    float em = 0, digit = 0;            // pixels of the em; of a digit, 0: as the font has it
    const Kern* kern = nullptr;
};
Run Style(const Context& ctx, int face, float size, float z) {
    if (face < 0 || size_t(face) >= ctx.faces.size() || !ctx.faces[size_t(face)].font) {
        ImFont* f = ImGui::GetFont();
        const float k = (size > 0 ? size : 13) * z / f->FontSize;
        return {f, k, 0, f->FontSize * k / 2};
    }
    const Face& f = ctx.faces[size_t(face)];
    const float em = size > 0 ? size : f.size, k = em * f.em * z / f.font->FontSize;
    const ImFontGlyph* h = f.font->FindGlyph('H');
    return {f.font, k, f.track * em / f.size * z, h ? (h->Y0 + h->Y1) / 2 * k : f.font->FontSize * k / 2, em * z, f.digit * em * z, f.kern.get()};
}
template <class Each> float Walk(const Run& r, std::string_view text, Each each) {
    float x = 0;
    unsigned last = 0;
    for (const char *s = text.data(), *e = s + text.size(); s < e;) {
        unsigned c = 0;
        const int n = ImTextCharFromUtf8(&c, s, e);
        s += std::max(1, n);
        if (!c || c == '\r' || c == '\n') continue;
        const ImFontGlyph* g = r.font->FindGlyph(ImWchar(c));
        if (!g) continue;
        const bool even = r.digit > 0 && c >= '0' && c <= '9';
        const float wide = g->AdvanceX * r.k;
        if (r.kern && last && !even) x += r.kern->Pair(last, c) * r.em;
        last = even ? 0 : c;
        if (!each(*g, even ? x + (r.digit - wide) / 2 : x, s)) break;
        x += (even ? r.digit : wide) + r.track;
    }
    return x;
}
} // namespace

float Canvas::Width(std::string_view text, int face, float size) const {
    const Run r = Style(*ctx, face, size, z);
    const float w = Walk(r, text, [](const ImFontGlyph&, float, const char*) { return true; });
    return text.empty() ? 0 : (w - r.track) / z;
}
float Canvas::Text(float x, float y, std::string_view text, ImU32 color, int face, float align, float size) const {
    if (text.empty()) return 0;
    const Run r = Style(*ctx, face, size, z);
    const float width = Walk(r, text, [](const ImFontGlyph&, float, const char*) { return true; }) - r.track;
    const ImU32 col = C(color);
    if (!(col >> 24)) return width / z;
    ImVec2 at = P(x, y);
    at.x -= width * align;
    at.y -= r.middle;
    if (!moving) at = {glideX ? at.x : std::round(at.x), glideY ? at.y : std::round(at.y)};
    const ImVec4 view = dl->_CmdHeader.ClipRect;
    if (at.y > view.w || at.y + r.font->FontSize * r.k < view.y || at.x > view.z || at.x + width < view.x) return width / z;
    Walk(r, text, [&](const ImFontGlyph& g, float dx, const char*) {
        if (g.Visible) {
            dl->PrimReserve(6, 4);
            dl->PrimRectUV({at.x + dx + g.X0 * r.k, at.y + g.Y0 * r.k}, {at.x + dx + g.X1 * r.k, at.y + g.Y1 * r.k}, {g.U0, g.V0}, {g.U1, g.V1}, col);
        }
        return true;
    });
    return width / z;
}
std::string Canvas::Fit(std::string_view text, float width, int face, float size) const {
    if (Width(text, face, size) <= width) return std::string(text);
    const Run r = Style(*ctx, face, size, z);
    const float room = width * z - Walk(r, "\xe2\x80\xa6", [](const ImFontGlyph&, float, const char*) { return true; });
    size_t end = 0;
    Walk(r, text, [&](const ImFontGlyph& g, float dx, const char* next) {
        if (dx + g.AdvanceX * r.k > room) return false;
        end = size_t(next - text.data());
        return true;
    });
    std::string out(text.substr(0, end));
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out + "\xe2\x80\xa6";
}
std::vector<std::string> Canvas::Wrap(std::string_view text, float width, int face, float size) const {
    std::vector<std::string> out;
    std::string line;
    for (size_t i = 0; i <= text.size();) {
        size_t e = i;
        while (e < text.size() && text[e] != ' ' && text[e] != '\n') e++;
        const std::string word(text.substr(i, e - i)), next = line.empty() ? word : line + " " + word;
        if (!line.empty() && Width(next, face, size) > width) out.push_back(line), line = word;
        else line = next;
        if (e < text.size() && text[e] == '\n') out.push_back(line), line.clear();
        i = e + 1;
    }
    if (!line.empty()) out.push_back(line);
    return out;
}

bool Canvas::Field(ImGuiID id, Box b, std::string& text, std::string_view hint, ImU32 color, ImU32 hintColor, int face,
                   ImGuiInputTextFlags flags, int most) const {
    const Run r = Style(*ctx, face, 0, z);
    const ImVec2 at = P(b.x, b.y);
    const float line = r.font->FontSize * r.k, top = std::round(P(0, b.Center().y).y - r.middle);
    const bool focused = ImGui::GetFocusID() == id;
    if (text.empty()) Text(b.x, b.Center().y, hint, hintColor, face);
    ImGui::PushID(int(id));
    ImGui::PushFont(r.font);
    const float before = ImGui::GetCurrentWindow()->FontWindowScale;
    ImGui::SetWindowFontScale(r.k);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.f);
    for (int c : {ImGuiCol_FrameBg, ImGuiCol_FrameBgHovered, ImGuiCol_FrameBgActive, ImGuiCol_NavCursor}) ImGui::PushStyleColor(c, 0u);
    ImGui::PushStyleColor(ImGuiCol_Text, C(color));
    ImGui::PushStyleColor(ImGuiCol_TextSelectedBg, C(alpha(color, .25f)));
    ImGui::SetCursorScreenPos({at.x, top});
    ImGui::SetNextItemWidth(b.w * z);
    if (!live) ImGui::BeginDisabled();
    struct Grow {
        std::string* text;
        int most;
        static int Call(ImGuiInputTextCallbackData* d) {
            if (d->EventFlag == ImGuiInputTextFlags_CallbackResize) {
                auto& s = *static_cast<Grow*>(d->UserData)->text;
                s.resize(size_t(d->BufTextLen));
                d->Buf = s.data();
            }
            if (d->EventFlag == ImGuiInputTextFlags_CallbackEdit)
                if (const int most = static_cast<Grow*>(d->UserData)->most; d->BufTextLen > most) d->DeleteChars(most, d->BufTextLen - most);
            return 0;
        }
    } grow{&text, most};
    // a click anywhere in the box starts typing, not only on the line of the text
    if (Press(b)) ImGui::SetKeyboardFocusHere();
    const bool changed = ImGui::InputText("##field", text.data(), text.capacity() + 1,
                                          flags | ImGuiInputTextFlags_CallbackResize | (most > 0 ? ImGuiInputTextFlags_CallbackEdit : 0), Grow::Call, &grow);
    if (!live) ImGui::EndDisabled();
    ImGui::PopStyleColor(6);
    ImGui::PopStyleVar(2);
    ImGui::SetWindowFontScale(before);
    ImGui::PopFont();
    ImGui::PopID();
    (void)line, (void)focused;
    return changed;
}

// ---------------------------------------------------------------- icons
void Context::Forget() {
    slots.clear();
    penX = penY = penRow = 0;
    full = false;
}
const Context::Slot* Context::Icon(const Shape& shape, float pixels, float stroke, int right, int down) {
    if (!gpu || full) return nullptr;
    const uint64_t key = (uint64_t(reinterpret_cast<uintptr_t>(&shape)) * 0x9e3779b97f4a7c15ull) ^ (uint64_t(pixels * 8 + .5f) << 12) ^ uint64_t(stroke * 100 + .5f) ^ uint64_t(right + down * 4) << 40;
    if (const auto it = slots.find(key); it != slots.end()) return &it->second;
    if (!atlas) {
        const std::vector<uint32_t> empty(size_t(atlasW) * atlasH, 0x00ffffff);
        atlas = gpu->Create(atlasW, atlasH, empty.data());
        if (!atlas) return nullptr;
    }
    const float scale = pixels / shape.w;
    const int w = int(std::ceil(shape.w * scale)) + 4, h = int(std::ceil(shape.h * scale)) + 4;
    if (penX + w > atlasW) penX = 0, penY += penRow, penRow = 0;
    if (w > atlasW || penY + h > atlasH) {
        if (w <= atlasW && h <= atlasH && atlasH < atlasMost) {
            // go on in a larger picture; what is drawn already keeps the old one
            Forget();
            atlas = 0, atlasH *= 2;
            return Icon(shape, pixels, stroke, right, down);
        }
        full = true;                    // start again in the next frame
        return nullptr;
    }
    std::vector<float> cover;
    Cover(shape, scale, stroke, (float(w) - shape.w * scale) / 2 + float(right) / 4, (float(h) - shape.h * scale) / 2 + float(down) / 4, w, h, cover);
    std::vector<uint32_t> rgba(cover.size());
    for (size_t i = 0; i < cover.size(); i++) rgba[i] = uint32_t(unit(cover[i]) * 255 + .5f) << 24 | 0xffffff;
    gpu->Update(atlas, penX, penY, w, h, rgba.data());
    Slot& s = slots[key] = {penX, penY, w, h};
    penX += w;
    penRow = std::max(penRow, h);
    return &s;
}
void Canvas::Symbol(float x, float y, const Shape& shape, ImU32 color, float size, float stroke, float turn) const {
    if (!(C(color) >> 24) || size <= 0) return;
    const float want = size * z, made = moving ? std::max(1.f, std::round(want)) : std::max(1.f, std::round(want * 8) / 8);
    const auto* s = ctx->Icon(shape, made, stroke);
    if (!s) return;
    const float k = want / made, w = float(s->w) * k, h = float(s->h) * k;
    const ImVec2 c = P(x, y);
    if (!moving && (glideX || glideY) && turn == 0) {
        const float ax = std::round((c.x - w / 2) * (glideX ? 4 : 1)) / (glideX ? 4 : 1), ay = std::round((c.y - h / 2) * (glideY ? 4 : 1)) / (glideY ? 4 : 1);
        const ImVec2 a{std::floor(ax), std::floor(ay)};
        if (ax != a.x || ay != a.y) s = ctx->Icon(shape, made, stroke, int((ax - a.x) * 4), int((ay - a.y) * 4));
        if (s) dl->AddImage(ctx->atlas, a, {a.x + w, a.y + h}, {float(s->x) / Context::atlasW, float(s->y) / ctx->atlasH},
                            {float(s->x + s->w) / Context::atlasW, float(s->y + s->h) / ctx->atlasH}, C(color));
        return;
    }
    const ImVec2 u0{float(s->x) / Context::atlasW, float(s->y) / ctx->atlasH};
    const ImVec2 u1{float(s->x + s->w) / Context::atlasW, float(s->y + s->h) / ctx->atlasH};
    if (turn == 0) {
        ImVec2 a{c.x - w / 2, c.y - h / 2};
        if (!moving) a = {std::round(a.x), std::round(a.y)};
        dl->AddImage(ctx->atlas, a, {a.x + w, a.y + h}, u0, u1, C(color));
        return;
    }
    const float cs = std::cos(turn * pi / 180), sn = std::sin(turn * pi / 180);
    auto at = [&](float dx, float dy) { return ImVec2{c.x + dx * cs - dy * sn, c.y + dx * sn + dy * cs}; };
    dl->AddImageQuad(ctx->atlas, at(-w / 2, -h / 2), at(w / 2, -h / 2), at(w / 2, h / 2), at(-w / 2, h / 2), u0, {u1.x, u0.y}, u1, {u0.x, u1.y}, C(color));
}

// ---------------------------------------------------------------- graphics of the renderer
Quad Canvas::Make(Box b, float r, int shader) const {
    Quad q;
    q.a = P(b.x, b.y), q.b = P(b.Right(), b.Bottom());
    q.radius = r * z, q.opacity = opacity, q.shader = shader;
    return q;
}
void Canvas::Glass(Box b, ImU32 tint, float r) const {
    static constexpr const char* name = "kit.glass";
    if (!ctx->gpu || b.w <= 0 || b.h <= 0) return Fill(b, tint, r);
    Quad q = Make(b, r, ctx->gpu->Shader(name));
    if (q.shader < 0) return Fill(b, tint, r);
    ctx->gpu->Draw(dl, q.Set(0, tint));
}
void Canvas::End(LayerStyle s) const {
    if (!ctx->gpu) return;
    s.box = Pixels(s.box);
    s.radius *= z, s.blur *= z, s.left *= z, s.right *= z, s.top *= z, s.bottom *= z;
    s.pivot = P(s.pivot), s.shift = {s.shift.x * z, s.shift.y * z};
    for (auto& p : s.corner) p = P(p);
    s.opacity *= opacity;
    ctx->gpu->End(dl, s);
}

Clip::Clip(const Canvas& c, Box b) : Canvas(c) {
    const Box p = c.Pixels(b);
    dl->PushClipRect({std::floor(p.x), std::floor(p.y)}, {std::ceil(p.Right()), std::ceil(p.Bottom())}, true);
    clip = {std::max(clip.x, p.x), std::max(clip.y, p.y), std::min(clip.z, p.Right()), std::min(clip.w, p.Bottom())};
}
} // namespace rez
