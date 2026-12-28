#pragma once
#include "../settings/state.hpp"
#include "canvas.hpp"

// The Marketplace: eight settings of others as cards, two in a row
namespace reztools {
inline constexpr ImVec2 marketSize{338.5f, 425.3f};
void Market(const Canvas& c, State& state);
void InstallStep(float dt, State& state);                           // counts the seconds since "Install" and does what follows it
} // namespace reztools
