// What flies around the weapon, one still picture for each kind. p0: x which one, y pixels per unit; the tile is 84.6 units
static const float3 stars[9] = {float3(16.5, 7.2, 4.8), float3(30.2, 13, 9.8), float3(35.6, 9, 4.6), float3(61.5, 21, 9.8), float3(57.4, 36.6, 6.8), float3(60.5, 42, 10), float3(10.4, 42.6, 6), float3(36.3, 53, 8.4), float3(43.7, 58, 8.2)};
static const float3 embers[14] = {float3(48.8, 3.7, 4.4), float3(22.3, 9.9, 4.2), float3(29.4, 12.8, 4.4), float3(51.7, 14.9, 3.4), float3(20.9, 15.3, 4.4), float3(70.6, 21.1, 3), float3(34.1, 21.4, 2.8), float3(64.8, 23.1, 3), float3(63.6, 27.3, 2.7),
                                  float3(20.2, 29.7, 3.7), float3(51.9, 32.2, 3.5), float3(46.7, 32.6, 3.2), float3(51.6, 53.6, 3.3), float3(54.3, 62.6, 4.6)};
static const float4 flies[6] = {float4(56.1, 10.9, 5.6, 1.2), float4(11.4, 14.8, 5, 1), float4(14.4, 21.7, 5, 1), float4(20.2, 43.2, 5.6, 1.2), float4(27.7, 52.3, 5, .95), float4(61.2, 54.1, 5.3, 1)};
static const float3 flakes[7] = {float3(45.2, 12, 6.6), float3(45.7, 23.3, 5.4), float3(59.6, 15.9, 4.4), float3(68.6, 11, 6.5), float3(33.7, 36.4, 6.1), float3(41.7, 41.2, 5.1), float3(23.2, 44.5, 4.8)};
static const float2 rays[32] = {
    float2(7.4, 18.9), float2(18.1, 14.4), float2(28.9, 15.2), float2(38.9, 10.2), float2(49.4, 7.9), float2(59.4, 13.2), float2(70.6, 8.2), float2(80.9, .7),
    float2(7.4, 33.2), float2(18.1, 27.7), float2(28.9, 24.7), float2(38.9, 18.2), float2(49.4, 14.4), float2(59.4, 13.2), float2(70.6, 11.7), float2(80.9, 9.7),
    float2(7.4, 29.7), float2(18.1, 29.2), float2(28.9, 26.4), float2(38.9, 27.7), float2(49.4, 26.4), float2(59.4, 29.2), float2(70.6, 34.2), float2(80.9, 26.7),
    float2(7.4, 30.7), float2(18.1, 33.4), float2(28.9, 38.9), float2(38.9, 41.2), float2(49.4, 46.7), float2(59.4, 39.9), float2(70.6, 46.2), float2(80.9, 45.4)};
static const float3 leaves[9] = {float3(38.2, 18.6, -28), float3(61.4, 21.7, 62), float3(73.8, 22.2, -52), float3(71.7, 27.9, 32), float3(30.7, 26.8, 60), float3(45.3, 26.1, -45), float3(16.4, 41.9, 55), float3(45.7, 49.1, -86), float3(53.4, 50.4, -4)};
// soft round spots: place, size, how much light each of them holds back
static const float4 mist[15] = {float4(47.3, 18.5, 7.8, 1.47), float4(43.5, 34.4, 9.1, 2.43), float4(34.1, 56.5, 7, 2.36), float4(49.3, 61.4, 7.7, 1.18), float4(61.9, 30.1, 6.3, 1.51), float4(26.9, 19.5, 7.9, .55), float4(-4.3, 47.7, 10.7, 1.31), float4(11.1, 15.6, 9.6, .44),
                                float4(66.8, 50.8, 9.7, 1.11), float4(24.4, 50.3, 9.2, .99), float4(50.8, 45.4, 4.4, -8.62), float4(64.1, 18, 6.7, 1.95), float4(50, 45.5, 5, 10.57), float4(16.7, 17.8, 3.5, -.31), float4(66.4, 50.6, 6.3, -.85)};
