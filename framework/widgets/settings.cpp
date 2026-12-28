#include "../settings/layout.hpp"
#include "../settings/motion.hpp"
#include "../headers/rows.hpp"

namespace reztools {
// The window behind a gear: the same rows as on the page at four fifths of their size, on a rim of glass
void OpenSettings(const Canvas& c, ImGuiID id, float x, float y, Row row) {
    static constexpr float card = 254.9f, side = 5.5f, top = 4.2f, bottom = 5, most = 6;
    Box gear{x, y, 0, 0};
    const Canvas k = Ground(c, gear);
    float all = 0;
    for (const Row& r : row.more) all += RowHeight(r) * smallScale;
    const float view = std::min(all, layout::rowH * smallScale * most), w = card + 2 * side, h = view + top + bottom;
    auto rows = std::make_shared<Card>(std::move(row.more));
    Put(k, id, gear, gear.x + 10.4f, {w, h}, 20.7f, 20.7f, [=](Canvas& p, Popup& me) {
        p.ctx->gpu->Snapshot(p.dl, 15 * p.z);
        const LayerStyle way = Entrance(me, {w, h});
        p.Begin();
        const Box inner{side, top, card, view};
        Quad q = p.Make({0, 0, w, h}, 8, p.ctx->gpu->Shader("rim"));
        p.Effect(q.Set(0, side * p.z, top * p.z, (side + card) * p.z, (top + view) * p.z).Set(1, tone::card).Set(2, 5 * p.z, 14 * p.z, .3f, .011f));
        {
            const Clip v(p, inner);
            const float down = all > view + 1 ? v.Scroll(v.Id("rows"), inner, all, motion::notch) : 0;
            DrawRows(v.At(side, top - down).Scaled(smallScale), *rows, card / smallScale, smallFaces);
        }
        p.End(way);
    });
}
} // namespace reztools
