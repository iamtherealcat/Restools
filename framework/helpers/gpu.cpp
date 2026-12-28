#include "../headers/gpu.hpp"
#include "imgui_impl_dx11.h"
#include <d3dcompiler.h>
#include <wincodec.h>
#include <cstring>

namespace rez {
namespace {
// what every effect can use; kept in one place, the shader files of the menus only hold their own functions
constexpr std::string_view common = R"(
cbuffer Constants : register(b0) {
    float4 box;       // left, top, width, height of the rectangle in pixels
    float4 look;      // corner radius, opacity, seconds, frame
    float4 screen;    // width and height of the target, 1 / width, 1 / height
    float4 pointer;   // mouse in pixels
    float4 p[24];     // parameters
};
Texture2D tex0 : register(t0);
Texture2D tex1 : register(t1);
Texture2D tex2 : register(t2);
Texture2D backdrop : register(t3);          // the blurred picture of the last snapshot, premultiplied
SamplerState linearClamp : register(s0);
SamplerState linearWrap : register(s1);
SamplerState pointClamp : register(s2);
struct Px {
    float4 pos : SV_Position;               // pixels of the target
    float2 at : TEXCOORD0;                  // pixels from the corner of the rectangle
    float2 uv : TEXCOORD1;                  // 0 to 1 over the rectangle
};
// the distance to a rounded rectangle of this size whose corner is the origin, negative inside
// r below 0: the smooth corner of iOS and Figma, a superellipse that reaches up to 1.33 times the radius -r
float corner(float2 at, float2 size, float r) {
    bool even = r < 0;
    float most = min(size.x, size.y) * .5, own = min(-r, most);
    if (even) r = min(1.33 * own, most);
    float2 d = abs(at - size * .5) - size * .5 + r, o = max(d, 0);
    float far = length(o);
    if (even && o.x > 0 && o.y > 0) {
        float2 q = o / r;
        float n = 2 + 2.515 * (r / own - 1), l = pow(pow(q.x, n) + pow(q.y, n), 1 / n);
        far = r + (l - 1) * r / length(pow(q / l, n - 1));       // over its gradient, so the soft edge keeps its width
    }
    return far + min(max(d.x, d.y), 0) - r;
}
float hash(float2 v) {
    float3 q = frac(float3(v.xyx) * .1031);
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y) * q.z);
}
float2 hash2(float2 v) {
    float3 q = frac(float3(v.xyx) * float3(.1031, .1030, .0973));
    q += dot(q, q.yzx + 33.33);
    return frac((q.xx + q.yz) * q.zy);
}
float noise(float2 v) {                     // smooth value noise, 0 to 1
    float2 i = floor(v), f = frac(v);
    f = f * f * (3 - 2 * f);
    return lerp(lerp(hash(i), hash(i + float2(1, 0)), f.x), lerp(hash(i + float2(0, 1)), hash(i + 1), f.x), f.y);
}
float fbm(float2 v) {
    float s = 0, a = .5;
    [unroll] for (int k = 0; k < 5; k++) { s += a * noise(v); v = mul(float2x2(1.6, 1.2, -1.2, 1.6), v); a *= .5; }
    return s;
}
float grain(float2 pixel) { return frac(52.9829189 * frac(dot(floor(pixel), float2(.06711056, .00583715)))); }
Px vertex(uint id : SV_VertexID) {
    Px o;
    o.at = float2(id & 1, id >> 1) * (box.zw + 2) - 1;      // one pixel more on each side for the soft edge
    o.uv = o.at / box.zw;
    float2 q = box.xy + o.at;
    o.pos = float4(q.x * screen.z * 2 - 1, 1 - q.y * screen.w * 2, 0, 1);
    return o;
}
)";
constexpr std::string_view wrapper = R"(
float4 entry(Px i) : SV_Target { return effect(i) * (saturate(.5 - corner(i.at, box.zw, look.x)) * look.y); }
)";
constexpr std::string_view glass = R"(
float4 effect(Px i) {
    float4 b = backdrop.Sample(linearClamp, i.pos.xy * screen.zw);
    return float4(lerp(b.rgb, p[0].rgb, p[0].a), lerp(b.a, 1, p[0].a));
}
)";
// a premultiplied picture, as a scene leaves it. p0: left, top, right, bottom of the part that is shown, p1: tint
constexpr std::string_view show = R"(
float4 effect(Px i) { return tex0.Sample(linearClamp, lerp(p[0].xy, p[0].zw, i.uv)) * p[1]; }
)";
// the shadow of a rounded box as CSS draws it: blurred by a Gaussian, not visible under the box itself
// p0: colour, p1: the box that throws it (left, top, right, bottom in the rectangle), p2: its radius, sigma, radius of the box
// itself with its sign; p3: the box itself
constexpr std::string_view shadow = R"(
float2 cumulated(float2 x) {
    float2 s = sign(x), a = abs(x);
    float2 d = 1 + (.278393 + (.230389 + .078108 * (a * a)) * a) * a;
    d *= d;
    return s - s / (d * d);
}
float row(float x, float y, float sigma, float r, float2 h) {
    float d = min(h.y - r - abs(y), 0), c = h.x - r + sqrt(max(0, r * r - d * d));
    float2 i = .5 + .5 * cumulated((x + float2(-c, c)) * (.70710678 / sigma));
    return i.y - i.x;
}
float4 effect(Px i) {
    float2 h = (p[1].zw - p[1].xy) * .5, q = i.at - (p[1].xy + p[1].zw) * .5;
    float sigma = p[2].y, low = q.y - h.y, high = q.y + h.y;
    float from = clamp(-3 * sigma, low, high), to = clamp(3 * sigma, low, high), stride = (to - from) / 10, y = from + stride * .5, v = 0;
    [unroll] for (int k = 0; k < 10; k++, y += stride)
        v += row(q.x, q.y - y, sigma, p[2].x, h) * exp(-y * y / (2 * sigma * sigma)) * stride / (2.5066283 * sigma);
    float a = saturate(v) * saturate(.5 + corner(i.at - p[3].xy, p[3].zw - p[3].xy, p[2].z)) * p[0].a;
    return float4(p[0].rgb * a, a);
}
)";
// passes over a whole target: a plain copy, nine samples of a Gaussian along a step, the dithered way to 8 bits, a layer
constexpr std::string_view passes = R"(
float4 copy(Px i) : SV_Target { return tex0.Sample(linearClamp, i.pos.xy * screen.zw); }
float4 blur(Px i) : SV_Target {
    const float w[5] = { .2270270, .1945946, .1216216, .0540541, .0162162 };
    float2 uv = i.pos.xy * screen.zw;
    float4 c = tex0.Sample(linearClamp, uv) * w[0];
    [unroll] for (int k = 1; k < 5; k++)
        c += (tex0.Sample(linearClamp, uv + p[0].xy * k) + tex0.Sample(linearClamp, uv - p[0].xy * k)) * w[k];
    return c;
}
float4 finish(Px i) : SV_Target {
    float4 c = tex0.Load(int3(i.pos.xy, 0));
    float n = (grain(i.pos.xy) - .5) / 255;
    return float4(saturate(c.rgb + n * saturate(c.a * 255)), c.a);
}
// p0: box of the layer, p1: radius, blur, scale, -, p2: pivot and shift, p3: soft edges left top right bottom,
// p4 to p6: the way from a pixel to the place in the box when it is seen in perspective (p4.w is 1)
float4 layer(Px i) : SV_Target {
    float2 s = p[2].xy + (i.pos.xy - p[2].zw - p[2].xy) / p[1].z;
    if (p[4].w > 0) {
        float3 v = float3(i.pos.xy, 1);
        s = p[0].xy + float2(dot(p[4].xyz, v), dot(p[5].xyz, v)) / dot(p[6].xyz, v) * p[0].zw;
    }
    float2 at = s - p[0].xy;
    float e = corner(at, p[0].zw, p[1].x), cover = saturate(.5 - (p[4].w > 0 ? e / max(fwidth(e), 1e-4) : e * p[1].z));
    if (p[1].y > .5) cover = saturate(.5 - e / p[1].y);
    float2 near = saturate(at / max(p[3].xy, 1e-3)), far = saturate((p[0].zw - at) / max(p[3].zw, 1e-3));
    float edge = (p[3].x > 0 ? near.x * near.x * (3 - 2 * near.x) : 1) * (p[3].y > 0 ? near.y * near.y * (3 - 2 * near.y) : 1)
               * (p[3].z > 0 ? far.x * far.x * (3 - 2 * far.x) : 1) * (p[3].w > 0 ? far.y * far.y * (3 - 2 * far.y) : 1);
    float4 c;
    if (p[4].w > 0) {                       // four places in every pixel
        float2 u = ddx(s) * .25, v = ddy(s) * .25;
        c = (tex0.SampleLevel(linearClamp, (s + u + v) * screen.zw, 0) + tex0.SampleLevel(linearClamp, (s + u - v) * screen.zw, 0)
           + tex0.SampleLevel(linearClamp, (s - u + v) * screen.zw, 0) + tex0.SampleLevel(linearClamp, (s - u - v) * screen.zw, 0)) * .25;
    } else if (p[1].y <= .01) c = tex0.SampleLevel(linearClamp, s * screen.zw, 0);
    else {
        float turn = grain(i.pos.xy) * 6.2832, sum = 0;
        c = 0;
        [loop] for (int k = 0; k < 40; k++) {
            float r = sqrt((k + .5) / 40), a = turn + k * 2.39996, w = exp(-2 * r * r);
            c += tex0.SampleLevel(linearClamp, (s + float2(cos(a), sin(a)) * r * p[1].y * 2) * screen.zw, 0) * w;
            sum += w;
        }
        c /= sum;
    }
    return c * (cover * edge * look.y);
}
)";
enum { Copy, BlurPass, Finish, LayerPass, Own };        // the first shaders in the list

