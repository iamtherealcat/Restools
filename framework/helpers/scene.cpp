#include "../headers/scene.hpp"
#include <cstring>

namespace rez {
namespace {
constexpr UINT spriteRoom = 4096;
constexpr std::string_view common = R"(
#pragma pack_matrix(row_major)
cbuffer Frame : register(b0) {
    float4x4 view, lens;
    float4 eye;         // the camera
    float4 size;        // width and height of the picture, seconds
};
cbuffer Object : register(b1) {
    float4x4 place;
    float4 p[8];        // parameters of the material
    float4 flags;
};
cbuffer Bones : register(b2) { float4x4 bone[64]; };
Texture2D tex0 : register(t0);
Texture2D tex1 : register(t1);
Texture2D tex2 : register(t2);
SamplerState linearClamp : register(s0);
SamplerState linearWrap : register(s1);
struct Point {
    float4 pos : SV_Position;
    float3 world : TEXCOORD0;       // place in the scene; for a backdrop the direction of the view
    float3 normal : TEXCOORD1;
    float3 local : TEXCOORD2;       // place in the mesh; for a sprite: kind, more, 0
    float2 uv : TEXCOORD3;
    float4 color : TEXCOORD4;       // of a sprite, else white
};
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
float noise(float2 v) {
    float2 i = floor(v), f = frac(v);
    f = f * f * (3 - 2 * f);
    return lerp(lerp(hash(i), hash(i + float2(1, 0)), f.x), lerp(hash(i + float2(0, 1)), hash(i + 1), f.x), f.y);
}
float fbm(float2 v) {
    float s = 0, a = .5;
    [unroll] for (int k = 0; k < 5; k++) { s += a * noise(v); v = mul(float2x2(1.6, 1.2, -1.2, 1.6), v); a *= .5; }
    return s;
}
float3 toLinear(float3 c) { return pow(max(c, 0), 2.2); }
float3 toScreen(float3 c) { return pow(max(c, 0), 1 / 2.2); }
// light of one lamp on a surface (all colours linear): l and v point to the lamp and to the eye
float3 lamp(float3 n, float3 v, float3 l, float3 light, float3 color, float rough, float metal) {
    float3 h = normalize(l + v);
    float nl = saturate(dot(n, l)), nv = max(dot(n, v), 1e-3), nh = saturate(dot(n, h)), vh = saturate(dot(v, h));
    float a = max(rough * rough, 2e-3), d = nh * nh * (a * a - 1) + 1, k = (rough + 1) * (rough + 1) / 8;
    float3 f0 = lerp(.04, color, metal), f = f0 + (1 - f0) * pow(1 - vh, 5);
    float3 shine = f * (a * a / (3.14159 * d * d)) / (4 * (nl * (1 - k) + k) * (nv * (1 - k) + k));
    return (color * (1 - metal) * (1 - f) / 3.14159 + shine) * light * nl * 3.14159;
}
// the light of the surroundings: a sky, a floor and the horizon between them, mirrored the sharper the smoother the surface is
float3 around(float3 n, float3 v, float3 sky, float3 side, float3 floorColor, float3 color, float rough, float metal) {
    float3 r = reflect(-v, n);
    float s = lerp(.08, .9, rough);
    float3 mirror = lerp(lerp(side, floorColor, smoothstep(0, s, -r.y)), sky, smoothstep(0, s, r.y));
    float3 soft = lerp(floorColor, sky, n.y * .5 + .5) * .7 + side * .3;
    float3 f0 = lerp(.04, color, metal), f = f0 + (max(1 - rough, f0) - f0) * pow(1 - saturate(dot(n, v)), 5);
    return color * (1 - metal) * soft + mirror * f;
}
// a surface under the Light of the scene (rows 2 to 7); colours as on the screen. n: the normal, need not have the length 1
float3 lit(Point i, float3 n, float3 color, float rough, float metal) {
    float3 v = normalize(eye.xyz - i.world);
    n = normalize(n);
    if (dot(n, v) < 0) n = normalize(n - 2 * dot(n, v) * v);     // both sides of a face are seen
    float3 c = toLinear(color), side = toLinear(float3(p[5].w, p[6].w, p[7].w));
    float3 sum = lamp(n, v, p[2].xyz, toLinear(p[3].rgb) * p[2].w, c, rough, metal) + lamp(n, v, p[4].xyz, toLinear(p[5].rgb) * p[4].w, c, rough, metal)
               + around(n, v, toLinear(p[6].rgb), side, toLinear(p[7].rgb), c, rough, metal);
    return toScreen(sum * p[3].w);
}
)";
// the look of a model part. p0: colour, roughness; p1: metal, glow, opacity
constexpr std::string_view plainLook = R"(
float4 shade(Point i) {
    float3 c = lit(i, i.normal, p[0].rgb, p[0].w, p[1].x) + p[0].rgb * p[1].y;
    return float4(c, 1) * p[1].z;
}
)";
constexpr std::string_view vertices = R"(
Point mesh(float3 at : POSITION, float3 normal : NORMAL, float2 uv : TEXCOORD, uint4 which : BLENDINDICES, float4 weight : BLENDWEIGHT) {
    Point o;
    float4x4 m = place;
    if (flags.x > 0) {
        float4x4 b = bone[which.x] * weight.x + bone[which.y] * weight.y + bone[which.z] * weight.z + bone[which.w] * weight.w;
        m = mul(b, place);
    }
    o.world = mul(float4(at, 1), m).xyz;
    o.normal = mul(float4(normal, 0), m).xyz;
    o.local = at, o.uv = uv, o.color = 1;
    o.pos = mul(mul(float4(o.world, 1), view), lens);
    return o;
}
Point sprite(uint id : SV_VertexID, float3 at : POSITION, float2 shape : SIZE, float4 color : COLOR, float2 kind : KIND) {
    Point o;
    float2 q = float2(id & 1, id >> 1) * 2 - 1;
    float s = sin(shape.y), c = cos(shape.y);
    float2 r = float2(q.x * c - q.y * s, q.x * s + q.y * c) * shape.x * .5;
    float4 v = mul(float4(at, 1), view);
    v.xy += r;
    o.pos = mul(v, lens);
    o.world = at + float3(view[0][0], view[1][0], view[2][0]) * r.x + float3(view[0][1], view[1][1], view[2][1]) * r.y;
    o.normal = normalize(eye.xyz - at);
    o.local = float3(kind, 0);
    o.uv = float2(q.x, -q.y) * .5 + .5;
    o.color = color;
    return o;
}
Point back(uint id : SV_VertexID) {
    Point o;
    float2 q = float2(id & 1, id >> 1) * 4 - 1;
    o.pos = float4(q, 1, 1);
    float3 v = float3(q.x / lens[0][0], q.y / lens[1][1], -1);
    o.world = v.x * float3(view[0][0], view[1][0], view[2][0]) + v.y * float3(view[0][1], view[1][1], view[2][1]) + v.z * float3(view[0][2], view[1][2], view[2][2]);
    o.normal = 0, o.local = 0, o.color = 1;
    o.uv = float2(q.x, -q.y) * .5 + .5;
    return o;
}
)";
constexpr std::string_view wrapper = "\nfloat4 entry(Point i) : SV_Target { return shade(i); }\n";
} // namespace

