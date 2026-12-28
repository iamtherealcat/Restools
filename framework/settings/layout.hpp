#pragma once
#include "../headers/base.hpp"
#include <cmath>

// Measures in pixels of the reference at the menu scale 125 %; the origin is the upper left corner of the window.
namespace reztools::layout {
using rez::Box;
inline constexpr float unitScale = 1.25f;                            // the menu scale at which one unit is one pixel
inline constexpr float windowW = 1142.7f, windowH = 689.3f, windowRound = 16;
inline constexpr float viewTop = 11.35f, viewH = 666.65f;            // the part of every page that scrolls
// sidebar
inline constexpr float sideX = 13.05f, sideW = 252.5f, navIcon = 31.05f, navText = 49.95f, navH = 35.5f, navRound = 10.5f;
inline constexpr float searchY = 97.9f;
inline constexpr float navY[]{145.65f, 193.85f, 242.05f, 301.75f, 349.85f, 397.95f, 457.15f, 505.45f};
inline constexpr ImVec2 navShift[]{{0, .6f}, {-.9f, -.1f}, {.1f, .3f}, {0, .2f}, {1.1f, 1.1f}, {0, .2f}, {-.1f, .7f}, {0, .2f}};      // of the icons from their column
inline constexpr float faintLine = 271.95f, line = 427.45f;
inline constexpr float handleH = 96;                                 // free places above this move the window
inline constexpr Box userBlock{8.5f, 630.2f, 255, 50};
// content
inline constexpr Box preview{278.39f, 11.38f, 421.7f, 666.62f};
inline constexpr float sideColumn = 712.05f, sideColumnW = 417.2f;                            // beside the preview
inline constexpr float leftColumn = 278.35f, rightColumn = 710.05f, columnW = 419.4f;         // of the pages without it
inline constexpr float weaponW = 400;                                                         // it leaves room for its bar
inline constexpr float cardsTop = 11.05f, scrollH = 667.6f;                                   // upper end of the first card; what is seen of a column when it is scrolled to its end
inline constexpr float barLeft = 410.8f, barRight = 411.1f, barW = 5.2f, barInset = 4.55f, weaponBar = 1122.7f;      // bars: from the left end of their column; the one of the weapon in the window
// rows
inline constexpr float rowH = 50.2f, cardGap = 9.9f, cardRound = 10.5f, lineW = 1.15f;
inline float noteH = 51.75f;                                         // with a second line; the original gives its two lines whole pixels, so this changes with the scale
inline float NoteHeight(float z) { return 23.75f + (std::ceil(15.42f * z) + std::ceil(11.94f * z)) / z; }      // z: pixels of a unit
inline constexpr float rowText = 12.1f, titleUp = 9, noteDown = 9.35f, infoGap = 12.3f, infoDown = 1.1f;
inline constexpr float controlEnd = 12.1f;                           // from the end of the card to the end of the controls
inline constexpr float railW = 189.9f, fieldW = 135.4f, fieldH = 28, pickH = 28.3f, slotPad = 28;
} // namespace reztools::layout
