#pragma once
#include "motion.hpp"
#include "theme.hpp"

// Text roles, colours and motion of the panels: the profile with its popover, the Marketplace, the settings beside the weapon
// and the Skin Changer.
namespace reztools {
enum PanelFace {
    pUser = 64, pUserNote,                                                      // the block at the foot of the sidebar
    pName, pNote, pStat, pStatNote, pLine, pItem, pItemBold, pLook, pPart, pPartOn,     // popover and sub menus: they keep their size at every menu scale
    pMarket, pTag, pOffer, pAuthor, pInstall,                                   // Marketplace, the same
    pWeapon, pBannerNote, pBanner, pSection, pLabel, pValue, pButton, pUpload, pMaterial, pParticle,
    pPage, pCrumb, pSearch, pSort, pSorted,                                     // Skin Changer
};

namespace paper {                                                               // colours of the popover
inline constexpr ImU32 tint = hex(0x151518, .92f), line = hex(0x212225), box = hex(0x16171C), track = hex(0x141318), pill = hex(0x222126);
inline constexpr ImU32 text = white, icon = hex(0xEBEBED), note = hex(0x7F7F82), caption = hex(0x747479), off = hex(0x7A787E), muted = hex(0x6B6A6D);
inline constexpr ImU32 leave = hex(0xB2303B);
inline constexpr float shade = .79f;                                            // of a line under the pointer
} // namespace paper

namespace motion {                                                              // of the popover, seconds
inline constexpr float panelFade = .15f, panelFrom = .04f;                      // evenly; it begins smaller by this and swings to its size
inline constexpr float panelRate = 8.64f, panelTurn = 13.12f;                   // stiffness 246.7, damping 17.3 as rate and angular speed
inline constexpr float restFirst = .375f, restNext = .229f, restBig = .275f;    // the pointer rests until a sub menu opens, until the next one, until the Marketplace
inline constexpr float restShop = 1.25f;                                        // the Marketplace gives way to another line only after this long
inline constexpr float justNow = .3f, leaveAfter = .64f, never = 1e9f;          // a closed sub menu and a left line count this long; a panel closes after the pointer has left it
inline constexpr Way fold{.25f, ease::inOut};                                   // a box of the weapon column
inline constexpr float unfoldFrom = 37, unfoldFade = 2.2f;                      // its body comes from this far above; the opacity is this power of the way
inline constexpr Way pullBack{.3f, ease::css};                                      // of a column that was pushed sideways
inline constexpr float pushStep = 12, pushMost = 30;                            // px: for one notch, as far as it goes
inline constexpr float mark = .165f;                                            // the mark of a chosen tile fades in
inline constexpr float leading = 1.126f, installing = 1.163f, installed = 1.93f, loaded = 2.6f;       // after "Install": the page changes, the button too, the popover closes, all is there
} // namespace motion
} // namespace reztools
