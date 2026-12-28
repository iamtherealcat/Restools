#pragma once
#include <cstddef>
#include <memory>
#include <span>
#include <unordered_map>

// Pair kerning of a TrueType font, which Dear ImGui leaves out. Texts of the menus get the widths a browser gives them.
namespace rez {
class Kern {
public:
    static std::shared_ptr<Kern> Open(std::span<const std::byte> file);     // the bytes must stay where they are
    ~Kern();
    float Pair(unsigned left, unsigned right) const;                        // in parts of the em
private:
    struct Font;
    std::unique_ptr<Font> font;
    mutable std::unordered_map<unsigned long long, float> known;
};
} // namespace rez
