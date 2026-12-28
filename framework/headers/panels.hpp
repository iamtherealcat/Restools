#pragma once
#include "host.hpp"
#include "../settings/panels.hpp"
#include "../settings/state.hpp"

// What the panels (profile, Marketplace, weapon settings, Skin Changer) need from the program
namespace reztools {
bool StartPanels(Gpu& gpu);                                                     // shaders and pictures
void PanelFonts(FontSet& f);
inline ImTextureID avatar = 0;                                                  // the portrait of the user
struct Pull { float way = 0, since = 9; };                                      // of the column beside the preview: how far it was pushed sideways, the seconds since then
inline Pull pull;
float Pulled(const Canvas& c, Box view);                                        // how far it stands beside its place now
bool PanelCommand(const std::vector<std::string>& words, State& state);         // the lines of a script that begin with "panel"
} // namespace reztools
