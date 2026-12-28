#pragma once
#include "../settings/state.hpp"
#include "canvas.hpp"

// The page "Skin Changer" in the place of the settings beside the weapon
namespace reztools {
void SkinChanger(const Canvas& c, Box view, State& state, bool& back);       // `back` is set by its arrow
} // namespace reztools
