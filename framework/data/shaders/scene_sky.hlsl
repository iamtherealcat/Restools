// The colours of the picture by the height on the pane. tex0: for each time of the day a column for the sides and one for the middle.
// p0: units per pixel, the corner of the pane in the picture (pixels), column; p1: height of the pane
float4 shade(Point i) {
    float2 at = (i.pos.xy - p[0].yz) * p[0].x;
    float k = (at.x - 210.9) / 182, v = at.y / p[1].x;
    float3 side = tex0.SampleLevel(linearClamp, float2((p[0].w + .5) / 8, v), 0).rgb, middle = tex0.SampleLevel(linearClamp, float2((p[0].w + 1.5) / 8, v), 0).rgb;
    return float4(lerp(middle, side, k * k), 1);
}
