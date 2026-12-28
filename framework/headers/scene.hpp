#pragma once
#include "gpu.hpp"
#include <array>
#include <string>

// A small 3D pass: meshes with their own materials, a depth buffer and 4x smoothing, drawn into a picture that a canvas
// shows with Canvas::Picture. Draw it inside App::Frame before it is shown; each scene once per frame. Right-handed, y up,
// metres; matrices are stored by rows and used as v * M. kit/examples/viewer.cpp shows the use.
namespace rez {
struct Vec3 {
    float x = 0, y = 0, z = 0;
    Vec3 operator+(Vec3 o) const { return {x + o.x, y + o.y, z + o.z}; }
    Vec3 operator-(Vec3 o) const { return {x - o.x, y - o.y, z - o.z}; }
    Vec3 operator*(float k) const { return {x * k, y * k, z * k}; }
};
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 unit(Vec3 v);

struct Matrix {
    std::array<float, 16> m{1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
    Matrix operator*(const Matrix& o) const;                // first this, then o
    Vec3 Point(Vec3 v) const;                               // without the division by w
    float W(Vec3 v) const { return v.x * m[3] + v.y * m[7] + v.z * m[11] + m[15]; }
    Matrix Back() const;                                    // the inverse of a turn with a movement (no scale)
    Vec3 Place() const { return {m[12], m[13], m[14]}; }    // where it puts the origin
    static Matrix Move(Vec3 v);
    static Matrix Scale(Vec3 v);
    static Matrix Turn(Vec3 axis, float angle);             // radians
    static Matrix Look(Vec3 eye, Vec3 at, Vec3 up = {0, 1, 0});
    static Matrix Lens(float fov, float aspect, float near_, float far_);       // fov: the vertical angle in radians
};
struct Camera {
    Vec3 eye{0, 1, 3}, at{0, 1, 0};
    float fov = .7f, near_ = .05f, far_ = 200;
    Matrix View() const { return Matrix::Look(eye, at); }
    // where a point is seen in a picture of this size; z: distance along the view, not positive behind the camera
    Vec3 Project(Vec3 v, float w, float h) const;
};

struct Vertex { Vec3 p, n; ImVec2 uv; std::array<uint8_t, 4> bone{}, weight{255, 0, 0, 0}; };
struct Mesh {
    Ptr<ID3D11Buffer> vertices, indices;
    UINT count = 0;
    Vec3 low, high;
};
// A model of named parts with an optional skeleton
struct Bone {
    std::string name;
    int parent = -1;                    // always before its children
    Matrix rest, back;                  // from the frame of the bone (y along it) to the model, and the other way
};
struct Pose { std::vector<Matrix> skin, bones; };           // for Scene::Draw; where every bone is now, in the model
// What one bone does in its own frame: a turn (quaternion x y z w) and a movement
struct Joint {
    std::array<float, 4> q{0, 0, 0, 1};
    Vec3 move;
    Matrix Turn() const;
};
using Joints = std::vector<Joint>;                          // of a whole skeleton, in the order of its bones
Joints Mix(const Joints& a, const Joints& b, float t);      // between two poses
// A movement of a skeleton
struct Motion {
    std::vector<std::string> names;                         // of the bones
    int frames = 0;
    float fps = 30;
    std::vector<Joint> keys;                                // one frame after another
    float Seconds() const { return float(frames) / fps; }
    Joints At(float seconds, bool loop = true) const;       // between the frames; a loop goes from the last frame to the first
};
bool Load(Motion& motion, std::span<const std::byte> file);
struct Model {
    // look: red, green, blue as on the screen, roughness, metal, glow: what the material had in Blender
    struct Part { std::string name; Mesh mesh; std::array<float, 8> look{.6f, .6f, .6f, .5f}; };
    std::vector<Part> parts;
    std::vector<Bone> bones;
    Vec3 low, high;
    int Find(std::string_view bone) const;                  // -1: not there
    Part* Get(std::string_view part);
    // turn: what every bone does in its own frame before the rest (Matrix::Turn, Matrix::Move); shorter lists leave the others at rest
    Pose Posed(std::span<const Matrix> turn) const;
    Pose Posed(const Joints& joints) const;
};
// One picture that stands in the scene and always faces the camera
struct Sprite {
    Vec3 at;
    float size = .1f, turn = 0;
    ImU32 color = IM_COL32_WHITE;
    float kind = 0, more = 0;           // free for the material
};

struct Material {
    int shader = -1;
    enum Mode { Solid, Over, Add } mode = Solid;            // Over and Add do not write depth; colours are premultiplied
    ImTextureID texture[3]{};
    float p[32]{};
    Material& Set(int row, float x, float y = 0, float z = 0, float w = 0) {
        float* v = p + row * 4;
        v[0] = x, v[1] = y, v[2] = z, v[3] = w;
        return *this;
    }
    Material& Set(int row, ImU32 c) {
        const ImVec4 v = ImGui::ColorConvertU32ToFloat4(c);
        return Set(row, v.x, v.y, v.z, v.w);
    }
};

// The light of a scene in the rows 2 to 7 of a material, for `lit` in the shader: a lamp, a second one from behind, the surroundings
struct Light {
    Vec3 key{-.5f, .8f, .6f}, rim{.9f, .3f, -.6f};          // towards the lamps
    float power = 1.7f, rimPower = .9f;
    ImU32 color = rgb(255, 247, 236), rimColor = rgb(170, 192, 255), sky = rgb(158, 168, 186), side = rgb(108, 112, 122), floor = rgb(52, 52, 60);
    float gain = 1;                                         // of everything
    Material& On(Material& m) const;
};

class Scene {
public:
    static constexpr int maxBones = 64;
    bool Create(Gpu& gpu, UINT samples = 4);
    // body: "float4 shade(Point i) { ... }" returning premultiplied colour; scene.cpp says what it can use
    int AddMaterial(const char* name, std::string_view body);
    // A triangle list; without indices three vertices after another
    bool Make(Mesh& mesh, std::span<const Vertex> vertices, std::span<const uint32_t> indices = {});
    bool Load(Model& model, std::span<const std::byte> file);