// ---------------------------------------------------------------- numbers
Vec3 unit(Vec3 v) {
    const float l = std::sqrt(dot(v, v));
    return l > 0 ? v * (1 / l) : Vec3{0, 0, 1};
}
Matrix Matrix::operator*(const Matrix& o) const {
    Matrix r;
    for (size_t i = 0; i < 4; i++)
        for (size_t j = 0; j < 4; j++) {
            float s = 0;
            for (size_t k = 0; k < 4; k++) s += m[i * 4 + k] * o.m[k * 4 + j];
            r.m[i * 4 + j] = s;
        }
    return r;
}
Vec3 Matrix::Point(Vec3 v) const {
    return {v.x * m[0] + v.y * m[4] + v.z * m[8] + m[12], v.x * m[1] + v.y * m[5] + v.z * m[9] + m[13], v.x * m[2] + v.y * m[6] + v.z * m[10] + m[14]};
}
Matrix Matrix::Back() const {
    Matrix r{{m[0], m[4], m[8], 0, m[1], m[5], m[9], 0, m[2], m[6], m[10], 0, 0, 0, 0, 1}};
    const Vec3 t = r.Point({-m[12], -m[13], -m[14]});
    r.m[12] = t.x, r.m[13] = t.y, r.m[14] = t.z;
    return r;
}
Matrix Matrix::Move(Vec3 v) { return {{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, v.x, v.y, v.z, 1}}; }
Matrix Matrix::Scale(Vec3 v) { return {{v.x, 0, 0, 0, 0, v.y, 0, 0, 0, 0, v.z, 0, 0, 0, 0, 1}}; }
Matrix Matrix::Turn(Vec3 axis, float angle) {
    const Vec3 a = unit(axis);
    const float s = std::sin(angle), c = std::cos(angle), t = 1 - c;
    return {{t * a.x * a.x + c, t * a.x * a.y + s * a.z, t * a.x * a.z - s * a.y, 0,
             t * a.x * a.y - s * a.z, t * a.y * a.y + c, t * a.y * a.z + s * a.x, 0,
             t * a.x * a.z + s * a.y, t * a.y * a.z - s * a.x, t * a.z * a.z + c, 0, 0, 0, 0, 1}};
}
Matrix Matrix::Look(Vec3 eye, Vec3 at, Vec3 up) {
    const Vec3 z = unit(eye - at), x = unit(cross(up, z)), y = cross(z, x);
    return {{x.x, y.x, z.x, 0, x.y, y.y, z.y, 0, x.z, y.z, z.z, 0, -dot(x, eye), -dot(y, eye), -dot(z, eye), 1}};
}
Matrix Matrix::Lens(float fov, float aspect, float n, float f) {
    const float h = 1 / std::tan(fov / 2);
    return {{h / aspect, 0, 0, 0, 0, h, 0, 0, 0, 0, f / (n - f), -1, 0, 0, n * f / (n - f), 0}};
}
Vec3 Camera::Project(Vec3 v, float w, float h) const {
    const Vec3 q = View().Point(v);
    const float d = -q.z, k = h / 2 / std::tan(fov / 2) / std::max(d, 1e-4f);
    return {w / 2 + q.x * k, h / 2 - q.y * k, d};
}

