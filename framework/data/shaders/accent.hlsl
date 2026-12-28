// the accent as an area: three colours from left to right. p[0..2]: the colours
// Over it lies the very weak picture of crumpled paper that every accent area of the reference shows. It covers the area like a
// background picture: from the middle, as wide as the area, at least 16:9 of its height.
float rough(float2 c) {
    float3 v = frac(c.xyx * .1031);
    v += dot(v, v.yzx + 33.33);
    return frac((v.x + v.y) * v.z);
}
float soft(float2 at) {
    float2 c = floor(at), f = at - c;
    f *= f * (3 - 2 * f);
    return lerp(lerp(rough(c), rough(c + float2(1, 0)), f.x), lerp(rough(c + float2(0, 1)), rough(c + 1), f.x), f.y);
}
static const int creases = 8;
static const float4 ends[creases] = {{.17, .035, .235, -.03}, {.235, -.03, .32, -.05}, {.31, -.03, .25, .06}, {-.42, .03, -.34, -.06}, {-.34, -.06, -.26, -.05}, {-.36, .075, -.27, .02}, {-.1, -.1, .03, -.14}, {.02, .15, .16, .1}};
static const float2 looks[creases] = {{.7, .010}, {.7, .010}, {.45, .007}, {.4, .011}, {.4, .009}, {.45, .012}, {.4, .014}, {.4, .014}};        // how dark, how wide
float paper(float2 at) {
    float2 bent = float2(soft(at * 13 + float2(5, 2)), soft(at * 13 + float2(29, 47))) - .5, q = at * 9 + bent * 1.1 + float2(23, 8);
    float light = -1.6, k = 1.81;
    for (int i = 0; i < 4; i++) light += k * soft(q), q = float2(q.x * 1.6 + q.y * 1.2 + 7.3, q.y * 1.6 - q.x * 1.2 + 3.1), k /= 2;
    at += bent * .045;
    for (int n = 0; n < creases; n++) {                               // each is dark with a lighter lower side
        float2 d = ends[n].zw - ends[n].xy, a = at - ends[n].xy;
        float w = looks[n].y, side = (a.x * d.y - a.y * d.x) / length(d) / w, far = length(a - d * saturate(dot(a, d) / dot(d, d))) / w;
        light -= looks[n].x * exp(-far * far) * clamp(1 - side, -.45, 1.6);
    }
    at -= float2(-.325, -.02);                                        // a curl: light arcs around one place
    float r = length(at);
    return light + .55 * saturate(.35 - at.y / (r + .001)) * (exp(-pow((r - .022) / .006, 2)) + exp(-pow((r - .045) / .007, 2)));
}
float4 effect(Px i) {
    float x = saturate(i.uv.x) * 2;
    float4 c = x < 1 ? lerp(p[0], p[1], x) : lerp(p[1], p[2], x - 1);
    c.rgb = saturate(c.rgb + .02 * paper((i.at - box.zw / 2) / max(box.z, box.w * 1.78)));
    return float4(c.rgb * c.a, c.a);
}
