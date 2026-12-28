#include "headers/host.hpp"
#include "data/ids.h"
#include "headers/menu.hpp"
#include "headers/panels.hpp"
#include "headers/popups.hpp"
#include <windows.h>

namespace reztools {
struct Program final : App {
    Menu menu;
    const wchar_t* Title() const override { return L"Reztools"; }
    float TextScale() const override { return menu.Scale(); }
    void Fonts(FontSet& f) override {
        f.gamma = .8f;
        ShellFonts(f);
        PanelFonts(f);
        PreviewFonts(f);
    }
    bool Start(Gpu& gpu, Context& ctx) override {
        const struct { const char* name; int id; } shaders[]{{"accent", SHADER_ACCENT}, {"switch", SHADER_SWITCH}, {"paint", SHADER_PAINT}, {"rim", SHADER_RIM}};
        for (const auto& s : shaders) if (!gpu.AddShader(s.name, ResourceText(s.id))) return false;
        lookAt = [&gpu](ImVec2 at, Color& color) {
            std::vector<uint8_t> picture;
            if (at.x < 0 || at.y < 0 || at.x >= float(gpu.width) || at.y >= float(gpu.height) || !gpu.Read(picture)) return;
            const uint8_t* p = &picture[(size_t(at.y) * gpu.width + size_t(at.x)) * 4];
            color.r = float(p[2]) / 255, color.g = float(p[1]) / 255, color.b = float(p[0]) / 255;
        };
        return StartPanels(gpu) && menu.preview.Start(gpu, ctx);
    }
    void Command(const std::vector<std::string>& words) override { menu.Command(words); }
    void Frame(Canvas& stage) override {
        menu.Draw(stage, played);
        close = menu.state.quit;
    }
    void Solid(std::vector<Box>& parts) override { parts.push_back(menu.window); }
};
} // namespace reztools

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int) {
    reztools::Program program;
    return rez::Main(instance, program);
}
