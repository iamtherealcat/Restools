#pragma once
#include "renderer.hpp"
#include "shape.hpp"
#include "kern.hpp"
#include <deque>
#include <functional>
#include <unordered_map>

// The drawing surface of the menus: one immediate-mode object that knows its place, scale and opacity. Controls keep
// their animated values in the Context by id, so a menu only describes what it looks like right now.
namespace rez {
struct Canvas;

// A text role: a baked font with its size in CSS pixels (em) and the letter spacing in units
struct Face {
    ImFont* font = nullptr;
    float size = 14, track = 0;
    float em = 1;                       // line height of the font file per em: ImGui sizes a font by its line height
    float digit = 0;                    // width of every digit in em, 0: each its own (tabular digits keep a changing number calm)
    std::shared_ptr<Kern> kern;
};

struct Popup {
    ImGuiID id = 0;
    ImVec2 pos{}, size{};               // corner in pixels, size in units
    float z = 1;                        // pixels per unit
    float in = .16f, out = .12f;        // seconds to open and to close
    float t = 0, age = 0;               // 0 closed to 1 open (linear in time); seconds since it was opened
    bool open = true;
    bool modal = false;                 // what lies below takes no input
    bool keep = false;                  // a click outside does not close it
    bool swallow = true;                // the click that closes it does nothing else
    float foot = 0;                     // opened upwards: its lower edge in pixels, which stays where it is; else 0
    std::function<void(Canvas&, Popup&)> draw;
    Box Pixels() const { return {pos.x, pos.y, size.x * z, size.y * z}; }
};

struct Context {
    Renderer* gpu = nullptr;
    std::vector<Face> faces;
    ImGuiStorage store;                 // floats and ints by id
    std::unordered_map<ImGuiID, Spring> springs;
    struct Move { float from = 0, goal = 0, now = 0, t = 1; };
    std::unordered_map<ImGuiID, Move> moves;
    std::unordered_map<ImGuiID, std::string> texts;
    std::unordered_map<ImGuiID, Color> colors;
    std::deque<Popup> popups;           // drawn in this order; a popup may open another while it is drawn
    ImGuiID active = 0, pressed = 0;    // the control that is dragged; the one the button went down on
    ImGuiID dropped = 0;                // the control whose drag ended in this frame
    ImVec2 grab{};                      // where the dragged control was gripped, in its units
    bool swallow = false, taken = false;// the click of this frame closed a popup; a control used it
    float wheel = 0;                    // not used yet by a scrolled area
    Box claim{}, claimed{};             // pixels where the wheel belongs to one control: of the last frame, of this one
    ImGuiID claimer = 0, claiming = 0;
    float dt = 0;
    double clock = 0;
    int frame = 0;
    ImVec2 size{};                      // pixels of the stage
    ImVec2 pointer{};                   // where the pointer is seen: at the mouse, unless a script holds a click elsewhere
    ImVec2 seen{};                      // the last place where the pointer was
    bool scripted = false;              // the script sets it

    void Begin(float dt);               // once per frame before anything is drawn
    Popup* Find(ImGuiID id);
    void Close(ImGuiID id);
    void CloseAll();
    void Forget();                      // the icons must be made again (new device)

    // pictures of the icons, made on demand at the size they are drawn
    struct Slot { int x = 0, y = 0, w = 0, h = 0; };
    static constexpr int atlasW = 2048, atlasMost = 8192;
    int atlasH = 1024;                  // grows when the icons need more room, for example on a screen with high scaling
    ImTextureID atlas = 0;
    std::unordered_map<uint64_t, Slot> slots;
    int penX = 0, penY = 0, penRow = 0;
    bool full = false;
    const Slot* Icon(const Shape& shape, float pixels, float stroke, int right = 0, int down = 0);     // moved by quarters of a pixel
};

struct Canvas {
    Context* ctx = nullptr;
    ImDrawList* dl = nullptr;
    ImVec2 pos{};                       // screen position of the local origin
    float z = 1, opacity = 1;
    bool live = true;                   // takes input
    bool moving = false;                // drawn between pixels: text and icons are not rounded to whole ones
    bool glideX = false, glideY = false;// the same along one axis: a word that slides sideways keeps its line sharp, an icon is made for each quarter of a pixel
    int depth = 0;                      // 0: the stage, n: the n-th popup
    ImGuiID seed = 0;
    ImVec4 clip{-1e9f, -1e9f, 1e9f, 1e9f};   // where the pointer counts, pixels

