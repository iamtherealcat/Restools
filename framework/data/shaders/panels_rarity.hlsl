// The ground of a skin in the colours of its rarity. p0: the colour, p1: the ground; p2: x 0 a card, 1 the wide banner, y pixels per unit
float4 effect(Px i) {
    float k;
    if (p[2].x < .5) {                                   // as linear-gradient(135deg, colour 0, ground 54%, ground 82%, 62% colour 100%)
        float t = saturate((i.at.x + i.at.y) / (box.z + box.w));
        k = max(1 - t / .54, .62 * (t - .82) / .18);
    } else {                                             // light in two of the corners
        float2 a = i.at / p[2].y, b = (box.zw - i.at) / p[2].y;
        k = max(.96 * (1 - length(a * float2(.86, 1)) / 67.5), .68 * (1 - length(b * float2(.7, 1)) / 56));
    }
    return float4(lerp(p[1].rgb, p[0].rgb, saturate(k)), 1);
}
