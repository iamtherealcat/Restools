// A card of the Marketplace: two colours along the diagonal, as the linear-gradient(135deg) of CSS, under a shade that begins
// below the first line and grows downwards. p0, p1: the colours
float4 effect(Px i) {
    float2 d = i.at - box.zw * .5;
    float t = saturate(.5 + (d.x + d.y) / (box.z + box.w)), y = saturate(i.uv.y);
    float light = y < .5 ? lerp(1, .625, saturate((y - .14) / .36)) : lerp(.625, .19, y * 2 - 1);
    return float4(lerp(p[0].rgb, p[1].rgb, t) * light, 1);
}