struct QuadOp { Gpu* gpu; Quad quad; };
struct SnapshotOp { Gpu* gpu; float radius; };
struct LayerOp { Gpu* gpu; LayerStyle style; };
struct MixOp { Gpu* gpu; Blend blend; };
} // namespace

Gpu::~Gpu() { if (ready) CloseHandle(ready); }

bool Gpu::Compile(std::string_view source, const char* entry, const char* model, Ptr<ID3DBlob>& code) {
    Ptr<ID3DBlob> message;
    const HRESULT r = D3DCompile(source.data(), source.size(), entry, nullptr, nullptr, entry, model, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &message);
    if (FAILED(r)) error = message ? std::string(static_cast<const char*>(message->GetBufferPointer())) : "shader compiler failed";
    return SUCCEEDED(r);
}

bool Gpu::Create() {
    auto make = [&](D3D_DRIVER_TYPE type) {
        return SUCCEEDED(D3D11CreateDevice(nullptr, type, nullptr, D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION,
                                           device.ReleaseAndGetAddressOf(), nullptr, context.ReleaseAndGetAddressOf()));
    };
    return (make(D3D_DRIVER_TYPE_HARDWARE) || make(D3D_DRIVER_TYPE_WARP)) && Setup();
}
bool Gpu::Setup() {
    const std::string source = std::string(common) + std::string(passes);
    Ptr<ID3DBlob> code;
    if (!Compile(source, "vertex", "vs_5_0", code) || FAILED(device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &vertex))) return false;
    for (const char* entry : {"copy", "blur", "finish", "layer"}) {
        Ptr<ID3DBlob> ps;
        shaders.emplace_back();
        if (!Compile(source, entry, "ps_5_0", ps) || FAILED(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &shaders.back()))) return false;
    }
    if (!AddShader("kit.glass", glass) || !AddShader("kit.shadow", shadow) || !AddShader("kit.picture", show)) return false;
    D3D11_BUFFER_DESC b{};
    b.ByteWidth = sizeof(Constants), b.Usage = D3D11_USAGE_DYNAMIC, b.BindFlags = D3D11_BIND_CONSTANT_BUFFER, b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    if (FAILED(device->CreateBuffer(&b, nullptr, &constants))) return false;
    for (int i = 0; i < 3; i++) {
        D3D11_SAMPLER_DESC s{};
        s.Filter = i == 2 ? D3D11_FILTER_MIN_MAG_MIP_POINT : D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        s.AddressU = s.AddressV = s.AddressW = i == 1 ? D3D11_TEXTURE_ADDRESS_WRAP : D3D11_TEXTURE_ADDRESS_CLAMP;
        s.MaxLOD = D3D11_FLOAT32_MAX;
        if (FAILED(device->CreateSamplerState(&s, &samplers[i]))) return false;
    }
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = TRUE;
    if (FAILED(device->CreateRasterizerState(&r, &plain))) return false;
    r.ScissorEnable = TRUE;
    if (FAILED(device->CreateRasterizerState(&r, &scissor))) return false;
    D3D11_BLEND_DESC d{};
    d.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    if (FAILED(device->CreateBlendState(&d, &copy))) return false;
    auto& t = d.RenderTarget[0];
    t.BlendEnable = TRUE, t.SrcBlend = t.SrcBlendAlpha = D3D11_BLEND_ONE, t.DestBlend = t.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    t.BlendOp = t.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    if (FAILED(device->CreateBlendState(&d, &over))) return false;
    t.SrcBlend = t.SrcBlendAlpha = D3D11_BLEND_ZERO;
    if (FAILED(device->CreateBlendState(&d, &cut))) return false;
    t.SrcBlend = D3D11_BLEND_SRC_ALPHA, t.DestBlend = t.DestBlendAlpha = D3D11_BLEND_ONE;
    if (FAILED(device->CreateBlendState(&d, &add))) return false;
    D3D11_DEPTH_STENCIL_DESC z{};
    return SUCCEEDED(device->CreateDepthStencilState(&z, &flat));
}
bool Gpu::AddShader(const char* name, std::string_view body) {
    Ptr<ID3DBlob> code;
    Ptr<ID3D11PixelShader> shader;
    if (!Compile(std::string(common) + std::string(body) + std::string(wrapper), "entry", "ps_5_0", code) ||
        FAILED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &shader))) {
        error = std::string(name) + ": " + error;
        return false;
    }
    names[name] = int(shaders.size());
    shaders.push_back(shader);
    return true;
}
int Gpu::Shader(const char* name) {
    const auto it = names.find(std::string_view(name));
    return it == names.end() ? -1 : it->second;
}

