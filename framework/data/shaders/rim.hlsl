// A card on a rim of thick glass: the rim shows, blurred, what lies further inside behind the card.
// p[0]: the card in the rectangle (left, top, right, bottom), p[1]: colour of the card
// p[2]: radius of the card, how far the rim looks inside, share of the picture behind, light of the glass
float4 effect(Px i) {
    float inside = saturate(.5 - corner(i.at - p[0].xy, p[0].zw - p[0].xy, p[2].x));
    float2 way = (box.zw * .5 - i.at) / (box.zw * .5);                              // to the middle, the longer the closer the edge
    way = sign(way) * pow(abs(way), 12);
    float3 behind = backdrop.Sample(linearClamp, (i.pos.xy + way * p[2].y) * screen.zw).rgb;
    return float4(lerp(lerp(p[1].rgb, behind, p[2].z) + p[2].w, p[1].rgb, inside), 1);
}
