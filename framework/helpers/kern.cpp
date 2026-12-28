#include "../headers/kern.hpp"
#pragma warning(push, 0)
#pragma warning(disable : 4505 5262)
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "imstb_truetype.h"
#pragma warning(pop)

namespace rez {
struct Kern::Font { stbtt_fontinfo info{}; float em = 0; };
Kern::~Kern() = default;
std::shared_ptr<Kern> Kern::Open(std::span<const std::byte> file) {
    auto k = std::make_shared<Kern>();
    k->font = std::make_unique<Font>();
    const auto* data = reinterpret_cast<const unsigned char*>(file.data());
    if (file.size() < 100 || !stbtt_InitFont(&k->font->info, data, stbtt_GetFontOffsetForIndex(data, 0))) return nullptr;
    k->font->em = stbtt_ScaleForMappingEmToPixels(&k->font->info, 1);
    return k;
}
float Kern::Pair(unsigned a, unsigned b) const {
    const auto key = (unsigned long long)a << 32 | b;
    if (const auto it = known.find(key); it != known.end()) return it->second;
    return known[key] = float(stbtt_GetCodepointKernAdvance(&font->info, int(a), int(b))) * font->em;
}
} // namespace rez
