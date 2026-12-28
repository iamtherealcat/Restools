// The switch of a row: a track, a ring that travels in it, and the light the ring throws on the track while it is on.
// p[0]: colour of the track, p[1]: of the ring, p[2]: accent, p[3]: middle of the ring (x, y), 1 while it is on, pixels per unit
// p[4]: outer radius of the ring, width of its line, tint of the hole; p[5]: reach and strength of the light, margin around the
// track, radius of the track
float4 effect(Px i) {
    float on = p[3].z, d = length(i.at - p[3].xy) - p[4].x;                         // d: from the outer edge of the ring
    float a = saturate(.5 - corner(i.at - p[5].z, box.zw - 2 * p[5].z, p[5].w));
    float3 c = lerp(p[0].rgb, p[2].rgb, on * p[5].y * saturate(1 - max(d, 0) / p[5].x));
    float hole = saturate(.5 - (d + p[4].y));
    c = lerp(c, lerp(p[0].rgb, p[2].rgb, on * p[4].z), hole);
    float ring = saturate(.5 - d) * (1 - hole);
    c = lerp(c, p[1].rgb, ring);
    a = max(a, ring);
    return float4(c * a, a);
}
