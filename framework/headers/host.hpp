#pragma once
#include "gpu.hpp"
#include "canvas.hpp"

// The standalone program around a menu: a transparent window over the desktop, fonts and files from the resources, and
// the offline modes that play a script of mouse and key events and write pictures (see Host::Main).
namespace rez {
std::span<const std::byte> Resource(int id);            // an RCDATA entry of the program
std::string_view ResourceText(int id);

struct FontSet {
    FontSet(Context& c, float menu, float outside) : ctx(c), scale(menu), stage(outside) {}
    Context& ctx;
    float scale;                                        // pixels per unit the fonts are made for
    float stage;                                        // pixels per unit of the stage, for text outside the menu
    bool cyrillic = false;
    float boost = 1;                                    // coverage of the glyphs of the next faces times this: a little more ink
    bool floating = false;                              // the next faces are also sharp between two rows of pixels
    float gamma = 1;                                    // below 1 the soft edges of the glyphs cover more, as macOS and browsers draw light text
    bool good = true;
    // size in CSS pixels, track in units; digit: width of all digits in em; at: pixels per unit when the face is drawn at another scale than the menu
    void Add(int face, int resource, float size, float track = 0, float digit = 0, float at = 0);
private:
    struct Made { int resource; float pixels, em, boost; bool floating, cyrillic; ImFont* font; std::shared_ptr<Kern> kern; };
    std::vector<Made> made;                             // roles of the same file and size share the baked glyphs
public:
};

struct App {
    virtual ~App() = default;
    virtual const wchar_t* Title() const = 0;
    virtual void Fonts(FontSet& fonts) = 0;
    virtual float TextScale() const { return 1; }       // scale of the menu itself: the fonts are made for it
    virtual bool Start(Gpu& gpu, Context& ctx) = 0;     // shaders and pictures; false with gpu.error set on failure
    virtual void Before(Gpu&) {}                        // each frame before the drawing: own render passes
    virtual void Frame(Canvas& stage) = 0;              // one unit is one pixel at 100 % display scale
    virtual void Over(Canvas&) {}                       // drawn above the popups
    // the parts of the screen that take the pointer, in units; none: the whole window does
    virtual void Solid(std::vector<Box>& parts) = 0;
    virtual void Shown(std::vector<Box>& parts) { (void)parts; }                     // what else is seen, in pixels: the pointer goes through these parts
    virtual void Command(const std::vector<std::string>& words) { (void)words; }     // "cmd" lines of a script
    bool close = false;
    bool played = false;                                // a script drives the program: nothing may start on its own
};

// Runs the program. Command line:
//   (nothing)                      the live menu
//   --play <script> --out <dir> --frames 0,10,20-40:2 [--size 1920x1080] [--scale 1] [--fps 60] [--raw] [--nopointer]
//   --selftest [frames]            random input without a window, returns 0 when nothing failed (3 a font, 20 a wrong coordinate, 21 too
//                                  many popups); --seed n for other input, --with <script> runs its cmd lines meanwhile
//   --near x,y                     the live menu on the monitor of this point; the keyboard stays with the other program
//   --hidden [--size 1920x1040]    the live program in a real window that lies beyond the monitors
// Script lines: "<frame> move x y", "down [button]", "up [button]", "wheel v", "key <name> [down|up]", "text ...",
// "size w h", "cmd ...". The pointer moves on a straight line between two moves. "press x y" holds the left button at
// this place until "release", while the drawn pointer goes on (recordings react a few frames late). "pointer small" draws
// the smaller arrow, "pointer shapes" also the hands and arrows the menu asks for.
int Main(HINSTANCE instance, App& app);
} // namespace rez
