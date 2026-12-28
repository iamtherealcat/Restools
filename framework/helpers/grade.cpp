#include "../headers/grade.hpp"
#include "../headers/host.hpp"
#include "../data/scene_ids.h"

namespace reztools {
namespace {
struct Look {
    World world;
    float below, above, sink;                                   // of the colours, see scene_grade.hlsl
    float glow, high, low;
    ImU32 tint;
};
constexpr Look looks[]{
    {{1, 0, false, false}, .45f, .13f, .016f, .83f, .12f, .04f, rgb(255, 255, 255)},        // Sunset Boulevard, as measured
    {{3, 0, false, true}, .50f, .22f, .010f, 1.2f, .18f, .12f, rgb(255, 232, 255)},         // Neon Nights
    {{0, 2, true, false}, .10f, .05f, .000f, .55f, .10f, .06f, rgb(226, 240, 255)},          // Arctic Silence
    {{0, 1, true, true}, -.25f, -.25f, .020f, .40f, .26f, .20f, rgb(250, 240, 226)}};        // Rainy Dust
constexpr UINT part = 4;                                        // the small pictures have a quarter of the size
// a bell over 24 points on both sides, two of them with one look at the picture
constexpr const char* blur = "float4 shade(Point i) {\n"
                             "    float2 uv = i.pos.xy / size.xy, step_ = WAY / size.xy;\n"
                             "    float4 c = tex0.SampleLevel(linearClamp, uv, 0);\n"
                             "    float all = 1;\n"
                             "    [loop] for (int k = 1; k < 24; k += 2) {\n"
                             "        float at = k + .5, much = exp(-at * at / (2 * p[0].x * p[0].x)) * 2;\n"
                             "        c += (tex0.SampleLevel(linearClamp, uv + step_ * at, 0) + tex0.SampleLevel(linearClamp, uv - step_ * at, 0)) * much;\n"
                             "        all += 2 * much;\n"
                             "    }\n"
                             "    return c / all;\n"
                             "}";
std::string Blur(const char* way) {
    std::string text = blur;
    return text.replace(text.find("WAY"), 3, way);
}
} // namespace

bool Grade::Start(Gpu& gpu) {
    if (!bright.Create(gpu, 1) || !across.Create(gpu, 1) || !down.Create(gpu, 1)) return false;
    pick = bright.AddMaterial("bright", "float4 shade(Point i) {\n"
                                        "    float2 uv = i.pos.xy / size.xy, one = .25 / size.xy;\n"
                                        "    float3 c = 0;\n"
                                        "    [loop] for (int k = 0; k < 4; k++) {\n"
                                        "        float3 q = toLinear(tex0.SampleLevel(linearClamp, uv + one * (float2(k & 1, k >> 1) * 2 - 1), 0).rgb);\n"
                                        "        c += q * smoothstep(.22, .5, dot(q, float3(.2126, .7152, .0722))) * lerp(.53, 1, saturate(1.25 - 1.5 * min(q.r, min(q.g, q.b)) / (max(q.r, max(q.g, q.b)) + 1e-4)));\n"
                                        "    }\n"
                                        "    return float4(c / 4, 1);\n"
                                        "}");
    blurAcross = across.AddMaterial("across", Blur("float2(1, 0)")), blurDown = down.AddMaterial("down", Blur("float2(0, 1)"));
    return pick >= 0 && blurAcross >= 0 && blurDown >= 0 && gpu.AddShader("scene_grade", ResourceText(SCENE_GRADE));
}

void Grade::Set(int ambience, World& world) {
    if (ambience == look) return;
    look = ambience < int(std::size(looks)) ? ambience : -1;
    if (look >= 0) world = looks[look].world;
}

void Grade::Show(const Canvas& c, Box pane, float radius, const Scene& scene, ImVec2 uv0, ImVec2 uv1) {
    if (look < 0) return c.Picture(scene.Picture(), pane, radius, white, uv0, uv1);
    const UINT w = scene.Width() / part, h = scene.Height() / part;
    const Camera any;
    const auto pass = [&](Scene& to, int shader, ImTextureID from) {
        if (!to.Begin(w, h, any, 0, {0, 0, 0, 1})) return;
        Material m;
        m.shader = shader, m.texture[0] = from;
        m.Set(0, 3.5f * c.z);
        to.Backdrop(m);
        to.End();
    };
    pass(bright, pick, scene.Picture());
    pass(across, blurAcross, bright.Picture());
    pass(down, blurDown, across.Picture());
    const Look& l = looks[look];
    Quad q = c.Make(pane, radius, c.ctx->gpu ? c.ctx->gpu->Shader("scene_grade") : -1);
    q.texture[0] = scene.Picture(), q.texture[1] = down.Picture();
    c.Effect(q.Set(0, uv0.x, uv0.y, uv1.x, uv1.y).Set(1, l.below, l.above, l.sink).Set(2, l.glow, l.high, l.low, 1).Set(3, l.tint));
}
} // namespace reztools