bool Gpu::MakeTarget(Target& t, UINT w, UINT h, DXGI_FORMAT format) {
    t = {};
    D3D11_TEXTURE2D_DESC d{};
    d.Width = t.w = std::max(1u, w), d.Height = t.h = std::max(1u, h);
    d.MipLevels = d.ArraySize = d.SampleDesc.Count = 1;
    d.Format = format;
    d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    return SUCCEEDED(device->CreateTexture2D(&d, nullptr, &t.texture)) && SUCCEEDED(device->CreateRenderTargetView(t.texture.Get(), nullptr, &t.view)) &&
           SUCCEEDED(device->CreateShaderResourceView(t.texture.Get(), nullptr, &t.picture));
}
bool Gpu::Attach(HWND hwnd) {
    Ptr<IDXGIDevice> graphics;
    Ptr<IDXGIAdapter> adapter;
    Ptr<IDXGIFactory2> factory;
    Ptr<IDXGISwapChain1> chain;
    Ptr<IDXGISwapChain2> pacing;
    RECT rect{};
    if (!GetClientRect(hwnd, &rect)) return false;
    DXGI_SWAP_CHAIN_DESC1 d{};
    d.Width = UINT(rect.right), d.Height = UINT(rect.bottom);
    d.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1, d.BufferCount = 2;
    d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    d.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
    d.Flags = DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    if (FAILED(device.As(&graphics)) || FAILED(graphics->GetAdapter(&adapter)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateSwapChainForComposition(device.Get(), &d, nullptr, &chain)) || FAILED(chain.As(&pacing)) ||
        FAILED(pacing->SetMaximumFrameLatency(1)) || FAILED(DCompositionCreateDevice(graphics.Get(), IID_PPV_ARGS(&compositor))) ||
        FAILED(compositor->CreateTargetForHwnd(hwnd, TRUE, &surface)) || FAILED(compositor->CreateVisual(&visual)) ||
        FAILED(visual->SetContent(chain.Get())) || FAILED(surface->SetRoot(visual.Get())) || FAILED(compositor->Commit()) || FAILED(chain.As(&swap)))
        return false;
    ready = pacing->GetFrameLatencyWaitableObject();
    return ready && Resize(0, 0);
}
bool Gpu::Offscreen(UINT w, UINT h) {
    width = w, height = h;
    layers.clear();
    staging.Reset();
    for (int i = 0; i < 4; i++) if (!MakeTarget(blurred[i], w >> (i ? 2 : 1), h >> (i ? 2 : 1))) return false;
    return MakeTarget(window, w, h, DXGI_FORMAT_B8G8R8A8_UNORM) && MakeTarget(picture, w, h);
}
bool Gpu::Resize(UINT w, UINT h) {
    if (!swap) return Offscreen(w, h);
    window = {};
    context->OMSetRenderTargets(0, nullptr, nullptr);
    context->Flush();
    if (w && h && FAILED(swap->ResizeBuffers(0, w, h, DXGI_FORMAT_UNKNOWN, DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT))) return false;
    Ptr<ID3D11Texture2D> buffer;
    if (FAILED(swap->GetBuffer(0, IID_PPV_ARGS(&buffer))) || FAILED(device->CreateRenderTargetView(buffer.Get(), nullptr, &window.view))) return false;
    D3D11_TEXTURE2D_DESC d{};
    buffer->GetDesc(&d);
    window.texture = buffer;
    width = window.w = d.Width, height = window.h = d.Height;
    layers.clear();
    for (int i = 0; i < 4; i++) if (!MakeTarget(blurred[i], width >> (i ? 2 : 1), height >> (i ? 2 : 1))) return false;
    return MakeTarget(picture, width, height);
}
bool Gpu::Wait() const { return !ready || WaitForSingleObject(ready, 1000) != WAIT_FAILED; }
bool Gpu::Present() { return SUCCEEDED(swap->Present(1, 0)); }