// ---------------------------------------------------------------- models
int Model::Find(std::string_view name) const {
    for (size_t i = 0; i < bones.size(); i++) if (bones[i].name == name) return int(i);
    return -1;
}
Model::Part* Model::Get(std::string_view name) {
    for (auto& p : parts) if (p.name == name) return &p;
    return nullptr;
}
Pose Model::Posed(std::span<const Matrix> turn) const {
    Pose out;
    out.skin.resize(bones.size()), out.bones.resize(bones.size());
    for (size_t i = 0; i < bones.size(); i++) {
        const Bone& b = bones[i];
        Matrix m = b.parent < 0 ? b.rest : b.rest * bones[size_t(b.parent)].back * out.bones[size_t(b.parent)];
        if (i < turn.size()) m = turn[i] * m;
        out.bones[i] = m;
        out.skin[i] = b.back * m;
    }
    return out;
}

Pose Model::Posed(const Joints& joints) const {
    std::vector<Matrix> turn(std::min(joints.size(), bones.size()));
    for (size_t i = 0; i < turn.size(); i++) turn[i] = joints[i].Turn();
    return Posed(turn);
}
Matrix Joint::Turn() const {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    return {{1 - 2 * (y * y + z * z), 2 * (x * y + z * w), 2 * (x * z - y * w), 0, 2 * (x * y - z * w), 1 - 2 * (x * x + z * z), 2 * (y * z + x * w), 0,
             2 * (x * z + y * w), 2 * (y * z - x * w), 1 - 2 * (x * x + y * y), 0, move.x, move.y, move.z, 1}};
}
Joints Mix(const Joints& a, const Joints& b, float t) {
    Joints out(std::min(a.size(), b.size()));
    for (size_t i = 0; i < out.size(); i++) {
        const auto &p = a[i].q, &q = b[i].q;
        const float side = p[0] * q[0] + p[1] * q[1] + p[2] * q[2] + p[3] * q[3] < 0 ? -1.f : 1.f;      // the shorter way
        float length = 0;
        for (size_t k = 0; k < 4; k++) out[i].q[k] = p[k] + (side * q[k] - p[k]) * t, length += out[i].q[k] * out[i].q[k];
        for (auto& v : out[i].q) v /= std::sqrt(std::max(length, 1e-12f));
        out[i].move = a[i].move + (b[i].move - a[i].move) * t;
    }
    return out;
}
Joints Motion::At(float seconds, bool loop) const {
    const size_t n = names.size();
    if (!frames || !n) return {};
    float f = std::max(0.f, seconds * fps);
    f = loop ? std::fmod(f, float(frames)) : std::min(f, float(frames - 1));
    const int i = std::min(int(f), frames - 1), j = loop ? (i + 1) % frames : std::min(i + 1, frames - 1);
    const auto pick = [&](int k) { return Joints(keys.begin() + ptrdiff_t(size_t(k) * n), keys.begin() + ptrdiff_t(size_t(k + 1) * n)); };
    return Mix(pick(i), pick(j), f - float(i));
}
// "REZC", count of bones, count of frames, frames per second; a name of 32 bytes for every bone; the joints of one frame after another
bool Load(Motion& clip, std::span<const std::byte> file) {
    struct { char magic[4]; uint32_t bones, frames; float fps; } head{};
    clip = {};
    if (file.size() < sizeof head) return false;
    std::memcpy(&head, file.data(), sizeof head);
    if (std::memcmp(head.magic, "REZC", 4) != 0 || !head.bones || head.bones > Scene::maxBones || !head.frames || head.fps <= 0) return false;
    if ((file.size() - sizeof head) / head.bones != 32 + size_t(head.frames) * sizeof(Joint)) return false;
    const auto* at = file.data() + sizeof head;
    for (uint32_t i = 0; i < head.bones; i++, at += 32) {
        const char* name = reinterpret_cast<const char*>(at);
        clip.names.emplace_back(name, strnlen(name, 32));
    }
    clip.frames = int(head.frames), clip.fps = head.fps;
    clip.keys.resize(size_t(head.frames) * head.bones);
    std::memcpy(static_cast<void*>(clip.keys.data()), at, clip.keys.size() * sizeof(Joint));
    return true;
}

