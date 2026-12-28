#pragma once
#include "state.hpp"
#include "../headers/shape.hpp"
#include <memory>

// What the settings pages show: pages with two columns of cards, cards with rows. A row carries its own values, or it
// shows a field of the State, so that the preview and the page always agree.
namespace reztools {
struct Values {                             // of one row; stays at its place while the lists around it move
    bool on = false;
    float value = 0;
    int choice = 0;
    Paint paint;
};
struct Row {
    // Toggle: a switch. Slide: value and rail. Pick: all options side by side. List: a field that opens the options as
    // text, Tiles: as pictures (tiles 0: Box Type, 1: the styles of a bar)
    enum Kind { Toggle, Slide, Pick, List, Tiles } kind = Toggle;
    std::string title, note;                // note: the second line
    std::string info;                       // shown by the sign behind the title
    std::shared_ptr<Values> own = std::make_shared<Values>();
    bool* on = &own->on;
    float* value = &own->value;
    int* choice = &own->choice;
    Paint* paint = &own->paint;
    bool color = false;                     // has a swatch
    float min = 0, max = 100;
    std::string unit = "%";
    std::vector<std::string> options;
    float slot = 0;                         // width of one place of a Pick; 0: what the longest word needs
    int tiles = 0;
    std::vector<Row> more;                  // behind the gear
    ImGuiID key = 0;                        // its own place in the lists

    Row& Note(std::string text) { note = std::move(text); return *this; }
    Row& Info(std::string text) { info = std::move(text); return *this; }
    Row& Color() { color = true; return *this; }
    Row& Color(Paint& p) { color = true, paint = &p; return *this; }
    Row& Show(bool& b) { on = &b; return *this; }
    Row& Show(int& k) { choice = &k; return *this; }
    Row& Slot(float w) { slot = w; return *this; }
    Row& Gear(std::vector<Row> rows) { more = std::move(rows); return *this; }
};
Row Toggle(std::string title, bool on = false);
Row Slide(std::string title, float value, float min = 0, float max = 100, std::string unit = "%");
Row Pick(std::string title, int choice, std::vector<std::string> options);
Row List(std::string title, int choice, std::vector<std::string> options);
Row Tiles(std::string title, int kind, int& choice, std::vector<std::string> options);

using Card = std::vector<Row>;
struct Page {
    const char* name;
    const Shape* icon;
    std::vector<Card> left, right;          // ESP: `left` stands beside the figure, `right` beside the world
};
enum { AimAssist, Triggerbot, Legit, EspPage, Chams, Glow, Removals, Misc };       // the places in the list of pages
std::vector<Page> Pages(State& state);
} // namespace reztools
