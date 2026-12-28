// A snowflake: six arms with round ends, each with two twigs. As in the reference its picture exists in several sizes and the
// next smaller one is taken at once, so a flake gets softer with the distance and jumps back to a sharper one when it comes near.
float arm(float2 v, float2 a, float2 b) {
    float2 d = b - a;
    return length(v - a - d * saturate(dot(v - a, d) / dot(d, d)));
}
float flake(float2 v) {
    float a = atan2(v.x, v.y), w = 3.14159265 / 3;
    a = abs(a - w * round(a / w));
    float2 q = float2(sin(a), cos(a)) * length(v);          // one half arm along y
    return min(arm(q, 0, float2(0, .935)), arm(q, float2(0, .6), float2(.187, .8)));
}
float4 shade(Point i) {
    float2 v = (i.uv * 2 - 1) * 1.5;                        // room for the soft edge
    float reach = 667 / (size.y * (fwidth(v.y) + 1e-5));    // length of an arm, in pixels of the reference
    float texel = reach < 6.65 ? .149 : reach < 13.3 ? .0745 : .0372;
    float soft = .93 * sqrt(.42 / (reach * reach) + texel * texel), sum = 0, all = 0;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
        float share = exp(-.405 * (x * x + y * y));
        sum += share * saturate((.069 - flake(v + float2(x, y) * soft)) / soft + .5), all += share;
    }
    float strong = reach < 6.65 ? lerp(.8, 1, saturate((reach - 2) / 2.4)) : reach < 13.3 ? .88 : .8;
    return float4(i.color.rgb, 1) * i.color.a * strong * sum / all;
}