    Canvas At(float x, float y) const { auto c = *this; c.pos = P(x, y); return c; }
    Canvas Scaled(float k) const { auto c = *this; c.z *= k; return c; }
    Canvas In(const char* name) const { auto c = *this; c.seed = Id(name); return c; }
    Canvas In(int k) const { auto c = *this; c.seed = sub(seed, k); return c; }
    Canvas Fade(float a) const { auto c = *this; c.opacity *= unit(a); return c; }
    Canvas Moving(bool on = true) const { auto c = *this; c.moving = moving || on; return c; }
    Canvas Glide(bool x, bool y) const { auto c = *this; c.glideX = x, c.glideY = y; return c; }
    Canvas Dead(bool on = true) const { auto c = *this; c.live = live && !on; return c; }
    ImGuiID Id(const char* name) const { return ImHashStr(name, 0, seed); }
    ImGuiID Id(const char* name, int k) const { return sub(Id(name), k); }
    ImVec2 P(float x, float y) const { return {pos.x + x * z, pos.y + y * z}; }
    ImVec2 P(ImVec2 p) const { return P(p.x, p.y); }
    ImVec2 Local(ImVec2 p) const { return {(p.x - pos.x) / z, (p.y - pos.y) / z}; }
    Box Pixels(Box b) const { return {pos.x + b.x * z, pos.y + b.y * z, b.w * z, b.h * z}; }
    ImVec2 Mouse() const { return Local(ImGui::GetIO().MousePos); }
    ImU32 C(ImU32 color) const { return alpha(color, opacity); }

    // input: a control that is drawn first gets the click first
    bool Over(Box b) const;             // the pointer is inside and nothing covers the place
    bool Hot(Box b) const;              // the same while nothing else is dragged
    bool Press(Box b, int button = 0) const;
    bool Click(ImGuiID id, Box b) const;     // pressed and released on the same box
    bool Drag(ImGuiID id, Box b) const;      // true from the press until the release; ctx->grab is the grip
    // wheel and touchpad: a notch throws the content `step` far, it slows down by itself and glides back from beyond the
    // ends. Returns the offset; ScrollTo() sets it at once, Scrolling() is true while it moves
    float Scroll(ImGuiID id, Box view, float content, float step = 100) const;
    void ScrollTo(ImGuiID id, float offset) const { Set(id, offset), Set(sub(id, 1), 0); }
    bool Scrolling(ImGuiID id) const { return Get(sub(id, 1)) != 0; }
    void Claim(ImGuiID id, Box b) const { ctx->claimed = Pixels(b), ctx->claiming = id; }      // something inside a scrolled area takes the wheel

    // values that move: a transition as in CSS (whenever the goal changes it starts again from where the value is), its
    // value without moving it, exponential approach, spring, and a progress that runs 0 to 1 while `on`
    float Go(ImGuiID id, float goal, const Way& way) const;
    float Seen(ImGuiID id, float other = 0) const { const auto at = ctx->moves.find(id); return at == ctx->moves.end() ? other : at->second.now; }
    void Put(ImGuiID id, float value) const { ctx->moves[id] = {value, value, value, 1}; }
    float Ease(ImGuiID id, float goal, float rate) const;
    float Bounce(ImGuiID id, float goal, float stiffness, float damping) const;
    float Tween(ImGuiID id, bool on, float in, float out = 0) const;
    void Set(ImGuiID id, float value) const { ctx->store.SetFloat(id, value); }
    float Get(ImGuiID id, float other = 0) const { return ctx->store.GetFloat(id, other); }

