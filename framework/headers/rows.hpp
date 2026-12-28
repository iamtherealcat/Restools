#pragma once
#include "popups.hpp"

// Rows of a card: title with a second line and a sign at the left, the control at the right.
namespace reztools {
float RowHeight(const Row& r);
float CardHeight(const Card& card);
void DrawCard(const Canvas& c, Card& card, float w);                        // with its background; upper left corner at the origin
void DrawRows(const Canvas& c, Card& card, float w, int faces = 0);         // the rows alone
} // namespace reztools
