#pragma once
#include "../settings/state.hpp"
#include "canvas.hpp"

// The settings beside the weapon: banner, Custom Layers (texture, material, chams) and particles. Drawn inside the scrolled column.
namespace reztools {
// draws the content with its upper end at y = 0 and returns its height; `skins` is set when the banner is clicked
float WeaponColumn(const Canvas& c, float width, State& state, bool& skins);
} // namespace reztools
