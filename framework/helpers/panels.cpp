#include "../headers/panels.hpp"
#include "../settings/sharp.hpp"
#include "../data/ids.h"
#include "../data/panels_ids.h"
#include "../headers/tiles.hpp"

namespace reztools {
bool StartPanels(Gpu& gpu) {
    avatar = gpu.Load(Resource(PANEL_AVATAR));
    return avatar && gpu.AddShader("sheet", ResourceText(PANEL_SHEET)) && gpu.AddShader("offer", ResourceText(PANEL_OFFER)) && StartTiles(gpu);
}

void PanelFonts(FontSet& f) {
    // InterText holds the letter widths of the original; what is left of the measured spacing is the track
    const auto add = [&](int face, int file, float size, float spacing, float at = 0) {
        f.Add(face, file, size, spacing - .0085f * size, 0, at);
        Sharpen(f, face, at);
    };
    add(pUser, FONT_650, 16.35f, -.25f);
    add(pUserNote, FONT_500, 11.2f, .36f);
    const float own = f.stage;                                                  // the popover does not follow the menu scale
    add(pName, FONT_650, 16.3f, -.24f, own);
    add(pNote, FONT_450, 9.55f, .13f, own);
    add(pStat, FONT_700, 10.8f, .25f, own);
    add(pStatNote, FONT_450, 7.5f, .23f, own);
    add(pLine, FONT_500, 12, -.22f, own);
    add(pItem, FONT_550, 10.2f, 0, own);
    add(pItemBold, FONT_700, 10.1f, .07f, own);
    add(pLook, FONT_500, 10.6f, .04f, own);
    add(pPart, FONT_600, 9.5f, 0, own);
    add(pPartOn, FONT_700, 9.5f, 0, own);
    add(pMarket, FONT_700, 11.4f, .24f, own);
    add(pTag, FONT_700, 6.25f, .59f, own);
    add(pOffer, FONT_650, 10.5f, -.02f, own);
    add(pAuthor, FONT_550, 7.45f, .18f, own);
    add(pInstall, FONT_650, 8.5f, .21f, own);
    add(pWeapon, FONT_600, 14.4f, .55f);
    add(pBannerNote, FONT_550, 12.05f, .25f);
    add(pBanner, FONT_600, 15.45f, .06f);
    add(pSection, FONT_500, 14.9f, .08f);
    add(pLabel, FONT_500, 15, .04f);
    add(pValue, FONT_450, 13.25f, -.24f);
    add(pButton, FONT_600, 15, .22f);
    add(pUpload, FONT_600, 10.8f, .2f);
    add(pMaterial, FONT_550, 9.55f, .07f);
    add(pParticle, FONT_500, 10.4f, -.05f);
    add(pPage, FONT_600, 15.35f, -.05f);
    add(pCrumb, FONT_550, 13.2f, 0);
    add(pSearch, FONT_500, 13.15f, .1f);
    add(pSort, FONT_450, 13.1f, .2f);
    add(pSorted, FONT_550, 13.1f, .13f);
}

// A touch pad or a wheel that is tilted pushes a column sideways: it gives way a little and swings back into its place
float Pulled(const Canvas& c, Box view) {
    pull.since += c.ctx->dt;
    const auto now = [] { return pull.way * (1 - motion::pullBack.curve(unit(pull.since / motion::pullBack.seconds))); };
    if (const float push = ImGui::GetIO().MouseWheelH; push != 0 && c.Hot(view))
        pull.way = now() + push * motion::pushStep * (1 - std::abs(now()) / motion::pushMost), pull.since = 0;
    return now();
}

bool PanelCommand(const std::vector<std::string>& w, State& state) {
    if (w.size() < 3 || w[0] != "panel") return false;
    const auto number = [&](size_t i) { return i < w.size() ? float(std::atof(w[i].c_str())) : 0.f; };
    if (w[1] == "since") state.user.since = number(2);                          // seconds in the menu
    else if (w[1] == "pull") pull = {number(2), number(3)};                     // the way, seconds since the push
    else return false;
    return true;
}
} // namespace reztools
