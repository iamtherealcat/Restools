#include "skins.hpp"
#include "silhouettes.hpp"

namespace reztools {
const std::vector<Category>& Arsenal() {
    namespace o = outline;
    static const std::vector<Category> all{
        {"SMGs", &o::barSmgs, {{"MP9", &o::mp9, &o::mp9Picture}, {"MAC-10", &o::mac10}, {"MP7", &o::mp7}, {"MP5-SD", &o::mp5Sd}, {"UMP-45", &o::ump45}, {"P90", &o::p90}, {"PP-Bizon", &o::ppBizon}}},
        {"Pistols", &o::barPistols, {{"Glock-18", &o::glock}, {"USP-S", &o::uspS}, {"P2000", &o::p2000}, {"P250", &o::p250}, {"Five-SeveN", &o::fiveSeven}, {"Tec-9", &o::tec9}, {"CZ75-Auto", &o::cz75Auto},
                                     {"Dual Berettas", &o::dualBerettas}, {"Desert Eagle", &o::desertEagle}, {"R8 Revolver", &o::r8Revolver}}},
        {"Rifles", &o::barRifles, {{"AK-47", &o::ak47}, {"M4A1-S", &o::m4a1S}, {"M4A4", &o::m4a4}, {"SG 553", &o::sg553}, {"AUG", &o::aug}, {"FAMAS", &o::famas}, {"Galil AR", &o::galilAr}}},
        {"Snipers", &o::barSnipers, {{"AWP", &o::awp}, {"SSG 08", &o::ssg08}, {"SCAR-20", &o::scar20}, {"G3SG1", &o::g3sg1}}},
        {"Shotguns", &o::barShotguns, {{"Nova", &o::nova}, {"XM1014", &o::xm1014}, {"MAG-7", &o::mag7}, {"Sawed-Off", &o::sawedOff}}},
        {"Machine Guns", &o::barMachineGuns, {{"Negev", &o::negev, nullptr, .1f, .5f}, {"M249", &o::m249}}},
        {"Knives", &o::barKnives, {{"Karambit", &o::karambit}, {"Butterfly", &o::knife2}, {"Bayonet", &o::bayonet}, {"M9 Bayonet", &o::m9Bayonet}, {"Talon", &o::talon}, {"Skeleton", &o::knife6}, {"Flip", &o::flip},
                                   {"Gut", &o::gut}, {"Huntsman", &o::huntsman}, {"Falchion", &o::knife10}, {"Bowie", &o::bowie}, {"Shadow Daggers", &o::shadowDaggers}, {"Navaja", &o::knife13}, {"Stiletto", &o::stiletto},
                                   {"Classic", &o::knife15}, {"Paracord", &o::knife16}, {"Survival", &o::knife17}, {"Ursus", &o::knife18}, {"Nomad", &o::knife19}, {"Kukri", &o::knife20}}}};
    return all;
}

RarityTone ToneOf(Rarity r) {
    static constexpr RarityTone tones[]{{hex(0xC93A58), hex(0x441A24), hex(0xC6405E), hex(0xA33046)}, {hex(0x652BAE), hex(0x311C52), hex(0x763BD6), hex(0x522590)},
                                        {hex(0x6A2278), hex(0x241728), hex(0x9A40B1), hex(0x571E62)}, {hex(0x323235), hex(0x1F1E21), hex(0x3F3E41), hex(0x302F34)}};
    return tones[int(r)];
}

const std::vector<Finish>& Finishes() {
    static const std::vector<Finish> all{
        {"MIDNIGHT", Rarity::Red, Work::Cracks, hex(0xE4E8EA, .28f)},
        {"ULTRAVIOLET", Rarity::Violet, Work::Spot, hex(0xFFFDFF), 1, {}, hex(0x9459EC), hex(0x5C32C2)},
        {"CLUB STRIPES", Rarity::Purple, Work::Stripes, hex(0xF5F0F5), 1, {hex(0x3C7A45), hex(0xC4A550), hex(0xDE7480)}},
        {"GOLD FANG", Rarity::Red, Work::Fangs, hex(0xEBD27A), 1.25f},
        {"FROST VEIL", Rarity::Violet, Work::Cracks, hex(0xDDE6EA, .55f)},
        {"ACID FANG", Rarity::Purple, Work::Fangs, hex(0xBCF57C), 1.3f},
        {"SMOKED GLASS", Rarity::Violet, Work::Spot, hex(0xF6DEFF), 1, {}, hex(0x725D8A, .95f), hex(0x452E67, .95f)},
        {"AMBER STRIPES", Rarity::Purple, Work::Stripes, hex(0xF5924D), 1, {hex(0x935636), hex(0x985936), hex(0xA25E37)}},
        {"WHITE FANG", Rarity::Grey, Work::Fangs, hex(0xF1F0F3), 1.4f, {}, hex(0x282828), hex(0x050505)},
        {"GRAPHITE", Rarity::Grey, Work::Cracks, hex(0xC9CACD, .75f), 1, {}, hex(0x303033), hex(0x0F0F11)},
        {"SLATE", Rarity::Grey, Work::Cracks, hex(0xC9CACD, .6f), 1, {}, hex(0x2A2A2C), hex(0x070708)}};
    return all;
}
const Finish& FinishOf(int skin) {
    static const Finish plain{"Default", Rarity::Grey, Work::Plain};
    const auto& all = Finishes();
    return skin >= 0 && skin < int(all.size()) ? all[size_t(skin)] : plain;
}
} // namespace reztools
