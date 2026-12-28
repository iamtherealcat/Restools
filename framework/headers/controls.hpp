#pragma once
#include "../settings/model.hpp"
#include "../settings/theme.hpp"

// The controls of the menu, in units of the window. `faces`: 0 for the pages, smallFaces for the small windows behind the gears,
// whose canvas is scaled by smallScale. Those that change a value return true when they did.
namespace reztools {
bool Switch(const Canvas& c, ImGuiID id, float right, float y, bool& on);                      // in a row; `right` is the end of its track
bool RoundSwitch(const Canvas& c, ImGuiID id, float x, float y, bool& on);                    // of a panel in the weapon column; around (x, y)
bool Slider(const Canvas& c, ImGuiID id, float x, float y, float w, float& value, float min, float max, std::string_view unit, int faces = 0);      // x: left end of the rail; the value stands before it
bool Selector(const Canvas& c, ImGuiID id, Box track, const std::vector<std::string>& options, int& choice, int face = fSegment);
bool ListField(const Canvas& c, ImGuiID id, Box field, const std::vector<std::string>& options, int choice, bool open, int faces = 0,
               float pad = 11.6f, float arrow = 18.6f);                                       // true when it is clicked; pad: of the text, arrow: from the right end
bool Swatch(const Canvas& c, ImGuiID id, float x, float y, Paint& paint, float size = 15.9f, bool opacity = true);  // opens the picker; around (x, y)
bool Gear(const Canvas& c, ImGuiID id, float x, float y, bool open = false);                   // true when it is clicked
float Info(const Canvas& c, ImGuiID id, float x, float y, std::string_view text);              // x: end of the title before it; returns its own end
bool ValueField(const Canvas& c, ImGuiID id, Box b, float& value, float min, float max, std::string_view unit, int face);         // drag it sideways or click and type

struct Checks { ImU32 first, second; float cell; };                                            // the ground under a colour that lets light through; cell 0: none
inline constexpr Checks swatchChecks{hex(0x646464), hex(0xDCDCDC), 4}, pickerChecks{hex(0xE3E2E7), hex(0xB1B0B5), 5.15f};
void PaintFill(const Canvas& c, Box b, const Paint& paint, float r, const Checks& ground = swatchChecks, float steep = 1);       // steep: above 1 the pure colours reach into the area
void Rule(const Canvas& c, float x, float y, float w, ImU32 color, float h);                   // a level line around y, never thinner than one pixel
void Point(const Canvas& c, Box b, ImGuiMouseCursor shape = ImGuiMouseCursor_Hand);             // the pointer takes this shape over a box that answers
void Icon(const Canvas& c, float x, float y, const Shape& shape, ImU32 color, float size, float stroke = 1);     // to a quarter of a pixel
float Turn(const Canvas& c, ImGuiID id, float goal, const Way& way);                           // as Canvas::Go, but the first picture shows some change already
std::string Amount(float value, std::string_view unit);                                        // "15%", "48 ms"
float ValueSpace(const Canvas& c, std::string_view amount, int faces);                         // what it takes in front of the rail of a slider
} // namespace reztools
