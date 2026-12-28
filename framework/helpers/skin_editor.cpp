#include "../headers/skins.hpp"
#include "../settings/layout.hpp"
#include "../settings/motion.hpp"
#include "../settings/panels.hpp"
#include "../headers/pages.hpp"
#include "../headers/panels.hpp"
#include "../headers/icons.hpp"
#include "../headers/popups.hpp"
#include "../headers/tiles.hpp"
#include <algorithm>

namespace reztools {
namespace {
// Measures from the upper left corner of the page
constexpr int weaponsPerRow = 5, cardsPerRow = 4;
constexpr float weaponsY = 114.25f, weaponPitch = 80.95f, cardPitch = 102.65f;
constexpr ImVec2 stepBack{6.3f, 81.3f}, stepOn{391.2f, 81.3f};
constexpr const char* orders[]{"Popular", "Rarity", "Name"};
constexpr Shape chevronLeft{24, 24, {{"M15.82 3.48 L8.18 12 L15.82 20.52", 2.37f}}};         // icon::chevronRightNav the other way round

Box CategoryBox(int i) { return {22 + 51.55f * float(i), 57.5f, 45.8f, 46.3f}; }
Box WeaponBox(int i) { return {-.1f + 81.05f * float(i % weaponsPerRow), weaponsY + weaponPitch * float(i / weaponsPerRow), 75, 75}; }
Box CardBox(float top, int i) { return {-.15f + 102.65f * float(i % cardsPerRow), top + cardPitch * float(i / cardsPerRow), 91.1f, 91.1f}; }

// The 1 of the original takes more room than the one of our font
void WeaponName(const Canvas& c, float x, float y, std::string_view name) {
    while (!name.empty()) {
        const bool one = name[0] == '1';
        const size_t part = one ? 1 : std::min(name.find('1'), name.size());
        if (one) x += .8f;
        x += c.Text(x, y, name.substr(0, part), white, pCrumb) + (one ? .7f : 0), name.remove_prefix(part);
    }
}

const std::vector<Weapon>& Weapons(const State& state) { return Arsenal()[size_t(state.category)].weapons; }

// what stands below the weapons depends on how many there are
struct Below { float search, cards, end; std::vector<int> found; };
Below Measure(const State& state) {
    const auto rows = [](size_t count, int perRow) { return float((int(count) + perRow - 1) / perRow); };
    const auto& all = Finishes();
    Below b;
    b.search = weaponsY + weaponPitch * rows(Weapons(state).size(), weaponsPerRow) + 12.35f, b.cards = b.search + 42.7f;
    for (int i = 0; i < int(all.size()); i++)
        if (state.words.empty() || ImStristr(all[size_t(i)].name, nullptr, state.words.c_str(), nullptr)) b.found.push_back(i);
    if (state.order > 0) std::stable_sort(b.found.begin(), b.found.end(), [&](int l, int r) {
        const Finish &a = all[size_t(l)], &z = all[size_t(r)];
        return state.order == 1 ? a.rarity < z.rarity : std::string_view(a.name) < z.name;
    });
    b.end = b.cards + cardPitch * std::max(1.f, rows(b.found.size(), cardsPerRow));
    return b;
}

void Search(const Canvas& c, float y, State& state) {
    const Box field{.5f, y, 258.4f, 31.8f}, sort{270.5f, y, 126.2f, 31.8f};
    const float middle = field.Center().y, words = middle - 1.9f;
    c.Fill(field, tone::card, 8);
    Icon(c, 18.6f, middle - .2f, icon::search, hex(0x898A8D), 15);
    if (!state.words.empty()) {
        const Box cross = Box::Around({field.Right() - 17, middle}, 24, 24);
        c.Glide(true, true).Symbol(cross.Center().x, middle, icon::plus, c.Hot(cross) ? tone::text : tone::rest, 13, 1, 45);
        if (c.Click(c.Id("clear"), cross)) state.words.clear();
    }
    c.Field(c.Id("words"), {35.2f, words - 12, 190, 24}, state.words, "Search skins", white, hex(0xBEBFC2), pSearch, ImGuiInputTextFlags_EscapeClearsAll, 20);

    const bool open = c.IsOpen(c.Id("orders"));
    c.Fill(sort, tone::card, 8);
    c.Text(278.6f, words, "Sort:", hex(0x87888B), pSort);
    c.Text(313.7f, words, orders[state.order], white, pSorted);
    Icon(c, 379.6f, middle, open ? icon::chevronUp : icon::chevronDown, white, 13.3f, 1.35f);
    if (c.Click(c.Id("sort"), sort)) OpenList(c, c.Id("orders"), sort, {std::begin(orders), std::end(orders)}, state.order, [s = &state](int i) { s->order = i; });
}
} // namespace

void SkinChanger(const Canvas& c, Box view, State& state, bool& back) {
    const auto& arsenal = Arsenal();
    const auto& finishes = Finishes();
    const int count = int(arsenal.size());
    state.category = std::clamp(state.category, 0, count - 1);
    Below below = Measure(state);
    const Column column{c.Id("page"), view, {view.x + layout::barLeft, view.y + layout::barInset, layout::barW, view.h - 2 * layout::barInset}};
    const float offset = Scrolled(c, column, below.end);
    const Clip clip(c, view);
    const float left = view.x + Pulled(c, view);
    Canvas k = clip.At(left, view.y - offset);

    // The clicks come first: all that follows from a choice is seen in the same frame
    const int was = state.category;
    const auto clicked = [&k](ImGuiID id, Box b) { Point(k, b); return k.Click(id, b); };
    for (int i = 0; i < count; i++) if (clicked(k.Id("category", i), CategoryBox(i))) state.category = i;
    if (k.Click(k.Id("back a step"), Box::Around(stepBack, 24, 40))) state.category = (state.category + count - 1) % count;
    if (k.Click(k.Id("on a step"), Box::Around(stepOn, 24, 40))) state.category = (state.category + 1) % count;
    if (state.category != was) {
        state.weapon = 0, below = Measure(state);
        c.ScrollTo(column.id, 0), k = clip.At(left, view.y);
    }
    const auto& weapons = Weapons(state);
    state.weapon = std::clamp(state.weapon, 0, int(weapons.size()) - 1);
    for (int i = 0; i < int(weapons.size()); i++) if (clicked(k.Id("weapon", i), WeaponBox(i))) state.weapon = i;
    int& chosen = state.Dress(state.category, state.weapon);
    int under = -1;
    for (int i = 0; i < int(below.found.size()); i++) {
        const Box card = CardBox(below.cards, i);
        const int finish = below.found[size_t(i)];
        if (k.Hot(card)) under = i;
        // the one that is worn is taken off
        if (clicked(k.Id("card", finish), card)) chosen = chosen == finish ? -1 : finish, state.worn = {state.category, state.weapon, chosen};
    }

    state.skin = chosen;

    Icon(k, 8.9f, 13.3f, icon::arrowLeft, white, 15);
    if (k.Click(k.Id("back"), Box::Around({8.9f, 13.3f}, 26, 26))) back = true;
    k.Text(32.2f, 11.95f, "Skin Changer", white, pPage);
    const float x = k.Text(0, 37.55f, arsenal[size_t(state.category)].name, hex(0xA5A5A7), pCrumb);
    WeaponName(k, x, 37.55f, std::string(" / ") + weapons[size_t(state.weapon)].name);
    Icon(k, stepBack.x, stepBack.y, chevronLeft, white, 15);
    Icon(k, stepOn.x, stepOn.y, icon::chevronRightNav, white, 15);
    for (int i = 0; i < count; i++) CategoryTile(k, k.Id("plate", i), CategoryBox(i), arsenal[size_t(i)], i == state.category);
    for (int i = 0; i < int(weapons.size()); i++) WeaponTile(k, WeaponBox(i), weapons[size_t(i)], i == state.weapon);
    Search(k, below.search, state);
    for (int i = 0; i < int(below.found.size()); i++) {
        const int finish = below.found[size_t(i)];
        SkinCard(k, CardBox(below.cards, i), weapons[size_t(state.weapon)], finishes[size_t(finish)], finish == chosen);
    }
    if (below.found.empty()) k.Text(200, below.cards + 40, "No skins found", tone::note, pSearch, .5f);

    // the cards tell their names only to a pointer that rests on them
    const ImGuiID rest = k.Id("rest"), last = k.Id("last");
    k.Set(rest, under >= 0 && float(under) == k.Get(last, -1) ? k.Get(rest) + c.ctx->dt : 0), k.Set(last, float(under));
    if (k.Get(rest) > motion::tipWait) {
        const Box card = CardBox(below.cards, under);
        Hint(k, k.Id("name", under), {card.Center().x, card.y}, finishes[size_t(below.found[size_t(under)])].name);
    }
}
} // namespace reztools
