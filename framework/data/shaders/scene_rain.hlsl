// A drop: a line of the same strength from end to end, soft at its sides. kind: half its width as a share of half the length
float4 shade(Point i) {
    float2 v = abs(i.uv * 2 - 1);
    float px = fwidth(i.uv.x) * 2 + 1e-5;
    return float4(i.color.rgb, 1) * i.color.a * saturate(1 - v.x / (i.local.x + 1.5 * px)) * saturate((1 - v.y) / (3 * px));
}
