// A weapon from the side in one of the finishes. tex0: red the distance to its outline (0.5 on it, 5 units from 0 to 1), green its
// shape out of focus, for the shadow. p0: x the finish, y pixels per unit of its tile, z strength of the shadow, w light of the outline;
// p1: its upper end (tile units from the middle), its height, width of the lines, how far down it is lit (1: softly, all the way);
// p2, p3: the body above and below; p4: colour of the drawing, p5 to p7: the colours that lead to it on the stripes
float seg(float2 v, float4 l) { float2 d = l.zw - l.xy; return length(v - l.xy - d * saturate(dot(v - l.xy, d) / dot(d, d))); }
// tables: lines in units of a card of the Skin Changer, width and light of them
static const float4 fangs[66] = {
    float4(50.3, 39.7, 52, 38.9), float4(52, 38.9, 54.3, 38.5), float4(54.3, 38.5, 56.5, 39), float4(56.5, 39, 58.7, 40.1), float4(58.7, 40.1, 60.7, 41.7), float4(60.7, 41.7, 58.5, 42.5), float4(58.5, 42.5, 56.7, 43.4),
    float4(56.7, 43.4, 55.3, 45), float4(55.3, 45, 53.8, 47.2), float4(53.8, 47.2, 53.2, 45), float4(53.2, 45, 53, 43.2), float4(53, 43.2, 52, 41.6), float4(52, 41.6, 50.3, 39.7), float4(56.6, 35.8, 58.8, 37.8),
    float4(58.8, 37.8, 60.6, 39.2), float4(60.6, 39.2, 61.2, 40.6), float4(61.2, 40.6, 61, 42), float4(61, 42, 61.6, 43.4), float4(61.6, 43.4, 62.3, 44.6), float4(62.3, 44.6, 64.9, 43.8), float4(64, 35.6, 64.3, 37.8),
    float4(64.3, 37.8, 66.2, 38.7), float4(66.2, 38.7, 68.3, 39.6), float4(68.3, 39.6, 71.8, 39.9), float4(64.3, 37.8, 63.3, 39.5), float4(63.3, 39.5, 63.2, 41.3), float4(63.2, 41.3, 63.9, 42.8), float4(63.9, 42.8, 64.9, 43.8),
    float4(64.9, 43.8, 66.6, 42.1), float4(66.6, 42.1, 68.2, 41), float4(68.2, 41, 71.4, 41.1), float4(71.4, 41.1, 71.8, 39.9), float4(34.7, 34.8, 34.9, 36.4), float4(34.9, 36.4, 38.2, 38.2), float4(38.2, 38.2, 35.1, 39.9),
    float4(35.1, 39.9, 32.6, 39.1), float4(32.6, 39.1, 34.9, 36.4), float4(33, 55.6, 34.3, 53), float4(34.3, 53, 35.5, 51.4), float4(35.5, 51.4, 37.9, 51.8), float4(37.9, 51.8, 37.9, 55.6), float4(16.2, 38, 15.9, 41.2),
    float4(15.9, 41.2, 18, 41.4), float4(18, 41.4, 20.6, 41.5), float4(20.6, 41.5, 22.6, 42.5), float4(22.6, 42.5, 24.2, 43.2), float4(24.2, 43.2, 23.6, 41), float4(30.6, 49.4, 29.4, 46.6), float4(29.4, 46.6, 28.1, 45),
    float4(28.1, 45, 25.4, 45.1), float4(25.4, 45.1, 22, 46), float4(22, 46, 19.2, 46.2), float4(19.2, 46.2, 16.6, 46.1), float4(16.6, 46.1, 17.4, 47.8), float4(17.4, 47.8, 14.5, 48.5), float4(14.5, 48.5, 12.6, 48.9),
    float4(12.6, 48.9, 12.1, 50.5), float4(12.1, 50.5, 11.8, 53), float4(25.4, 45.1, 24.3, 47), float4(24.3, 47, 24, 49.6), float4(20.4, 46.2, 19.2, 47.4), float4(19.2, 47.4, 20.4, 48.6), float4(20.4, 48.6, 23.8, 47.3),
    float4(25.7, 52, 27.7, 50.7), float4(27.7, 50.7, 29.4, 49.7), float4(70, 42.7, 85, 42.7)};
static const float thick[66] = {
    .78, .78, .9, .9, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .85, .85, .85, .85, .78, 1, 1, 1, 1, .78,
    .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .78, .7, .7, .7, .7, .7, .7, .8, .8, .9, .9, .9, .9, .9, .9, .9, .8, .8, .75, .75,
    .75, .75, .75, .8, .8, .7};
