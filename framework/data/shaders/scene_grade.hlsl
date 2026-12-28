// The look of an installed ambience: stronger colours, darker sides, a glow around everything bright.
// tex0: the scene, tex1: its bright parts, blurred
// p0: part of the pictures that is shown   p1: how far colours below and above the grey of a point move away from it, how much
// the dark ones sink   p2: glow, darker at the sides above and below, share of the look   p3: tint
float3 light(float3 c) { return pow(max(c, 0), 2.2); }
float4 effect(Px i) {
    float2 uv = lerp(p[0].xy, p[0].zw, i.uv);
    float3 plain = tex0.Sample(linearClamp, uv).rgb, c = plain;
    float grey = dot(c, 1 / 3.);
    float3 away = c - grey;
    c += away * lerp(p[1].x, p[1].y, step(0, away)) - p[1].z * step(0, away);
    float side = abs(i.uv.x * 2 - 1);
    c *= p[3].rgb * (1 - smoothstep(.35, 1, side) * lerp(p[2].y, p[2].z, smoothstep(.35, .75, i.uv.y)));
    c = light(c) + tex1.Sample(linearClamp, uv).rgb * p[2].x;
    return float4(lerp(plain, pow(saturate(c), 1 / 2.2), p[2].w), 1);
}
