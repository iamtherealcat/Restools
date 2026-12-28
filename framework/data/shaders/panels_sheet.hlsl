// The paper of the popover: a dark tint over the blurred picture of what lies behind it. Where the menu has drawn nothing the
// desktop shows through, which cannot be blurred, so the paper covers more there.
// p0: colour and how much it covers the picture, p1.x: how much it covers the desktop
float4 effect(Px i) {
    float4 b = backdrop.Sample(linearClamp, i.pos.xy * screen.zw);
    float through = 1 - p[0].a, cover = lerp(p[1].x, 1, b.a);
    return float4(b.rgb * through + p[0].rgb * (cover - b.a * through), cover);
}
