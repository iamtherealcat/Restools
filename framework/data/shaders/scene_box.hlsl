// The box around the figure as lines with a dark border, or its area.
// p[0]: kind, half the width of a line, width of its border, radius; p[1], p[2]: the colours of the gradient
// p[3]: the rectangle around the box, its corner and 1 / its size; p[4]: direction of the gradient, share of the short arms
// p[5..12]: corners (x, y, distance), bit 0: right, bit 1: up, bit 2: towards the viewer. Cylinder: middle and two radii of the
// ring on the floor and of the upper one, multiplied by the distance, then the two lines at its sides
// Pixels everywhere.
float along(float2 p, float2 a, float2 b) { float2 d = b - a, q = p - a; return length(q - d * saturate(dot(q, d) / max(dot(d, d), 1e-4))); }
float2 between(float3 a, float3 b, float t) { return lerp(a.xy * a.z, b.xy * b.z, t) / lerp(a.z, b.z, t); }
float2 on(float3 m, float3 a, float3 b, float turn) { float3 q = m + a * cos(turn) + b * sin(turn); return q.xy / q.z; }
float edge(float2 p, float3 a, float3 b, float share) {
    if (share >= .5) return along(p, a.xy, b.xy);
    return min(along(p, a.xy, between(a, b, share)), along(p, b.xy, between(b, a, share)));
}
float4 effect(Px i) {
    float2 at = i.pos.xy, uv = (at - p[3].xy) * p[3].zw;
    float4 c = lerp(p[1], p[2], saturate(dot(uv - .5, p[4].xy) + .5));
    float2 size = 1 / p[3].zw, q = abs(uv - .5) * size - size / 2 + p[0].w;
    float d = 1e4, round = length(max(q, 0)) + min(max(q.x, q.y), 0) - p[0].w;
    int kind = int(p[0].x);
    if (kind == 0) return float4(c.rgb, 1) * c.a * saturate(.5 - round);
    if (kind == 1) d = abs(round);
    else if (kind == 2) {
        [unroll] for (int k = 0; k < 4; k++) {
            float2 a = p[3].xy + float2(k & 1, k >> 1) * size, way = float2(k & 1 ? -1 : 1, k >> 1 ? -1 : 1) * size.x * p[4].z;
            d = min(d, min(along(at, a, a + float2(way.x, 0)), along(at, a, a + float2(0, way.y))));
        }
    } else if (kind == 3) {
        [unroll] for (int n = 0; n < 4; n++) {
            int a = n, b = (n & 1) | (n & 2) << 1, e = n << 1;
            d = min(d, edge(at, p[5 + b].xyz, p[7 + b].xyz, p[4].z));        // upright
            d = min(d, edge(at, p[5 + e].xyz, p[6 + e].xyz, p[4].z));        // across
            d = min(d, edge(at, p[5 + a].xyz, p[9 + a].xyz, p[4].z));        // in depth
        }
    } else {
        [unroll] for (int ring = 0; ring < 6; ring += 3) {
            float2 a = on(p[5 + ring].xyz, p[6 + ring].xyz, p[7 + ring].xyz, 0);
            [loop] for (int k = 1; k <= 48; k++) { float2 b = on(p[5 + ring].xyz, p[6 + ring].xyz, p[7 + ring].xyz, k * .1308997); d = min(d, along(at, a, b)); a = b; }
        }
        d = min(d, min(along(at, p[11].xy, p[11].zw), along(at, p[12].xy, p[12].zw)));
    }
    float core = saturate(p[0].y + .5 - d) * c.a, border = saturate(p[0].y + p[0].z + .5 - d) * .6 * c.a;
    return float4(c.rgb * core, core + border * (1 - core));
}
