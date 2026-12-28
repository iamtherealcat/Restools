#pragma once
#include "state.hpp"
#include "../headers/canvas.hpp"

namespace rez { struct FontSet; }

// Colours and text roles. Everything is dark grey and white but the accent, which is what a theme changes.
namespace reztools {
namespace tone {
inline constexpr ImU32 window = hex(0x111215), card = hex(0x141518), over = hex(0x141418);      // card: also the search field and the chosen page; over: a page under the pointer
inline constexpr ImU32 track = hex(0x19181D);                                           // rails, fields, switches that are off
inline constexpr ImU32 line = hex(0x1B1C1F), outline = hex(0x1E1F23);
inline constexpr ImU32 well = hex(0x100F12);                                            // tiles with a picture
inline constexpr ImU32 list = hex(0x19181B), tiles = hex(0x212025), picker = hex(0x1A1A1A);      // small windows
inline constexpr ImU32 text = white, note = hex(0x4D4E51), hint = hex(0x5A5B5C), rest = hex(0x515253);      // hint: an empty field; rest: pages that are not open
inline constexpr ImU32 option = hex(0xC9C9CC), entry = hex(0x7C7B7E);                   // what is not chosen: in a selector, in a list
inline constexpr ImU32 icon = hex(0x525356), info = hex(0x47484B), gear = hex(0x343538), gearOver = hex(0x8C8C90), ring = hex(0x333437);
inline constexpr ImU32 second = hex(0x803AEC), purple = hex(0x8B46ED);                  // marks of chosen tiles and entries; the first colour of a row
} // namespace tone

// the accent as an area (left, middle, right) and as a line or a ring
struct Accent { ImU32 left, middle, right, ring; };
inline Accent accent{};                                                                 // of this moment
Accent AccentOf(int theme);
void MoveAccent(const Canvas& c, int theme);                                            // once in each frame: a new theme takes 200 ms
void AccentFill(const Canvas& c, Box b, float r);

// Text roles by size and weight, sizes in units of the window. Ids: the shell from 0, the panels from 64, the preview from 96
enum Face {
    fTitle, fWorkspace, fSearch, fNav, fNavOn,
    fRow, fNote, fValue, fField, fSegment,                                              // of the rows
    fRowSmall, fNoteSmall, fValueSmall, fFieldSmall, fSegmentSmall,                     // the same in the small windows behind the gears
    fList, fListOn, fTab, fTabOn, fCode, fStyle, fTiny, fTip,                           // lists, picker, tiles of the styles, hints
    fHint, fButton,                                                                     // on the preview: "Drag to rotate", "Compare"
    faces
};
inline constexpr int smallFaces = fRowSmall - fRow;
inline constexpr float smallScale = .8f;                                                // of everything in those windows
void ShellFonts(FontSet& f);
} // namespace reztools
