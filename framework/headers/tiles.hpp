#pragma once
#include "../settings/skins.hpp"
#include "../settings/state.hpp"
#include "canvas.hpp"

// Tiles with a picture: the patterns, materials and particles of the weapon, the weapons and cards of the Skin Changer.
// They only draw; whoever shows them asks for the clicks first, so that a new choice is seen in the same frame. Units of the
// window; at scale 1 a weapon is as large as on its tile.
namespace rez { struct Gpu; }
namespace reztools {
bool StartTiles(Gpu& gpu);
void Outline(const Canvas& c, Box b, ImU32 color, float r, float width);        // a line along the inner edge of b
void PatternTile(const Canvas& c, Box b, int pattern, const Layers& layers, bool on);
void UploadTile(const Canvas& c, Box b, std::string_view text);
void MaterialTile(const Canvas& c, ImGuiID id, Box b, int finish, bool on);
void ParticleTile(const Canvas& c, ImGuiID id, Box b, int kind, bool on);
void CategoryTile(const Canvas& c, ImGuiID id, Box b, const Category& category, bool on);
void WeaponTile(const Canvas& c, Box b, const Weapon& weapon, bool on);
void SkinCard(const Canvas& c, Box b, const Weapon& weapon, const Finish& finish, bool on);
void SkinBanner(const Canvas& c, Box b, const Weapon& weapon, const Finish& finish);
} // namespace reztools
