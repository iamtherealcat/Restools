#pragma once
#include "../settings/model.hpp"
#include "../settings/theme.hpp"
#include <optional>

// The settings beside the sidebar: columns of cards that scroll on their own.
namespace reztools {
struct Column {                             // a part of the window that scrolls, with its bar
    ImGuiID id = 0;
    Box view, bar;                          // units of the window; the way of the bar
    bool stays = false;                     // the bar is always seen, not only while the content moves
};
// Moves the content with the wheel or the bar; returns the offset. `at` sets it, as a script does
float Scrolled(const Canvas& c, const Column& column, float content, const std::optional<float>& at = {});
void DrawBar(const Canvas& c, const Column& column, float content);                         // after the content, it lies above it
void DrawCards(const Canvas& c, const Column& column, std::vector<Card>& cards, const std::optional<float>& at = {});
void DrawSettings(const Canvas& c, Page& page, const std::optional<float> at[2]);     // the two columns of a page
void DrawResults(const Canvas& c, std::vector<Page>& pages, const std::string& words);      // the rows of all pages that match
int Active(const State& state, const std::vector<Page>& pages);                             // all that is switched on, the weapon and an installed ambience included
} // namespace reztools
