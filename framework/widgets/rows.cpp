#include "../headers/rows.hpp"
#include "../settings/layout.hpp"

namespace reztools {
using namespace layout;
float RowHeight(const Row& r) { return r.note.empty() ? rowH : noteH; }
float CardHeight(const Card& card) {
    float h = 0;
    for (const Row& r : card) h += RowHeight(r);
    return h;
}

static void DrawRow(const Canvas& c, Row& r, float w, float h, int faces) {
    const float y = h / 2, end = w - controlEnd;
    float room = end;                                                       // the title is cut hard where its control begins
    switch (r.kind) {
    case Row::Toggle:
        Switch(c, c.Id("switch"), end - (faces ? 1.75f : 0), y, *r.on);
        if (r.color) Swatch(c, c.Id("swatch"), end - 69.3f, y, *r.paint);
        if (!r.more.empty()) {
            const ImGuiID pop = c.Id("settings");
            if (Gear(c, c.Id("gear"), end - 68, y, c.IsOpen(pop))) OpenSettings(c, pop, end - 68, y, r);
        }
        room = end - (r.color || !r.more.empty() ? 82 : 50);
        break;
    case Row::Slide: {
        const float rail = end + .6f - railW;
        Slider(c, c.Id("slider"), rail, y, railW, *r.value, r.min, r.max, r.unit, faces);
        room = rail - ValueSpace(c, Amount(*r.value, r.unit), faces) - (faces ? 10.7f : 9);
        break;
    }
    case Row::Pick: {
        float slot = r.slot;
        if (slot <= 0) for (const auto& o : r.options) slot = std::max(slot, c.Width(o, fSegment + faces) + slotPad);
        const float all = slot * float(r.options.size());
        Selector(c, c.Id("pick"), {end + .7f - all, y - pickH / 2, all, pickH}, r.options, *r.choice, fSegment + faces);
        room = end - all - 8;
        break;
    }
    case Row::List:
    case Row::Tiles: {
        const ImGuiID pop = c.Id("list");
        const bool tiles = r.kind == Row::Tiles;                              // these stand a little further to the right
        const Box field{end + (tiles ? 2 : faces ? 0 : -.6f) - fieldW, y - fieldH / 2, fieldW, fieldH};
        const bool there = c.ctx->Find(pop) != nullptr;                       // the arrow turns back when the list is gone
        if (ListField(c, c.Id("field"), field, r.options, *r.choice, there, faces, tiles ? 9.6f : 11.6f, tiles ? 20.6f : 18.6f)) {
            if (tiles) OpenTiles(c, pop, field, r);
            else OpenList(c, pop, field, r.options, *r.choice, [own = r.own, choice = r.choice](int i) { *choice = i; });
        }
        room = field.x - 6;
    }
    }
    const bool plain = r.note.empty();
    const float up = y - (plain ? .95f : titleUp);
    const float wide = c.Width(r.title, fRow + faces);
    {
        const Clip k(c, {0, 0, std::max(room, rowText), h});
        k.Text(rowText, up, r.title, tone::text, fRow + faces);
        if (!plain) k.Text(rowText, y + noteDown, r.note, tone::note, fNote + faces);
    }
    if (!r.info.empty()) Info(c, c.Id("info"), rowText + wide, up + infoDown, r.info);
}

void DrawRows(const Canvas& c, Card& card, float w, int faces) {
    float y = 0;
    for (size_t i = 0; i < card.size(); i++) {
        const float h = RowHeight(card[i]);
        if (i) Rule(c, 0, y, w, tone::line, lineW);
        Canvas k = c.At(0, y);
        k.seed = card[i].key;                                               // the same on its page and among the results of a search
        DrawRow(k, card[i], w, h, faces);
        y += h;
    }
}
void DrawCard(const Canvas& c, Card& card, float w) {
    c.Fill({0, 0, w, CardHeight(card)}, tone::card, cardRound);
    DrawRows(c, card, w);
}
} // namespace reztools