void Gpu::Pass(Target& to, int shader, ID3D11ShaderResourceView* const (&in)[4], const Constants& c, bool blend, const ImVec4* clip) {
    if (shader < 0 || size_t(shader) >= shaders.size()) return;
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(context->Map(constants.Get(), 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return;
    std::memcpy(m.pData, &c, sizeof c);
    context->Unmap(constants.Get(), 0);
    ID3D11ShaderResourceView* const empty[4]{};
    context->PSSetShaderResources(0, 4, empty);
    context->OMSetRenderTargets(1, to.view.GetAddressOf(), nullptr);
    const D3D11_VIEWPORT port{0, 0, float(to.w), float(to.h), 0, 1};
    context->RSSetViewports(1, &port);
    context->RSSetState(clip ? scissor.Get() : plain.Get());
    if (clip) {
        const D3D11_RECT r{LONG(clip->x), LONG(clip->y), LONG(clip->z), LONG(clip->w)};
        context->RSSetScissorRects(1, &r);
    }
    context->IASetInputLayout(nullptr);
    context->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    context->VSSetShader(vertex.Get(), nullptr, 0);
    context->VSSetConstantBuffers(0, 1, constants.GetAddressOf());
    context->PSSetShader(shaders[size_t(shader)].Get(), nullptr, 0);
    context->PSSetConstantBuffers(0, 1, constants.GetAddressOf());
    ID3D11SamplerState* s[3]{samplers[0].Get(), samplers[1].Get(), samplers[2].Get()};
    context->PSSetSamplers(0, 3, s);
    context->PSSetShaderResources(0, 4, in);
    context->OMSetBlendState(blend ? over.Get() : copy.Get(), nullptr, ~0u);
    context->OMSetDepthStencilState(flat.Get(), 0);
    context->Draw(4, 0);
    context->PSSetShaderResources(0, 4, empty);
}

void Gpu::Render(ImDrawData* data) {
    static constexpr float clear[4]{};
    context->ClearRenderTargetView(picture.view.Get(), clear);
    context->OMSetRenderTargets(1, picture.view.GetAddressOf(), nullptr);
    stack.clear();
    if (data) ImGui_ImplDX11_RenderDrawData(data);
    stack.clear();
    Constants c{};
    c.box[2] = float(width), c.box[3] = float(height);
    c.look[1] = 1;
    c.screen[0] = float(width), c.screen[1] = float(height), c.screen[2] = 1.f / float(width), c.screen[3] = 1.f / float(height);
    Pass(window, Finish, {picture.picture.Get()}, c, false, nullptr);
    context->OMSetRenderTargets(0, nullptr, nullptr);
}

// ---------------------------------------------------------------- effects: recorded into the draw list, run while it is drawn
void Gpu::Draw(ImDrawList* dl, const Quad& quad) {
    if (quad.shader < 0 || quad.opacity <= 0 || quad.b.x <= quad.a.x || quad.b.y <= quad.a.y) return;
    QuadOp op{this, quad};
    dl->AddCallback(OnQuad, &op, sizeof op);
    dl->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
}
void Gpu::OnQuad(const ImDrawList*, const ImDrawCmd* cmd) {
    QuadOp op;
    std::memcpy(static_cast<void*>(&op), cmd->UserCallbackData, sizeof op);
    Gpu& g = *op.gpu;
    Target& to = g.Now();
    const Quad& q = op.quad;
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    Constants c{{q.a.x, q.a.y, q.b.x - q.a.x, q.b.y - q.a.y}, {q.radius, q.opacity, float(g.seconds), float(g.frame)},
                {float(to.w), float(to.h), 1.f / float(to.w), 1.f / float(to.h)}, {mouse.x, mouse.y, 0, 0}, {}};
    std::memcpy(c.p, q.p, sizeof c.p);
    g.Pass(to, q.shader, {View(q.texture[0]), View(q.texture[1]), View(q.texture[2]), g.blurred[1].picture.Get()}, c, true, &cmd->ClipRect);
}
void Gpu::Snapshot(ImDrawList* dl, float radius) {
    SnapshotOp op{this, radius};
    dl->AddCallback(OnSnapshot, &op, sizeof op);
    dl->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
}
void Gpu::OnSnapshot(const ImDrawList*, const ImDrawCmd* cmd) {
    SnapshotOp op;
    std::memcpy(static_cast<void*>(&op), cmd->UserCallbackData, sizeof op);
    op.gpu->Blur(op.radius);
}
void Gpu::Blur(float radius) {
    auto pass = [&](Target& to, Target& from, int shader, float dx, float dy) {
        Constants c{};
        c.box[2] = float(to.w), c.box[3] = float(to.h), c.look[1] = 1;
        c.screen[0] = float(to.w), c.screen[1] = float(to.h), c.screen[2] = 1.f / float(to.w), c.screen[3] = 1.f / float(to.h);
        c.p[0] = dx / float(from.w), c.p[1] = dy / float(from.h);
        Pass(to, shader, {from.picture.Get()}, c, false, nullptr);
    };
    context->OMSetRenderTargets(0, nullptr, nullptr);
    pass(blurred[0], Now(), Copy, 0, 0);
    pass(blurred[1], blurred[0], Copy, 0, 0);
    // two rounds at a quarter of the size: together a Gaussian of about `radius` pixels
    const float step = std::max(.25f, radius / 4 / 2.6f);
    for (int k = 0; k < 2; k++) {
        const float s = step * (k ? .62f : .78f);
        pass(blurred[2], blurred[1], BlurPass, s, 0);
        pass(blurred[1], blurred[2], BlurPass, 0, s);
    }
    context->OMSetRenderTargets(1, Now().view.GetAddressOf(), nullptr);
}
void Gpu::Begin(ImDrawList* dl) {
    Gpu* self = this;
    dl->AddCallback(OnBegin, &self, sizeof self);
}
void Gpu::OnBegin(const ImDrawList*, const ImDrawCmd* cmd) {
    Gpu& g = **static_cast<Gpu* const*>(cmd->UserCallbackData);
    const size_t level = g.stack.size();
    if (g.layers.size() <= level) {
        g.layers.push_back(std::make_unique<Target>());
        g.MakeTarget(*g.layers.back(), g.width, g.height);
    }
    Target& t = *g.layers[level];
    static constexpr float clear[4]{};
    g.context->ClearRenderTargetView(t.view.Get(), clear);
    g.context->OMSetRenderTargets(1, t.view.GetAddressOf(), nullptr);
    g.stack.push_back(&t);
}
void Gpu::End(ImDrawList* dl, const LayerStyle& style) {
    LayerOp op{this, style};
    dl->AddCallback(OnEnd, &op, sizeof op);
    dl->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
}
void Gpu::OnEnd(const ImDrawList*, const ImDrawCmd* cmd) {
    LayerOp op;
    std::memcpy(static_cast<void*>(&op), cmd->UserCallbackData, sizeof op);
    Gpu& g = *op.gpu;
    if (g.stack.empty()) return;
    Target& from = *g.stack.back();
    g.stack.pop_back();
    Target& to = g.Now();
    const LayerStyle& s = op.style;
    if (s.opacity <= .0005f || s.scale <= .001f) {
        g.context->OMSetRenderTargets(1, to.view.GetAddressOf(), nullptr);
        return;
    }
    auto place = [&](float x, float y) { return ImVec2{s.pivot.x + (x - s.pivot.x) * s.scale + s.shift.x, s.pivot.y + (y - s.pivot.y) * s.scale + s.shift.y}; };
    const float grow = s.blur * 2 + 1;
    const ImVec2 a = place(s.box.x, s.box.y), b = place(s.box.Right(), s.box.Bottom());
    Constants c{{a.x - grow, a.y - grow, b.x - a.x + 2 * grow, b.y - a.y + 2 * grow}, {0, s.opacity, float(g.seconds), float(g.frame)},
                {float(to.w), float(to.h), 1.f / float(to.w), 1.f / float(to.h)}, {}, {}};
    const float p[16]{s.box.x, s.box.y, s.box.w, s.box.h, s.radius, s.blur, s.scale, 0, s.pivot.x, s.pivot.y, s.shift.x, s.shift.y, s.left, s.top, s.right, s.bottom};
    std::memcpy(c.p, p, sizeof p);
    if (s.plane) {
        // the unit square on the four corners (Heckbert), then its inverse up to a factor
        const auto& q = s.corner;
        const float x1 = q[1].x - q[2].x, x2 = q[3].x - q[2].x, xs = q[0].x - q[1].x + q[2].x - q[3].x;
        const float y1 = q[1].y - q[2].y, y2 = q[3].y - q[2].y, ys = q[0].y - q[1].y + q[2].y - q[3].y, d = x1 * y2 - x2 * y1;
        if (std::abs(d) > 1e-3f) {
            const float m7 = (xs * y2 - x2 * ys) / d, m8 = (x1 * ys - xs * y1) / d;
            const float m1 = q[1].x - q[0].x + m7 * q[1].x, m2 = q[3].x - q[0].x + m8 * q[3].x, m3 = q[0].x;
            const float m4 = q[1].y - q[0].y + m7 * q[1].y, m5 = q[3].y - q[0].y + m8 * q[3].y, m6 = q[0].y;
            const float back[12]{m5 - m6 * m8, m3 * m8 - m2, m2 * m6 - m3 * m5, 1, m6 * m7 - m4, m1 - m3 * m7, m3 * m4 - m1 * m6, 0, m4 * m8 - m5 * m7, m2 * m7 - m1 * m8, m1 * m5 - m2 * m4, 0};
            std::memcpy(c.p + 16, back, sizeof back);
            const auto [l, r] = std::minmax({q[0].x, q[1].x, q[2].x, q[3].x});
            const auto [t, b2] = std::minmax({q[0].y, q[1].y, q[2].y, q[3].y});
            c.box[0] = l - 2, c.box[1] = t - 2, c.box[2] = r - l + 4, c.box[3] = b2 - t + 4;
        }
    }
    g.Pass(to, LayerPass, {from.picture.Get()}, c, true, &cmd->ClipRect);
}

void Gpu::Mix(ImDrawList* dl, Blend blend) {
    if (blend == Blend::Over) return dl->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
    MixOp op{this, blend};
    dl->AddCallback(OnMix, &op, sizeof op);
}
void Gpu::OnMix(const ImDrawList*, const ImDrawCmd* cmd) {
    MixOp op;
    std::memcpy(static_cast<void*>(&op), cmd->UserCallbackData, sizeof op);
    op.gpu->context->OMSetBlendState(op.blend == Blend::Cut ? op.gpu->cut.Get() : op.gpu->add.Get(), nullptr, ~0u);
}

// ---------------------------------------------------------------- pictures
ImTextureID Gpu::Create(int w, int h, const void* rgba, bool mips) {
    D3D11_TEXTURE2D_DESC d{};
    d.Width = UINT(w), d.Height = UINT(h);
    d.MipLevels = mips ? 0 : 1, d.ArraySize = d.SampleDesc.Count = 1;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE | (mips ? D3D11_BIND_RENDER_TARGET : 0);
    d.MiscFlags = mips ? D3D11_RESOURCE_MISC_GENERATE_MIPS : 0;
    Ptr<ID3D11Texture2D> t;
    Ptr<ID3D11ShaderResourceView> v;
    if (FAILED(device->CreateTexture2D(&d, nullptr, &t)) || FAILED(device->CreateShaderResourceView(t.Get(), nullptr, &v))) return 0;
    context->UpdateSubresource(t.Get(), 0, nullptr, rgba, UINT(w) * 4, 0);
    if (mips) context->GenerateMips(v.Get());
    textures.push_back(v);
    return reinterpret_cast<ImTextureID>(v.Get());
}
void Gpu::Update(ImTextureID texture, int x, int y, int w, int h, const void* rgba) {
    if (!texture) return;
    Ptr<ID3D11Resource> r;
    View(texture)->GetResource(&r);
    const D3D11_BOX b{UINT(x), UINT(y), 0, UINT(x + w), UINT(y + h), 1};
    context->UpdateSubresource(r.Get(), 0, &b, rgba, UINT(w) * 4, 0);
}
ImTextureID Gpu::Load(std::span<const std::byte> file, int* w, int* h) {
    Ptr<IWICImagingFactory> factory;
    Ptr<IWICStream> stream;
    Ptr<IWICBitmapDecoder> decoder;
    Ptr<IWICBitmapFrameDecode> source;
    Ptr<IWICFormatConverter> convert;
    UINT cw = 0, ch = 0;
    if (file.empty() || FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) || FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<std::byte*>(file.data())), DWORD(file.size()))) ||
        FAILED(factory->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder)) || FAILED(decoder->GetFrame(0, &source)) ||
        FAILED(factory->CreateFormatConverter(&convert)) ||
        FAILED(convert->Initialize(source.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) ||
        FAILED(convert->GetSize(&cw, &ch)) || !cw || !ch || cw > 8192 || ch > 8192) return 0;
    std::vector<BYTE> pixels(size_t(cw) * ch * 4);
    if (FAILED(convert->CopyPixels(nullptr, cw * 4, UINT(pixels.size()), pixels.data()))) return 0;
    if (w) *w = int(cw);
    if (h) *h = int(ch);
    return Create(int(cw), int(ch), pixels.data(), true);
}
bool Gpu::Read(std::vector<uint8_t>& bgra) {
    D3D11_TEXTURE2D_DESC d{};
    window.texture->GetDesc(&d);
    if (!staging) {
        d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ, d.MiscFlags = 0;
        if (FAILED(device->CreateTexture2D(&d, nullptr, &staging))) return false;
    }
    context->CopyResource(staging.Get(), window.texture.Get());
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(context->Map(staging.Get(), 0, D3D11_MAP_READ, 0, &m))) return false;
    bgra.resize(size_t(width) * height * 4);
    for (UINT y = 0; y < height; y++) std::memcpy(bgra.data() + size_t(y) * width * 4, static_cast<const uint8_t*>(m.pData) + size_t(y) * m.RowPitch, size_t(width) * 4);
    context->Unmap(staging.Get(), 0);
    return true;
}
} // namespace rez
