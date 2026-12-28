#pragma once
#include "controls.hpp"

// The small windows that open from a row. They keep the scale of the window wherever they open from.
namespace reztools {
struct Shell {                          // the window in pixels and its pixels per unit: what the small windows are placed in
    Box box{0, 0, 1e6f, 1e6f};
    float z = 1;
};
inline Shell shell;
inline std::function<void(ImVec2, Color&)> lookAt;  // the colour the finished picture has at a pixel, for the dropper

// `field`, `swatch`: the box of the control that opens them
void OpenList(const Canvas& c, ImGuiID id, Box field, std::vector<std::string> options, int choice, std::function<void(int)> pick);
void OpenTiles(const Canvas& c, ImGuiID id, Box field, Row row);
void OpenPicker(const Canvas& c, ImGuiID id, Box swatch, Paint& paint, bool opacity = true);
void OpenSettings(const Canvas& c, ImGuiID id, float x, float y, Row row);                    // behind a gear at (x, y)
void Hint(const Canvas& c, ImGuiID id, ImVec2 at, std::string_view text);                     // above this place, as long as it is called

// what all of them are made of: the canvas of the window with a box of another canvas on it, the place below or above this box
// (right: their right end, down, up: the gaps), and how they come and go
Canvas Ground(const Canvas& c, Box& b);
Popup& Put(const Canvas& ground, ImGuiID id, Box b, float right, ImVec2 size, float down, float up, std::function<void(Canvas&, Popup&)> draw);
LayerStyle Entrance(const Popup& me, ImVec2 size);
} // namespace reztools
