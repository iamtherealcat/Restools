#pragma once
#include "../settings/state.hpp"
#include "canvas.hpp"

// The block of the user at the foot of the sidebar with its popover, the sub menus and the Marketplace
namespace reztools {
// c: units of the window at its scale; stage: units that do not change with the menu scale (the popover keeps its size)
void ProfileBlock(const Canvas& stage, const Canvas& c, Box block, State& state);
} // namespace reztools
