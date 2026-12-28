#pragma once
#include "../settings/state.hpp"
#include "canvas.hpp"

// What stands in the panels that open beside the lines of the popover
namespace reztools {
enum SubMenu { MenuSettings, Themes, Updates, Configs, Marketplace, HelpCenter, subMenus };

inline int leaving = 0;                                             // frames until the popover closes by itself; 0: it stays
ImVec2 SizeOf(SubMenu which);                                       // it can grow with its content
bool DrawSubMenu(const Canvas& c, SubMenu which, State& state);   // true: the panel plays its opening again
void Behind(const Canvas& c);                                       // keeps the picture that shines through the paper; before a layer begins
void Sheet(const Canvas& c, Box b, float r);                        // the paper of the popover and of all panels beside it
void Reopened();                                                    // back to the first page of a panel
} // namespace reztools