static const float4 veil[7] = {float4(32.5, 19.7, 7, 1.01), float4(19.4, 31.2, 7.6, .39), float4(36.8, 36.5, 4.8, 1.1), float4(44.4, 43.7, 4.1, 1.06), float4(41.8, 53, 6.3, .8), float4(63.9, 55.8, 6, .64), float4(50.2, 54.5, 6.5, .87)};
static const float2 place[8] = {float2(.31, .53), float2(-.5, .94), float2(-.78, .31), float2(-.69, .31), float2(.22, -.12), float2(-.31, -.53), float2(-.69, -.16), float2(-.75, -.45)};      // of each picture in its tile
float seg(float2 v, float2 a, float2 b) { float2 d = b - a; return length(v - a - d * saturate(dot(v - a, d) / dot(d, d))); }

float4 effect(Px i) {
    float z = p[0].y;
    int kind = int(p[0].x + .5), n;
    float2 v = i.at / z - place[kind];                   // units
    float3 c = 0;
    float a = 0;                                         // colour and how much of it covers the ground
    if (kind == 0) {
        float glow = 0;
        [loop] for (n = 0; n < 9; n++) {
            float r = stars[n].z;
            float2 d = abs(v - stars[n].xy), wide = (.75 + .1 * r) * saturate(1 - d / r) + .12;    // of the two arms at this place
            glow = max(glow, smoothstep(r + 3, 0, length(d)) * saturate(r / 14 + .3));
            a = max(a, max(saturate(.5 + (wide.x - d.y) * z) * saturate((r - d.x) * z + .5), saturate(.5 + (wide.y - d.x) * z) * saturate((r - d.y) * z + .5)));
            a = max(a, saturate(1.6 - length(d) * 8 / r));
        }
        c = lerp(float3(.31, .27, .47), 1, a), a = max(a, glow);
    } else if (kind == 1) {
        [loop] for (n = 0; n < 15; n++) { float2 d = (v - mist[n].xy) / mist[n].z; a += mist[n].w * exp(-dot(d, d) * .5); }
        c = .663, a = saturate((1 - exp(-a)) * (.93 + .14 * fbm(v * .11 + 3)));
    } else if (kind == 2) {
        [loop] for (n = 0; n < 14; n++) {
            float d = length(v - embers[n].xy) / embers[n].z, light = saturate(1.06 * exp(-d * d * 1.9) - .03) * .82, core = exp(-d * d * 11) * saturate(embers[n].z * .4 - .6);
            float3 tint = lerp(float3(.75, .33, .12), float3(.93, .66, .38), core);
            c = lerp(c, tint, light / max(light + a * (1 - light), 1e-3)), a = light + a * (1 - light);
        }
    } else if (kind == 3) {
        [loop] for (n = 0; n < 6; n++) {
            float r = length(v - flies[n].xy), light = pow(saturate(1.12 - r / flies[n].z), 1.2) * .92 * flies[n].w, core = exp(-r * r * .45) * saturate(flies[n].w);
            if (max(light, core) > a) c = lerp(float3(.56, .59, .235), float3(1, 1, .72), core);
            a = max(a, saturate(max(light, core)));
        }
    } else if (kind == 4) {
        [loop] for (n = 0; n < 7; n++) [loop] for (int k = 0; k < 3; k++) {
            float2 e = float2(cos(k * 1.0472), sin(k * 1.0472)) * flakes[n].z;
            a = max(a, saturate(.5 + (.5 - seg(v, flakes[n].xy - e, flakes[n].xy + e)) * z));
        }
        c = 1, a *= .84;
    } else if (kind == 5) {
        [loop] for (n = 0; n < 32; n++) if (n % 8 != 7) a = max(a, saturate(.5 + (.72 - seg(v, rays[n], rays[n + 1])) * z));
        c = float3(.82, .76, .97);
    } else if (kind == 6) {
        [loop] for (n = 0; n < 9; n++) {
            float t = radians(leaves[n].z);
            float2 d = v - leaves[n].xy;
            d = float2(cos(t) * d.x + sin(t) * d.y, cos(t) * d.y - sin(t) * d.x);
            a = max(a, saturate(.5 + (1 - length(d / float2(4.2, 2.45))) * 2.9 * z));
        }
        c = float3(1, .765, .824);
    } else {
        [loop] for (n = 0; n < 7; n++) { float2 d = (v - veil[n].xy) / veil[n].z; a += veil[n].w * exp(-dot(d, d) * .5); }
        c = float3(.29, .122, .588), a = 1 - exp(-a);
    }
    return float4(c, 1) * a;
}
