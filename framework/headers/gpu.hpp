#pragma once
#include "renderer.hpp"
#include <d3d11.h>
#include <dcomp.h>
#include <dxgi1_3.h>
#include <wrl/client.h>
#include <filesystem>
#include <map>
#include <memory>
#include <span>

// Direct3D 11 behind rez::Renderer. The picture is drawn into a 16-bit target and dithered down to the window, so dark
// gradients stay free of steps; layers, the glass blur and the effect shaders work on the same kind of target.
namespace rez {
template <class T> using Ptr = Microsoft::WRL::ComPtr<T>;

struct Target {
    Ptr<ID3D11Texture2D> texture;
    Ptr<ID3D11RenderTargetView> view;
    Ptr<ID3D11ShaderResourceView> picture;
    UINT w = 0, h = 0;
};

struct Gpu final : Renderer {
    Ptr<ID3D11Device> device;
    Ptr<ID3D11DeviceContext> context;
    UINT width = 0, height = 0;
    double seconds = 0;                 // the clock the effects see
    int frame = 0;
    std::string error;                  // the last message of the shader compiler

    ~Gpu();
    bool Create();
    bool Attach(HWND window);           // draws to a transparent window through DirectComposition
    bool Offscreen(UINT w, UINT h);     // draws to a picture in memory
    bool Resize(UINT w, UINT h);
    bool Wait() const;                  // until the window takes the next picture
    void Render(ImDrawData* data);
    bool Present();
    bool Read(std::vector<uint8_t>& bgra);      // the finished picture, 4 bytes a pixel, straight colours over black
    // body: "float4 effect(Px i) { ... }" returning premultiplied colour (`common` in gpu.cpp says what it can use)
    bool AddShader(const char* name, std::string_view body);
    ImTextureID Load(std::span<const std::byte> file, int* w = nullptr, int* h = nullptr);     // PNG or JPEG
    bool MakeTarget(Target& t, UINT w, UINT h, DXGI_FORMAT format = DXGI_FORMAT_R16G16B16A16_FLOAT);
    bool Compile(std::string_view source, const char* entry, const char* model, Ptr<ID3DBlob>& code);
    static ID3D11ShaderResourceView* View(ImTextureID t) { return reinterpret_cast<ID3D11ShaderResourceView*>(t); }

    int Shader(const char* name) override;
    void Draw(ImDrawList* dl, const Quad& quad) override;
    void Snapshot(ImDrawList* dl, float radius) override;
    void Begin(ImDrawList* dl) override;
    void End(ImDrawList* dl, const LayerStyle& style) override;
    void Mix(ImDrawList* dl, Blend blend) override;
    ImTextureID Create(int w, int h, const void* rgba, bool mips = false) override;
    void Update(ImTextureID texture, int x, int y, int w, int h, const void* rgba) override;

private:
    struct Constants { float box[4], look[4], screen[4], pointer[4], p[96]; };
    Ptr<IDXGISwapChain> swap;
    Ptr<IDCompositionDevice> compositor;
    Ptr<IDCompositionTarget> surface;
    Ptr<IDCompositionVisual> visual;
    HANDLE ready = nullptr;
    Target window, picture, blurred[4];
    std::vector<std::unique_ptr<Target>> layers;
    std::vector<Target*> stack;         // the layers that are open while the draw data is worked through
    Ptr<ID3D11Texture2D> staging;
    Ptr<ID3D11VertexShader> vertex;
    std::vector<Ptr<ID3D11PixelShader>> shaders;
    std::map<std::string, int, std::less<>> names;
    std::vector<Ptr<ID3D11ShaderResourceView>> textures;
    Ptr<ID3D11Buffer> constants;
    Ptr<ID3D11SamplerState> samplers[3];
    Ptr<ID3D11RasterizerState> scissor, plain;
    Ptr<ID3D11BlendState> over, copy, cut, add;
    Ptr<ID3D11DepthStencilState> flat;
    bool Setup();
    Target& Now() { return stack.empty() ? picture : *stack.back(); }
    void Pass(Target& to, int shader, ID3D11ShaderResourceView* const (&in)[4], const Constants& c, bool blend, const ImVec4* clip);
    void Blur(float radius);
    static void OnQuad(const ImDrawList*, const ImDrawCmd*);
    static void OnSnapshot(const ImDrawList*, const ImDrawCmd*);
    static void OnBegin(const ImDrawList*, const ImDrawCmd*);
    static void OnEnd(const ImDrawList*, const ImDrawCmd*);
    static void OnMix(const ImDrawList*, const ImDrawCmd*);
};
} // namespace rez
