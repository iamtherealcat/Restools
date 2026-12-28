// Colours that the user chooses: a gradient of two over a chequered ground, the field of a hue, the rail of all hues. They blend
// as on the screen of the original, in Display P3, and are seen through its profile (config/seen.hpp).
// p[0], p[1]: the colours, p[2]: direction (x, y), width of a cell of the ground in pixels (0: no ground), kind: 0 gradient,
// 1 field from white to p[0] and down to black, 2 rail; p[3], p[4]: the two greys of the ground; p[5].x: how steep the gradient is
static const float3x3 widen = {.8225, .1774, 0, .0332, .9669, 0, .0171, .0724, .9108};
static const float3x3 narrow = {1.2249, -.2247, 0, -.0420, 1.0419, 0, -.0197, -.0786, 1.0979};
float3 wide(float3 c, float gamma) {
    c = mul(widen, pow(saturate(c), gamma));
    return c <= .0031308 ? c * 12.92 : 1.055 * pow(c, 1 / 2.4) - .055;
}
float3 seen(float3 c) {
    c = c <= .04045 ? c / 12.92 : pow((c + .055) / 1.055, 2.4);
    return pow(saturate(mul(narrow, c)), 1 / 1.961);
}
float3 rainbow(float h) { return saturate(abs(frac(h + float3(0, 2, 1) / 3) * 6 - 3) - 1); }
float4 effect(Px i) {
    if (p[2].w > 1.5) {
        // twelve colours with blends between them, given by their numbers: 2.224 does to a half what the profile does
        float h = saturate(i.uv.x) * 12, k = min(floor(h), 11);
        return float4(seen(lerp(wide(rainbow(k / 12), 2.224), wide(rainbow((k + 1) / 12), 2.224), h - k)), 1);
    }
    if (p[2].w > .5) return float4(seen(lerp(float3(1, 1, 1), wide(p[0].rgb, 1.961), saturate(i.uv.x)) * saturate(1 - i.uv.y)), 1);
    float2 dir = p[2].xy, at = i.at - box.zw * .5;
    float t = saturate(dot(at, dir) / (abs(dir.x) * box.z + abs(dir.y) * box.w) * p[5].x + .5);
    float4 c = lerp(float4(wide(p[0].rgb, 1.961), 1) * p[0].a, float4(wide(p[1].rgb, 1.961), 1) * p[1].a, t);
    if (p[2].z <= 0) return float4(seen(c.rgb / max(c.a, .001)) * c.a, c.a);
    float2 k = floor(i.at / p[2].z);
    float3 ground = frac((k.x + k.y) * .5) > .25 ? p[4].rgb : p[3].rgb;
    return float4(seen(c.rgb + wide(ground, 1.961) * (1 - c.a)), 1);
}