    // A radius below 0 means the smooth corner of iOS and Figma (smoothing .6), here and in every other call that takes one
    void Fill(Box b, ImU32 color, float r = 0, ImDrawFlags corners = 0) const;
    void Fill4(Box b, ImU32 color, float tl, float tr, float br, float bl) const;
    void Frame(Box b, ImU32 color, float r = 0, float width = 1) const;     // the line lies inside the box
    void Gradient(Box b, ImU32 from, ImU32 to, float r = 0, float dx = 1, float dy = 0, ImDrawFlags corners = 0) const;
    void Shadow(Box b, float r, float sigma, ImU32 color, ImVec2 shift = {}) const;    // blurred by a Gaussian (sigma = half the blur of CSS), only outside of the box
    void Line(float x, float y, float u, float v, ImU32 color, float width = 1) const;
    void Disc(float x, float y, float r, ImU32 color) const;
    void Ring(float x, float y, float r, ImU32 color, float width = 1) const;   // r: the middle of the line
    void Arc(float x, float y, float r, float from, float to, ImU32 color, float width) const;   // degrees, 0 = right
    void Image(ImTextureID texture, Box b, float r = 0, ImU32 tint = white, ImVec2 uv0 = {0, 0}, ImVec2 uv1 = {1, 1}) const;

    void Picture(ImTextureID texture, Box b, float r = 0, ImU32 tint = white, ImVec2 uv0 = {0, 0}, ImVec2 uv1 = {1, 1}) const;     // premultiplied, as Scene::Picture is

    // text: x is the left end (align 0), the middle (.5) or the right end (1), y the middle of the capitals; returns its width
    float Text(float x, float y, std::string_view text, ImU32 color, int face = 0, float align = 0, float size = 0) const;
    float Width(std::string_view text, int face = 0, float size = 0) const;
    std::string Fit(std::string_view text, float width, int face = 0, float size = 0) const;     // cut with an ellipsis
    std::vector<std::string> Wrap(std::string_view text, float width, int face = 0, float size = 0) const;
    // an editable line; the text sits in the middle of the box. Returns true when it changed
    bool Field(ImGuiID id, Box b, std::string& text, std::string_view hint, ImU32 color, ImU32 hintColor, int face = 0,
               ImGuiInputTextFlags flags = 0, int most = 0) const;     // most: characters

    // an icon or logo centred on (x, y); size is the width of its grid, stroke scales the line width, turn in degrees
    void Symbol(float x, float y, const Shape& shape, ImU32 color, float size, float stroke = 1, float turn = 0) const;

    // graphics of the renderer
    Quad Make(Box b, float r, int shader) const;
    void Effect(const Quad& q) const { if (ctx->gpu && q.shader >= 0) ctx->gpu->Draw(dl, q); }
    void Glass(Box b, ImU32 tint, float r) const;       // the blurred picture of the last Snapshot under a tint
    void Begin() const { if (ctx->gpu) ctx->gpu->Begin(dl); }
    // lays the layer over the picture; the lengths in `style` are units of this canvas
    void End(LayerStyle style) const;
    void Mix(Blend blend) const { if (ctx->gpu) ctx->gpu->Mix(dl, blend); }

    // It stays on the stage: when there is no room below, it goes above the control (`over`: from its upper edge to b.y, with the
    // gaps), and when there is none either, it is moved
    Popup& Open(ImGuiID id, Box b, std::function<void(Canvas&, Popup&)> draw, float over = 0) const;
    bool IsOpen(ImGuiID id) const { const auto* p = ctx->Find(id); return p && p->open; }
};

// clips drawing and input to a box while it lives
struct Clip : Canvas {
    Clip(const Canvas& c, Box b);
    ~Clip() { dl->PopClipRect(); }
    Clip(const Clip&) = delete;
    Clip& operator=(const Clip&) = delete;
};

void DrawPopups(Context& ctx, ImDrawList* dl);
std::string Format(const char* format, ...) IM_FMTARGS(1);
} // namespace rez
