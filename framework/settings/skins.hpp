#pragma once
#include "../headers/shape.hpp"

// What the Skin Changer offers: sample data. The pictures are made from a side view and a finish.
namespace reztools {
using namespace rez;
struct Weapon {
    const char* name;
    const Shape* side;                  // in its tile
    const Shape* picture = nullptr;     // on the cards and in the banner, when there is one with more detail
    float edge = 1;                     // light of its outline there
    float lit = 1;                      // how far down its body catches the light, in parts of its height
    const Shape& Picture() const { return picture ? *picture : *side; }
};
struct Category { const char* name; const Shape* sign; std::vector<Weapon> weapons; };
const std::vector<Category>& Arsenal();

enum class Rarity { Red, Violet, Purple, Grey };                                // from the rarest on
struct RarityTone { ImU32 from, ground, bar, logo; };                           // of its card
RarityTone ToneOf(Rarity r);

enum class Work { Plain, Spot, Stripes, Fangs, Cracks };                        // what a finish paints on the weapon
struct Finish {
    const char* name;
    Rarity rarity;
    Work work;
    ImU32 mark = white;                                                         // colour of the work
    float line = 1;                                                             // width of the drawn lines
    ImU32 band[3]{white, white, white};                                         // the colours of the stripes that lead to the mark
    ImU32 above = hex(0x2B2B2B), below = hex(0x050606);                         // of the body
};
const std::vector<Finish>& Finishes();                                          // most popular first; every weapon has all of them
const Finish& FinishOf(int skin);                                               // of a place in this list, below 0: the weapon as it comes
} // namespace reztools
