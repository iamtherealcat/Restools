// A ball in each of the four materials, lit as the radial gradients of CSS do it. p0: x which one, y pixels per unit
float3 steps(float t, float3 a, float3 b, float3 c, float3 d, float3 at) {
    return t < at.x ? lerp(a, b, t / at.x) : t < at.y ? lerp(b, c, (t - at.x) / (at.y - at.x)) : lerp(c, d, saturate((t - at.y) / (at.z - at.y)));
}
float4 effect(Px i) {
    float r = (p[0].x == 2 ? 21.75 : 21.2) * p[0].y, d = length(i.at - box.zw * .5), t = d / r, in_ = saturate(r - d + .5);
    float2 q = (i.at - box.zw * .5) / p[0].y;           // units from the middle
    int kind = int(p[0].x + .5);
    float3 c = float3(.502, .227, .925);
    if (kind == 1) {
        c = steps(length(q + 7.8), float3(.969, .965, 1), float3(.816, .812, .851), float3(.541, .541, .604), float3(.29, .29, .337), float3(8, 20, 30));
    } else if (kind == 2) {
        c = steps(t, float3(.110, .149, .212), float3(.157, .204, .275), float3(.212, .275, .376), float3(.23, .29, .39), float3(.4, .9, 1));
        c = lerp(c, float3(.612, .639, .706), saturate(1.15 - abs(d - r + .65 * p[0].y) / p[0].y));
        float spot = length((q - float2(-6.5, -10)) / float2(5.25, 3.5));
        c = lerp(c, float3(.863, .914, .949), saturate((1 - spot) * 3.5 * p[0].y + .5));
    } else if (kind == 3) {
        c = steps(t, float3(1, .972, 1), float3(1, .741, .965), float3(.996, .596, .914), float3(.949, .498, .855), float3(.45, .75, 1));
        float glow = max(0, d / p[0].y - 21);            // units outside
        float3 light = steps(glow, float3(.41, .14, .37), float3(.208, .098, .188), float3(.086, .063, .094), float3(.063, .063, .071), float3(8, 12, 15));
        return float4(lerp(light, c, in_), 1) * (glow < 15 ? 1 : 0);
    }
    return float4(c, 1) * in_;
}