// ---------------------------------------------------------------- set-up
bool Scene::Create(Gpu& g, UINT wanted) {
    gpu = &g;
    auto* d = g.device.Get();
    UINT levels = 0;
    for (samples = wanted; samples > 1; samples /= 2)
        if (SUCCEEDED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_R16G16B16A16_FLOAT, samples, &levels)) && levels) break;
    const std::string source = std::string(common) + std::string(vertices);
    Ptr<ID3DBlob> code;
    static constexpr D3D11_INPUT_ELEMENT_DESC parts[]{
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, p), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, n), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Vertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, offsetof(Vertex, bone), D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"BLENDWEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(Vertex, weight), D3D11_INPUT_PER_VERTEX_DATA, 0}};
    static constexpr D3D11_INPUT_ELEMENT_DESC spriteParts[]{
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Sprite, at), D3D11_INPUT_PER_INSTANCE_DATA, 1},
        {"SIZE", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Sprite, size), D3D11_INPUT_PER_INSTANCE_DATA, 1},
        {"COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(Sprite, color), D3D11_INPUT_PER_INSTANCE_DATA, 1},
        {"KIND", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(Sprite, kind), D3D11_INPUT_PER_INSTANCE_DATA, 1}};
    if (!g.Compile(source, "mesh", "vs_5_0", code) || FAILED(d->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &vertex)) ||
        FAILED(d->CreateInputLayout(parts, 5, code->GetBufferPointer(), code->GetBufferSize(), &layout))) return false;
    code.Reset();
    if (!g.Compile(source, "sprite", "vs_5_0", code) || FAILED(d->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &spriteVertex)) ||
        FAILED(d->CreateInputLayout(spriteParts, 4, code->GetBufferPointer(), code->GetBufferSize(), &spriteLayout))) return false;
    code.Reset();
    if (!g.Compile(source, "back", "vs_5_0", code) || FAILED(d->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &backVertex))) return false;

    D3D11_BUFFER_DESC b{};
    b.Usage = D3D11_USAGE_DYNAMIC, b.BindFlags = D3D11_BIND_CONSTANT_BUFFER, b.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    b.ByteWidth = sizeof(Frame);
    if (FAILED(d->CreateBuffer(&b, nullptr, &frame))) return false;
    b.ByteWidth = sizeof(Object);
    if (FAILED(d->CreateBuffer(&b, nullptr, &object))) return false;
    b.ByteWidth = sizeof(Matrix) * maxBones;
    if (FAILED(d->CreateBuffer(&b, nullptr, &bones))) return false;
    b.ByteWidth = sizeof(Sprite) * spriteRoom, b.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    if (FAILED(d->CreateBuffer(&b, nullptr, &spriteBuffer))) return false;

    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = TRUE, r.MultisampleEnable = samples > 1;
    if (FAILED(d->CreateRasterizerState(&r, &raster))) return false;
    for (int i = 0; i < 3; i++) {
        D3D11_DEPTH_STENCIL_DESC z{};
        z.DepthEnable = i < 2, z.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        z.DepthWriteMask = i == 0 ? D3D11_DEPTH_WRITE_MASK_ALL : D3D11_DEPTH_WRITE_MASK_ZERO;
        D3D11_BLEND_DESC m{};
        auto& t = m.RenderTarget[0];
        t.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        t.BlendEnable = i > 0, t.SrcBlend = t.SrcBlendAlpha = D3D11_BLEND_ONE, t.BlendOp = t.BlendOpAlpha = D3D11_BLEND_OP_ADD;
        t.DestBlend = t.DestBlendAlpha = i == 1 ? D3D11_BLEND_INV_SRC_ALPHA : i == 2 ? D3D11_BLEND_ONE : D3D11_BLEND_ZERO;
        if (FAILED(d->CreateDepthStencilState(&z, &test[i])) || FAILED(d->CreateBlendState(&m, &blend[i]))) return false;
    }
    for (int i = 0; i < 2; i++) {
        D3D11_SAMPLER_DESC s{};
        s.Filter = D3D11_FILTER_ANISOTROPIC, s.MaxAnisotropy = 8, s.MaxLOD = D3D11_FLOAT32_MAX;
        s.AddressU = s.AddressV = s.AddressW = i ? D3D11_TEXTURE_ADDRESS_WRAP : D3D11_TEXTURE_ADDRESS_CLAMP;
        if (FAILED(d->CreateSamplerState(&s, &samplers[i]))) return false;
    }
    return (plain = AddMaterial("plain", plainLook)) >= 0;
}
int Scene::AddMaterial(const char* name, std::string_view body) {
    Ptr<ID3DBlob> code;
    Ptr<ID3D11PixelShader> shader;
    if (!gpu->Compile(std::string(common) + std::string(body) + std::string(wrapper), "entry", "ps_5_0", code) ||
        FAILED(gpu->device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &shader))) {
        gpu->error = std::string(name) + ": " + gpu->error;
        return -1;
    }
    shaders.push_back(shader);
    return int(shaders.size()) - 1;
}
bool Scene::Make(Mesh& mesh, std::span<const Vertex> points, std::span<const uint32_t> order) {
    mesh = {};
    if (points.empty()) return false;
    D3D11_BUFFER_DESC b{};
    b.Usage = D3D11_USAGE_IMMUTABLE, b.BindFlags = D3D11_BIND_VERTEX_BUFFER, b.ByteWidth = UINT(points.size_bytes());
    D3D11_SUBRESOURCE_DATA data{points.data(), 0, 0};
    if (FAILED(gpu->device->CreateBuffer(&b, &data, &mesh.vertices))) return false;
    mesh.count = UINT(points.size());
    if (!order.empty()) {
        b.BindFlags = D3D11_BIND_INDEX_BUFFER, b.ByteWidth = UINT(order.size_bytes());
        data.pSysMem = order.data();
        if (FAILED(gpu->device->CreateBuffer(&b, &data, &mesh.indices))) return false;
        mesh.count = UINT(order.size());
    }
    mesh.low = mesh.high = points[0].p;
    for (const auto& v : points) {
        mesh.low = {std::min(mesh.low.x, v.p.x), std::min(mesh.low.y, v.p.y), std::min(mesh.low.z, v.p.z)};
        mesh.high = {std::max(mesh.high.x, v.p.x), std::max(mesh.high.y, v.p.y), std::max(mesh.high.z, v.p.z)};
    }
    return true;
}
// "REZM", count of parts, count of bones; for every part a name of 32 bytes, 8 floats of its look, count of vertices, count of
// indices; for every bone a name of 32 bytes, its parent, 16 floats; then the vertices and indices of one part after another
bool Scene::Load(Model& model, std::span<const std::byte> file) {
    model = {};
    size_t at = 0;
    const auto take = [&](void* to, size_t bytes) {
        if (bytes > file.size() - at) return false;
        std::memcpy(to, file.data() + at, bytes);
        at += bytes;
        return true;
    };
    struct { char magic[4]; uint32_t parts, bones; } head{};
    struct PartHead { char name[32]; float look[8]; uint32_t points, order; };
    struct BoneHead { char name[32]; int32_t parent; float rest[16]; };
    if (!take(&head, sizeof head) || std::memcmp(head.magic, "REZM", 4) != 0 || !head.parts || head.parts > 256 || head.bones > maxBones) return false;
    const auto text = [](const char (&name)[32]) { return std::string(name, strnlen(name, sizeof name)); };
    std::vector<PartHead> parts(head.parts);
    if (!take(parts.data(), parts.size() * sizeof(PartHead))) return false;
    for (uint32_t i = 0; i < head.bones; i++) {
        BoneHead b{};
        if (!take(&b, sizeof b) || b.parent >= int(i)) return false;
        Bone bone{text(b.name), b.parent, {}, {}};
        std::copy_n(b.rest, 16, bone.rest.m.begin());
        bone.back = bone.rest.Back();
        model.bones.push_back(bone);
    }
    for (const auto& p : parts) {
        if (p.points > file.size() / sizeof(Vertex) || p.order > file.size() / sizeof(uint32_t)) return false;
        std::vector<Vertex> v(p.points);
        std::vector<uint32_t> order(p.order);
        if (!take(v.data(), v.size() * sizeof(Vertex)) || !take(order.data(), order.size() * sizeof(uint32_t))) return false;
        for (const uint32_t k : order) if (k >= p.points) return false;
        Mesh mesh;
        if (!Make(mesh, v, order)) return false;
        const bool first = model.parts.empty();
        model.low = first ? mesh.low : Vec3{std::min(model.low.x, mesh.low.x), std::min(model.low.y, mesh.low.y), std::min(model.low.z, mesh.low.z)};
        model.high = first ? mesh.high : Vec3{std::max(model.high.x, mesh.high.x), std::max(model.high.y, mesh.high.y), std::max(model.high.z, mesh.high.z)};
        model.parts.push_back({text(p.name), mesh, {}});
        std::copy_n(p.look, 8, model.parts.back().look.begin());
    }
    return true;
}