static const float4 cracks[46] = {
    float4(45.82, 45.15, 46.9, 43.59), float4(46.9, 43.59, 47.88, 42.22), float4(47.88, 42.22, 48.17, 40.66), float4(48.17, 40.66, 48.85, 39.38), float4(48.85, 39.38, 50.42, 38.02), float4(50.42, 38.02, 52.67, 37.23), float4(52.67, 37.23, 54.92, 37.53),
    float4(54.92, 37.53, 57.17, 36.65), float4(57.17, 36.65, 60.3, 37.04), float4(60.3, 37.04, 62.45, 38.02), float4(62.45, 38.02, 64.89, 38.7), float4(64.89, 38.7, 66.95, 38.31), float4(43.28, 36.94, 41.72, 38.41), float4(41.72, 38.41, 39.56, 40.26),
    float4(39.56, 40.26, 38.49, 41.83), float4(38.49, 41.83, 38, 43.1), float4(44.75, 52.19, 47.29, 51.12), float4(47.29, 51.12, 49.64, 49.55), float4(65.67, 48.28, 66.95, 50.04), float4(66.95, 50.04, 67.43, 52.29), float4(67.43, 52.29, 68.12, 54.93),
    float4(67.83, 54.93, 65.38, 56.3), float4(70.95, 39.09, 70.95, 42.71), float4(60.3, 36.74, 57.56, 36.74), float4(22.35, 42.9, 26.36, 45.15), float4(26.36, 45.15, 28.12, 48.67), float4(33.11, 42.9, 30.86, 46.03), float4(19.13, 49.55, 20.59, 46.91),
    float4(29.49, 43.39, 33.99, 46.03), float4(9.4, 39, 9, 42), float4(9, 42, 8.5, 44), float4(8.5, 44, 6.9, 46.4), float4(6.9, 46.4, 6.2, 50.6), float4(15.2, 38.6, 13.9, 40.8), float4(13.9, 40.8, 13, 43.5),
    float4(13, 43.5, 12.6, 46.5), float4(12.6, 46.5, 13, 48.5), float4(13, 48.5, 15.2, 51), float4(28.3, 44.8, 27, 47.5), float4(27, 47.5, 26.2, 50), float4(30, 45.5, 31.5, 47.5), float4(31.5, 47.5, 33.5, 48.8),
    float4(33.5, 48.8, 36.5, 50.3), float4(36.5, 50.3, 38.2, 51.3), float4(40, 51.8, 40, 53.4), float4(73.4, 42.6, 76, 42.6)};
static const float2 lines[46] = {
    float2(.7, .95), float2(.72, 1), float2(.75, 1), float2(.75, 1), float2(.68, .95), float2(.68, .9), float2(.55, .8), float2(.64, .9), float2(.91, 1), float2(.73, .7), float2(.82, .6), float2(.73, .6), float2(.46, .34), float2(.46, .3),
    float2(.46, .26), float2(.46, .2), float2(.59, .5), float2(.59, .5), float2(.77, .95), float2(.87, .95), float2(.96, .95), float2(.46, .5), float2(.59, .62), float2(.73, .9), float2(.59, .7), float2(.59, .5), float2(.55, .6), float2(.91, .9),
    float2(.55, .5), float2(.8, .8), float2(.8, .8), float2(.8, .8), float2(1.1, 1), float2(.9, .95), float2(.9, .95), float2(.9, .95), float2(.9, .95), float2(.9, .95), float2(.7, .6), float2(.7, .6), float2(.6, .35), float2(.6, .35),
    float2(.6, .35), float2(.6, .35), float2(.9, .5), float2(.6, .6)};
// end of the tables

// stripes between two lines; x where they begin, become light and end at y 37, and how far these places move for one unit down
float4 fan(float2 v, float3 at, float3 slope, float e) {
    float3 x = at + slope * (v.y - 37);
    float t = saturate((v.x - x.x) / (x.y - x.x));
    float3 c = lerp(lerp(p[5].rgb, p[6].rgb, saturate(t / .36)), p[7].rgb, saturate((t - .36) / .3));
    return float4(lerp(c, p[4].rgb, smoothstep(x.y - e, x.y + e, v.x)), smoothstep(x.x - e, x.x + e, v.x) * smoothstep(x.z + e, x.z - e, v.x));
}

float4 effect(Px i) {
    float2 t = tex0.Sample(linearClamp, i.uv).rg;
    float z = p[0].y, d = (t.r - .5) * 5 * z;                    // pixels, positive inside
    float2 at = (i.uv - .5) * box.zw / z;                        // from the middle of the tile
    float2 v = at * 1.23 + float2(45.53, 45.35);                 // the place on a card
    float one = z / 1.23, e = .5 / one;                         // pixels per unit of a card
    float y = saturate((at.y - p[1].x) / p[1].y);
    float3 c = lerp(p[2].rgb, p[3].rgb, p[1].w < 1 ? smoothstep(0, p[1].w, y) : 1 - pow(1 - y, 1.8));
    int work = int(p[0].x + .5);
    float k = 0;
    if (work == 1) c = lerp(c, p[4].rgb, saturate(.5 + (4.6 - length(v - float2(43.4, 35.3))) * one));      // a light spot on the upper edge
    else if (work == 2) {
        float4 s = v.x > 35 ? fan(v, float3(38.5, 46.2, 51.4), float3(.93, .53, .58), e) : fan(v, float3(17, 26.4, 31.6), float3(-.12, -.22, -.31), e);
        if (v.x < 35) s.rgb *= 1.04 - .012 * (v.y - 39);
        c = lerp(c, s.rgb, s.a);
        c = lerp(c, .8 * lerp(p[5].rgb, p[6].rgb, saturate((v.y - 53) / 4.5)), smoothstep(51.3, 55, v.y) * step(60, v.x));
    } else if (work == 3) {
        [loop] for (int n = 0; n < 66; n++) { // fangs
            float w = thick[n] * p[1].z;
            k = max(k, saturate(.5 + (w * .5 - seg(v, fangs[n])) * one) * min(1, w * one));
        }
        c = lerp(c, p[4].rgb, k * p[4].a);
    } else if (work == 4) {
        [loop] for (int n = 0; n < 46; n++) { // cracks
            float w = lines[n].x * p[1].z;
            k = max(k, saturate(.5 + (w * .5 - seg(v, cracks[n])) * one) * min(1, w * one) * lines[n].y);
        }
        c = lerp(c, p[4].rgb, k * p[4].a);
    }
    float body = saturate(d + .7) * p[2].a, edge = saturate(1.05 - abs(d + .15)) * p[0].w;
    float4 o = float4(c, 1) * body;
    o = o * (1 - edge) + edge * float4(1, .97, .98, 1);
    float dark = tex0.Sample(linearClamp, i.uv - float2(0, 1.35 * z / box.w)).g * p[0].z;
    return o + float4(0, 0, 0, dark * (1 - o.a));
}