    bool Begin(UINT w, UINT h, const Camera& camera, float seconds, const float (&clear)[4]);
    void Backdrop(const Material& material);                // fills the picture behind everything: i.world is the direction of the view
    void Draw(const Mesh& mesh, const Material& material, const Matrix& place = {}, std::span<const Matrix> bones = {});
    void Draw(const Model& model, const Light& light, const Matrix& place = {}, const Pose* pose = nullptr);     // every part with its own look
    void Draw(std::span<const Sprite> sprites, const Material& material);           // sort them from back to front for Over
    void End();
    ImTextureID Picture() const { return reinterpret_cast<ImTextureID>(result.picture.Get()); }
    bool Copy(Target& to) const;                            // keeps the finished picture (cards that are drawn once): Picture(to.picture.Get())
    UINT Width() const { return result.w; }
    UINT Height() const { return result.h; }

private:
    struct Frame { Matrix view, lens; float eye[4], size[4]; };             // size: width, height, seconds, -
    struct Object { Matrix place; float p[32]; float flags[4]; };           // flags: bones, -, -, -
    Gpu* gpu = nullptr;
    UINT samples = 4;
    int plain = -1;                                         // the material of models with their own look
    Camera camera;
    Ptr<ID3D11Texture2D> color, depth;
    Ptr<ID3D11RenderTargetView> target;
    Ptr<ID3D11DepthStencilView> depthView;
    Target result;
    Ptr<ID3D11VertexShader> vertex, spriteVertex, backVertex;
    Ptr<ID3D11InputLayout> layout, spriteLayout;
    Ptr<ID3D11Buffer> frame, object, bones, spriteBuffer;
    Ptr<ID3D11RasterizerState> raster;
    Ptr<ID3D11DepthStencilState> test[3];                   // write, only test, neither
    Ptr<ID3D11BlendState> blend[3];
    Ptr<ID3D11SamplerState> samplers[2];
    std::vector<Ptr<ID3D11PixelShader>> shaders;
    bool Size(UINT w, UINT h);
    bool Put(ID3D11Buffer* buffer, const void* data, size_t bytes);
    bool Use(const Material& m, const Matrix& place, float bones, int depthMode);
};
} // namespace rez
