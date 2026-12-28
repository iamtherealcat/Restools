// One of the things that fly around the weapon. i.local: which kind, a number of its own; i.color.a: how strongly it is seen
float stroke(float2 v, float2 a, float2 b) { float2 d = b - a; return length(v - a - d * saturate(dot(v - a, d) / dot(d, d))); }
float4 shade(Point i) {
    int kind = int(i.local.x + .5);
    float2 v = i.uv * 2 - 1, u = abs(v);
    float3 c = i.color.rgb;
    float r = length(v), px = fwidth(v.x), light = i.color.a, a = 0;
    if (kind == 0) {                                      // a star with four thin arms: only light, it covers nothing
        float arms = pow(u.x, .60) + pow(u.y, .60), k = saturate((1.02 - arms) * 2.1), core = saturate(1.2 - r * 5.5);
        return float4(c * (k + exp(-r * r * 7) * .22) + .16 * core, 0) * light;
    }
    if (kind == 1 || kind == 7) {                         // a soft cloud
        a = saturate((exp(-r * r * 4.2) - .015) / .985) * light;
        return float4(c, 1) * a;
    }
    if (kind == 2 || kind == 3) {                         // a glowing point
        float core = saturate((.26 - r) / max(px, .04) + .5), halo = exp(-r * r * 5.5) - .004;
        return float4(c * saturate(halo) * (kind == 2 ? .75 : .6) + lerp(c, 1, .55) * core, core * .5) * light;
    }
    if (kind == 4) {                                      // a crystal of three strokes
        [unroll] for (int k = 0; k < 3; k++) {
            float2 e = float2(cos(k * 1.0472), sin(k * 1.0472)) * .86;
            a = max(a, saturate((.085 - stroke(v, -e, e)) / px + .5));
        }
        return float4(c, 1) * a * light;
    }
    if (kind == 5) {                                      // a spark, drawn out in the direction of its flight
        a = exp(-v.x * v.x * 5) * exp(-v.y * v.y * 52);
        return float4(c * 1.25, .25) * a * light;
    }
    // a petal that turns over while it falls: seen from the side it is only a line
    float flat_ = cos(i.local.y), wide = max(abs(flat_), .12);
    float2 q = float2(v.x / wide, v.y);
    float edge = .60 * sqrt(saturate(1 - pow(abs(q.y + .06) / .92, 2.4))) * (1 + .18 * q.y);          // half its width at this height
    float notch = saturate((abs(q.x) * .9 + .80 - q.y) * 9);
    a = saturate((edge - abs(q.x)) * wide / px + .5) * notch;
    c *= (flat_ > 0 ? 1 : .88) * (1.04 - .16 * saturate(q.y * .5 + .5)) * (.94 + .06 * smoothstep(.02, .1, abs(q.x)));
    return float4(c, 1) * a * light;
}
