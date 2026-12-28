#include "../headers/pages.hpp"
#include "../settings/layout.hpp"
#include "../settings/motion.hpp"
#include "../headers/panels.hpp"
#include "../headers/rows.hpp"
#include <algorithm>
#include <bit>
#include <cctype>
#include <cmath>

namespace reztools {
using namespace layout;
namespace {
struct Bar {                                 // the bar of a column: where it stands and how far it moves
    float h, room, most;
    const Box& way;
    Bar(const Column& column, float content) : most(std::max(0.f, content - column.view.h)), way(column.bar) {
        h = way.h * std::min(1.f, column.view.h / content), room = way.h - h;
    }
    Box At(float offset) const { return {way.x, way.y + (most > 0 ? room * offset / most : 0), way.w, h}; }
};
ImGuiID Last(const Column& column) { return sub(column.id, 2); }        // where the content stood in the last frame
ImGuiID Still(const Column& column) { return sub(column.id, 3); }       // seconds since it moved
} // namespace

float Scrolled(const Canvas& c, const Column& column, float content, const std::optional<float>& at) {
    if (at) c.ScrollTo(column.id, *at);
    float now = at ? *at : c.Scroll(column.id, column.view, content, motion::notch);
    const Bar bar(column, content);
    const ImGuiID last = Last(column), still = Still(column), held = sub(column.id, 4);
    const float quiet = c.Get(still, 9);
    const bool seen = column.stays || quiet < motion::barStays + motion::barFade.seconds;
    if (seen && bar.most > 0 && c.Drag(held, bar.At(now).Grow(3, 0))) {
        if (ImGui::IsMouseClicked(0)) c.Set(sub(held, 1), now);
        now = std::clamp(c.Get(sub(held, 1)) + (c.Mouse().y - c.ctx->grab.y) * bar.most / bar.room, 0.f, bar.most);
        c.ScrollTo(column.id, now);
    }
    const bool moves = std::abs(now - c.Get(last, now)) > motion::creep * c.ctx->dt;
    c.Set(still, moves || c.ctx->active == held ? 0 : quiet + c.ctx->dt), c.Set(last, now);
    return now;
}

void DrawBar(const Canvas& c, const Column& column, float content) {
    const Bar bar(column, content);
    if (bar.most <= 0) return;
    const float fade = column.stays ? 1 : 1 - motion::barFade.curve(unit((c.Get(Still(column)) - motion::barStays) / motion::barFade.seconds));
    if (column.stays) c.Fill(bar.way, hex(0x141518), bar.way.w / 2);
    // beyond an end the bar leaves its way, so it seems shorter
    const Box b = bar.At(c.Get(Last(column)));
    const float top = std::max(b.y, bar.way.y), end = std::min(b.Bottom(), bar.way.Bottom());
    c.Fill({b.x, top, b.w, end - top}, alpha(column.stays ? hex(0x1B1C20) : hex(0x898A8D), fade), b.w / 2);
}

// how far a push from the side has moved the content; only the column that was under the pointer gives way
static float Aside(const Canvas& c, const Column& column) {
    static ImGuiID pushed = 0;
    if (ImGui::GetIO().MouseWheelH != 0 && c.Hot(column.view)) pushed = column.id;
    return pushed == column.id ? Pulled(c, column.view) : 0;
}

void DrawCards(const Canvas& c, const Column& column, std::vector<Card>& cards, const std::optional<float>& at) {
    float all = -cardGap;
    for (const Card& card : cards) all += CardHeight(card) + cardGap;
    const float offset = Scrolled(c, column, all, at);
    const Box& view = column.view;
    const Clip k(c, view);
    const float x = view.x + Aside(c, column);
    float y = cardsTop - offset;
    for (Card& card : cards) {
        const float h = CardHeight(card);
        if (y + h > view.y && y < view.Bottom()) DrawCard(k.At(x, y), card, view.w);
        y += h + cardGap;
    }
    DrawBar(c, column, all);
}

namespace {
Column Side(const char* name, const char* part, bool right) {
    const float x = right ? rightColumn : leftColumn;
    return {ImHashStr(part, 0, ImHashStr(name)), {x, viewTop, columnW, scrollH}, {x + (right ? barRight : barLeft), viewTop + barInset - .35f, barW, viewH - 2 * barInset}};
}
bool Holds(const std::string& text, const std::string& words) {
    const auto same = [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b)); };
    return std::search(text.begin(), text.end(), words.begin(), words.end(), same) != text.end();
}
} // namespace

void DrawSettings(const Canvas& c, Page& page, const std::optional<float> at[2]) {
    DrawCards(c, Side(page.name, "left", false), page.left, at[0]);
    DrawCards(c, Side(page.name, "right", true), page.right, at[1]);
}

void DrawResults(const Canvas& c, std::vector<Page>& pages, const std::string& words) {
    constexpr float caption = 30;
    struct Found { const Page* page; Card rows; };
    std::vector<Found> found[2];
    float all[2]{};
    for (Page& page : pages) {
        Card rows;
        for (auto* cards : {&page.left, &page.right})
            for (Card& card : *cards) for (Row& r : card) if (Holds(r.title, words) || Holds(r.note, words) || Holds(page.name, words)) rows.push_back(r);
        if (rows.empty()) continue;
        const int k = all[1] < all[0];                          // the shorter column takes it
        all[k] += caption + CardHeight(rows) + cardGap;
        found[k].push_back({&page, std::move(rows)});
    }
    if (found[0].empty()) {
        const float x = (leftColumn + rightColumn + columnW) / 2, y = viewTop + viewH / 2;
        c.Text(x, y - 9, "No results", tone::text, fRow, .5f);
        c.Text(x, y + 9, "No setting has \"" + words + "\" in its name", tone::note, fNote, .5f);
    }
    for (int k = 0; k < 2; k++) {
        const Column column = Side("results", k ? "right" : "left", k == 1);
        const float offset = Scrolled(c, column, all[k], {});
        const Clip clip(c, column.view);
        float y = cardsTop - offset;
        for (Found& f : found[k]) {
            Icon(clip, column.view.x + rowText + 7, y + caption / 2, *f.page->icon, tone::icon, 13);
            clip.Text(column.view.x + rowText + 20, y + caption / 2, f.page->name, tone::rest, fNote);
            DrawCard(clip.At(column.view.x, y + caption), f.rows, columnW);
            y += caption + CardHeight(f.rows) + cardGap;
        }
        DrawBar(c, column, all[k]);
    }
}

int Active(const State& s, const std::vector<Page>& pages) {
    const Layers& l = s.layers;
    int n = s.weaponOn + l.on + l.texture + l.material + l.chams + l.trail + s.particles.on + std::popcount(s.particles.kinds) + (s.ambience >= 0);
    for (const Page& p : pages)
        for (const auto* cards : {&p.left, &p.right}) for (const Card& card : *cards) for (const Row& r : card) n += r.kind == Row::Toggle && *r.on;
    return n;
}
} // namespace reztools
