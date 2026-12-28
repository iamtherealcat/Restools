// The figure: two soft tones without a highlight, the same at every time of the day.
// p[0]: colour; p[1]: how much darker the shaded tone is, glow, 1: hair (a pale band where the light glides over it), metal; p[2]: towards the light
float4 shade(Point i) {
    float3 n = normalize(i.normal), v = normalize(eye.xyz - i.world), l = normalize(p[2].xyz);
    float to = dot(n, l) * .5 + .5, side = saturate(dot(n, v));
    float tone = smoothstep(.36, .64, to), depth = p[1].x;
    float3 c = p[0].rgb * float3(.885, .872, .905);
    float3 dark = c * c * (1 - depth) + c * (1 - depth) * (1 - c);          // the shaded tone is deeper in colour as well
    c = lerp(lerp(dark, c * (1 - depth), .6), c, tone);
    float3 h = normalize(l + v);
    float glide = pow(saturate(dot(n, h)), 18);
    c += (p[1].z * .16 + p[1].w * .3) * glide * lerp(c, 1, .35);
    c *= 1 - .10 * pow(1 - side, 3);
    return float4(lerp(c, p[0].rgb, saturate(p[1].y)), 1);
}