// ---------------------------------------------------------------- drawing
bool Scene::Size(UINT w, UINT h) {
    if (result.view && result.w == w && result.h == h) return true;
    color.Reset(), depth.Reset(), target.Reset(), depthView.Reset();
    D3D11_TEXTURE2D_DESC d{};
    d.Width = w, d.Height = h, d.MipLevels = d.ArraySize = 1, d.SampleDesc.Count = samples;
    d.Format = DXGI_FORMAT_R16G16B16A16_FLOAT, d.BindFlags = D3D11_BIND_RENDER_TARGET;
    auto* g = gpu->device.Get();
    if (!gpu->MakeTarget(result, w, h) || FAILED(g->CreateTexture2D(&d, nullptr, &color)) || FAILED(g->CreateRenderTargetView(color.Get(), nullptr, &target))) return false;
    d.Format = DXGI_FORMAT_D32_FLOAT, d.BindFlags = D3D11_BIND_DEPTH_STENCIL;
    return SUCCEEDED(g->CreateTexture2D(&d, nullptr, &depth)) && SUCCEEDED(g->CreateDepthStencilView(depth.Get(), nullptr, &depthView));
}
bool Scene::Put(ID3D11Buffer* buffer, const void* data, size_t bytes) {
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(gpu->context->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) return false;
    std::memcpy(m.pData, data, bytes);
    gpu->context->Unmap(buffer, 0);
    return true;
}
bool Scene::Begin(UINT w, UINT h, const Camera& view, float seconds, const float (&clear)[4]) {
    w = std::max(1u, w), h = std::max(1u, h);
    if (!Size(w, h)) { result = {}; return false; }
    camera = view;
    const Frame f{view.View(), Matrix::Lens(view.fov, float(w) / float(h), view.near_, view.far_), {view.eye.x, view.eye.y, view.eye.z, 1}, {float(w), float(h), seconds, 0}};
    auto* c = gpu->context.Get();
    if (!Put(frame.Get(), &f, sizeof f)) return false;
    c->ClearRenderTargetView(target.Get(), clear);
    c->ClearDepthStencilView(depthView.Get(), D3D11_CLEAR_DEPTH, 1, 0);
    c->OMSetRenderTargets(1, target.GetAddressOf(), depthView.Get());
    const D3D11_VIEWPORT port{0, 0, float(w), float(h), 0, 1};
    c->RSSetViewports(1, &port);
    c->RSSetState(raster.Get());
    ID3D11Buffer* all[3]{frame.Get(), object.Get(), bones.Get()};
    c->VSSetConstantBuffers(0, 3, all);
    c->PSSetConstantBuffers(0, 3, all);
    ID3D11SamplerState* s[2]{samplers[0].Get(), samplers[1].Get()};
    c->PSSetSamplers(0, 2, s);
    return true;
}
bool Scene::Use(const Material& m, const Matrix& place, float boned, int depthMode) {
    if (m.shader < 0 || size_t(m.shader) >= shaders.size()) return false;
    Object o{place, {}, {boned, 0, 0, 0}};
    std::memcpy(o.p, m.p, sizeof o.p);
    if (!Put(object.Get(), &o, sizeof o)) return false;
    auto* c = gpu->context.Get();
    ID3D11ShaderResourceView* t[3]{};
    for (int i = 0; i < 3; i++) t[i] = reinterpret_cast<ID3D11ShaderResourceView*>(m.texture[i]);
    c->PSSetShaderResources(0, 3, t);
    c->PSSetShader(shaders[size_t(m.shader)].Get(), nullptr, 0);
    c->OMSetBlendState(blend[m.mode].Get(), nullptr, ~0u);
    c->OMSetDepthStencilState(test[depthMode].Get(), 0);
    return true;
}
void Scene::Backdrop(const Material& m) {
    if (!Use(m, {}, 0, 2)) return;
    auto* c = gpu->context.Get();
    c->IASetInputLayout(nullptr);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->VSSetShader(backVertex.Get(), nullptr, 0);
    c->Draw(3, 0);
}
void Scene::Draw(const Mesh& mesh, const Material& m, const Matrix& place, std::span<const Matrix> pose) {
    if (!mesh.vertices) return;
    if (!pose.empty()) {
        std::array<Matrix, maxBones> all;
        std::copy_n(pose.begin(), std::min(pose.size(), all.size()), all.begin());
        if (!Put(bones.Get(), all.data(), sizeof all)) return;
    }
    if (!Use(m, place, pose.empty() ? 0.f : 1.f, m.mode == Material::Solid ? 0 : 1)) return;
    auto* c = gpu->context.Get();
    constexpr UINT stride = sizeof(Vertex), offset = 0;
    c->IASetInputLayout(layout.Get());
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    c->IASetVertexBuffers(0, 1, mesh.vertices.GetAddressOf(), &stride, &offset);
    c->VSSetShader(vertex.Get(), nullptr, 0);
    if (mesh.indices) {
        c->IASetIndexBuffer(mesh.indices.Get(), DXGI_FORMAT_R32_UINT, 0);
        c->DrawIndexed(mesh.count, 0, 0);
    } else c->Draw(mesh.count, 0);
}
Material& Light::On(Material& m) const {
    const Vec3 a = unit(key), b = unit(rim);
    const ImVec4 c = ImGui::ColorConvertU32ToFloat4(color), d = ImGui::ColorConvertU32ToFloat4(rimColor), s = ImGui::ColorConvertU32ToFloat4(sky),
                 e = ImGui::ColorConvertU32ToFloat4(side), f = ImGui::ColorConvertU32ToFloat4(floor);
    return m.Set(2, a.x, a.y, a.z, power).Set(3, c.x, c.y, c.z, gain).Set(4, b.x, b.y, b.z, rimPower).Set(5, d.x, d.y, d.z, e.x)
            .Set(6, s.x, s.y, s.z, e.y).Set(7, f.x, f.y, f.z, e.z);
}
void Scene::Draw(const Model& model, const Light& light, const Matrix& place, const Pose* pose) {
    for (const auto& p : model.parts) {
        Material m;
        m.shader = plain;
        m.Set(0, p.look[0], p.look[1], p.look[2], p.look[3]).Set(1, p.look[4], p.look[5], 1);
        Draw(p.mesh, light.On(m), place, pose ? std::span<const Matrix>(pose->skin) : std::span<const Matrix>{});
    }
}
void Scene::Draw(std::span<const Sprite> sprites, const Material& m) {
    if (sprites.empty() || !Use(m, {}, 0, m.mode == Material::Solid ? 0 : 1)) return;
    auto* c = gpu->context.Get();
    constexpr UINT stride = sizeof(Sprite), offset = 0;
    c->IASetInputLayout(spriteLayout.Get());
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    c->IASetVertexBuffers(0, 1, spriteBuffer.GetAddressOf(), &stride, &offset);
    c->VSSetShader(spriteVertex.Get(), nullptr, 0);
    for (size_t at = 0; at < sprites.size(); at += spriteRoom) {
        const size_t n = std::min<size_t>(spriteRoom, sprites.size() - at);
        if (!Put(spriteBuffer.Get(), sprites.data() + at, n * sizeof(Sprite))) return;
        c->DrawInstanced(4, UINT(n), 0, 0);
    }
}
bool Scene::Copy(Target& to) const {
    if (!result.texture) return false;
    if ((!to.texture || to.w != result.w || to.h != result.h) && !gpu->MakeTarget(to, result.w, result.h)) return false;
    gpu->context->CopyResource(to.texture.Get(), result.texture.Get());
    return true;
}
void Scene::End() {
    auto* c = gpu->context.Get();
    ID3D11ShaderResourceView* const empty[3]{};
    c->PSSetShaderResources(0, 3, empty);
    c->OMSetRenderTargets(0, nullptr, nullptr);
    if (samples > 1) c->ResolveSubresource(result.texture.Get(), 0, color.Get(), 0, DXGI_FORMAT_R16G16B16A16_FLOAT);
    else c->CopyResource(result.texture.Get(), color.Get());
}
} // namespace rez
