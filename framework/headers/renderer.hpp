#pragma once
#include "base.hpp"

// What the drawing code may ask of the graphics side. The menus know nothing else of Direct3D, so they can run inside
// another program that implements this interface (framework/helpers/gpu.cpp is the one of the standalone programs).
namespace rez {
// A pixel shader on a rectangle. Everything is in pixels of the target; `p` reaches the shader as float4 p[24].
struct Quad {
    ImVec2 a{}, b{};
    float radius = 0, opacity = 1;
    int shader = -1;
    ImTextureID texture[3]{};
    float p[96]{};
    Quad& Set(int row, float x, float y = 0, float z = 0, float w = 0) {
        float* v = p + row * 4;
        v[0] = x, v[1] = y, v[2] = z, v[3] = w;
        return *this;
    }
    Quad& Set(int row, ImU32 c) {
        const ImVec4 v = ImGui::ColorConvertU32ToFloat4(c);
        return Set(row, v.x, v.y, v.z, v.w);
    }
};
// How a finished layer is laid over the picture (pixels)
struct LayerStyle {
    Box box{};                          // the part of the layer that is used, with rounded corners
    float radius = 0, opacity = 1, blur = 0, scale = 1;
    ImVec2 pivot{}, shift{};            // the point that stays in place while it is scaled; a movement
    float left = 0, top = 0, right = 0, bottom = 0;     // soft edges inside the box
    bool plane = false;                 // seen in perspective: the box is laid into the four corners (upper left, clockwise)
    ImVec2 corner[4]{};
};
// How drawing meets what is there: covers it, takes its own area out of it, adds its light (the opacity below stays)
enum class Blend { Over, Cut, Add };
struct Renderer {
    virtual ~Renderer() = default;
    virtual int Shader(const char* name) = 0;           // -1: not there
    virtual void Draw(ImDrawList* dl, const Quad& quad) = 0;
    // keeps a blurred copy of what is drawn so far for Canvas::Glass
    virtual void Snapshot(ImDrawList* dl, float radius) = 0;
    // everything between Begin and End goes to a picture of its own, End lays it over the rest
    virtual void Begin(ImDrawList* dl) = 0;
    virtual void End(ImDrawList* dl, const LayerStyle& style) = 0;
    virtual void Mix(ImDrawList* dl, Blend blend) = 0;  // for all that is drawn until the next call
    virtual ImTextureID Create(int w, int h, const void* rgba, bool mips = false) = 0;
    virtual void Update(ImTextureID texture, int x, int y, int w, int h, const void* rgba) = 0;
};
} // namespace rez
