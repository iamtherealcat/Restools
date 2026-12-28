// The floor with its lines, the soft shadow on it, and its far edge. tex0: the colours of the sky (scene_sky.hlsl), tex1: the shadow.
// p0, p1.x: as for the sky; p1.y: the row where the floor begins to be the floor; p1.z: pixels per unit
// p2: distance where the lines end, length of their fade, strength; p3: strength of the grey lines, of the shadow
// p4: middle of the shadow on the floor, 1 / its size
float cover(float v, float half_) {                     // how much of the pixel a line at every whole number covers
    float d = abs(frac(v - .5) - .5) / fwidth(v);
    return saturate(half_ + .5 - d);
}
float alone(float v, float half_) { return saturate(half_ + .5 - abs(v) / fwidth(v)); }
float4 shade(Point i) {
    float2 at = (i.pos.xy - p[0].yz) * p[0].x, g = i.local.xz;
    float k = (at.x - 210.9) / 182, v = max(at.y, p[1].y) / p[1].x;
    float3 side = tex0.SampleLevel(linearClamp, float2((p[0].w + .5) / 8, v), 0).rgb, middle = tex0.SampleLevel(linearClamp, float2((p[0].w + 1.5) / 8, v), 0).rgb;
    float3 c = lerp(middle, side, k * k);
    if (p[3].y > 0) {
        float2 s = (g - p[4].xy) * p[4].z;
        float dark = 0;
        [unroll] for (int n = 0; n < 24; n++) {
            float a = n * 2.39996, r = sqrt((n + .5) / 24) * p[4].w;
            dark += tex1.SampleLevel(linearClamp, float2(s.x, -s.y) + .5 + float2(cos(a), sin(a)) * r, 0).a;
        }
        c *= 1 - p[3].y * dark / 24;
    }
    float width = p[1].z, d = length(i.world - eye.xyz), fade = saturate((p[2].x - d) / p[2].y) * p[2].z;
    float grey = max(cover(g.x, width), cover(g.y, width)), away = alone(g.x, width), across = alone(g.y, width);
    c = lerp(c, 1, grey * p[3].x * fade * (1 - max(away, across)));
    c = lerp(c, float3(.95, .51, .61), across * .5 * fade);
    c = lerp(c, float3(.735, .84, .44), away * .6 * fade);
    return float4(c, 1);
}
