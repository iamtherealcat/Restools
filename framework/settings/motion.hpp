#pragma once
#include "../headers/base.hpp"

// Movements as seconds and curve or as stiffness and damping, fitted to the frames of the reference. What lies under the
// pointer changes at once everywhere in this menu.
namespace reztools::motion {
using namespace rez;
inline constexpr float stiff = 385.5f, damp = 20.42f;                // the ring of a switch and the scale of a small window: 15 % beyond the end
inline constexpr Way ring{.18f, {0, 0, 1, 1}};                        // its colour, evenly; its light changes at once
inline constexpr float ringGrow = .165f;                              // of the round switch
inline constexpr float head = .0275f;                                 // the first picture of a plate that moves or fades is this old already
inline constexpr Way choice{.24f, ease::css};                         // the plate of a chosen tile
// the plate of a selector: one end reaches out to the new place, then the other one follows and goes 8 % too far
inline constexpr Way reach{.14f, ease::cssOut}, follow{.244f, {.375f, 1.529f, .623f, .98f}};
// small windows: they grow from their lower left corner and only fade when they close
inline constexpr float smallIn = .155f, smallOut = .14f, smallFrom = .943f;
inline constexpr Bezier smallFade = {.42f, 0, 1, 1};
inline constexpr Way hue{.26f, ease::css};                            // the field of the picker after another hue
inline constexpr Way tip{.12f, ease::cssOut};
inline constexpr float tipWait = .35f;
inline constexpr Way theme{.2f, ease::css};
// pages: a change is a hard cut, but for two of them
inline constexpr Way skins{.184f, ease::css};                         // the column before the Skin Changer shines through between its tiles
inline constexpr Way leave{.17f, ease::css}, enter{.22f, ease::css};         // after "Install"
inline constexpr float begun = .006f;                                         // the first picture of it is nearly the old one
inline constexpr float shine = .8f;                                          // meanwhile the window lets a fifth of the light through
inline constexpr float opening = .6f, closed = .5f;                          // the window itself: seconds until it rests; it is gone that long before it opens anew
// columns
inline constexpr float glide = .21f, back = 8, stop = .035f;          // seconds until the speed fell to 1 / e; 1 / s; seconds beyond an end
inline constexpr float barStays = .5f, creep = 15, notch = 60;                // px / s: what is slower does not keep the bar
inline constexpr Way barFade{.25f, ease::inOut};
} // namespace reztools::motion
