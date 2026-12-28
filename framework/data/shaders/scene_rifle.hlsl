// The weapon with its layers. In front of this text stands the shader of the pattern tiles (see rifle.cpp), so that tile and
// weapon show the same picture; `tile` holds what it reads: colour, its second end, ground, which pattern and the way of the gradient
// p0: colour, which pattern (-1: none, the plain skin)   p1: second end of the colour, how far the pattern has slid
// p2: ground, size of the shapes   p3: colour of the material, how many shapes   p4: material, glow of Neon, metalness, roughness
// p5, p6: colour of the chams and its second end, how much of it; p6.w: which part   p7: way of the gradient, how far it is turned

// Where the tile lies on each part of the reference: every part has its own piece of the texture, seen straight from the side. Read
// from the way the four patterns slide over it. a: thousandths of a unit from the middle, along the barrel and up
float2 lay(float2 a, float2 at, float2 size) { return at + a * size; }
float2 onTile(float2 a, int part) {
    if (part == 1 && a.x < 45) return lay(a, float2(.064 - .0005 * a.y, .641), float2(.00566, .0054));          // magazine
    if (part == 1 || (a.x > 104 && a.x < 132 && a.y < 26)) return lay(a, float2(.803 + .0004 * a.y, .562), float2(.00586, .0063));       // grip
    if (a.x < -176) return a.y > 63 && a.x > -208 ? lay(a, float2(.945, .366), float2(.0039, .0040)) : lay(a, float2(.170, .675), float2(.0037, .0038));       // front sight, barrel
    if (a.x < -42) return a.y > 67.5 ? lay(a, float2(.468, .273), float2(.00456, .0057)) : lay(a, float2(.444, .293), float2(.00454, .0045));      // guard with its rail
    if (a.x < -26) return lay(a, float2(.492 + .0025 * a.y, .254), float2(.00534, .0038));                      // ring
    if (a.x > 60 && a.y > 78 && a.x < 105) return lay(a, float2(.598, .455), float2(.0039, .0041));             // rear sight
    if (a.x < 132) return a.y > 71 ? lay(a, float2(.268, .820), float2(.00605, -.0070)) : lay(a, float2(.268, .850), float2(.00605, .0060));      // receiver
    if (a.x > 298) return lay(a, float2(.484, .470), float2(.00405, .0046));                                    // butt
    return lay(a, float2(.449, a.y > 28 ? .846 : .776), float2(.0044, a.y > 28 ? .00468 : .0046));              // tube and stock
}
float3 picture(float2 v, float wide) {                       // wide: one pixel in lengths of the tile
    Px q;
    q.uv = v - floor(v), box.z = 1 / wide;
    return pattern::effect(q).rgb;
}
// Between the axes of the weapon and of the world: it stands on a slope of half a radian and is turned about the upright
static const float2 slope = float2(.4794, .8776);            // sine, cosine
static const float3 up = float3(-.4794, .8776, 0), right = float3(.8776, .4794, 0);       // of the world, seen by the weapon at rest
float3 toWeapon(float3 v) {
    float s, c;
    sincos(p[7].z, s, c);
    v = float3(v.x * c - v.z * s, v.y, v.x * s + v.z * c);
    return float3(v.x * slope.y - v.y * slope.x, v.x * slope.x + v.y * slope.y, v.z);
}
float3 toWorld(float3 v) {
    float s, c;
    sincos(p[7].z, s, c);
    v = float3(v.x * slope.y + v.y * slope.x, v.y * slope.y - v.x * slope.x, v.z);
    return float3(v.x * c + v.z * s, v.y, v.z * c - v.x * s);
}
float band(float v, float from, float to, float soft) { return smoothstep(from - soft, from + soft, v) * smoothstep(to + soft, to - soft, v); }
// The relief of the reference on both sides, measured across every part of it: how far each place looks up to the light ceiling and
// to the right, where a white panel stands. n: in the axes of the weapon; white: how much of the panel is seen, rounded parts show it as a streak
float3 relief(float2 a, float3 n, int part, out float white) {
    float3 across = ddx(n), down = ddy(n);
    float facing = max(smoothstep(.15, .4, abs(n.z)), smoothstep(.3, 1.2, dot(across, across) + dot(down, down))), lift = 0, aside = 0;      // edges narrower than a pixel count as part of the face
    white = 1;
    if (part == 1 && a.x < 45) {                                                                                 // magazine: its front edge, the edge of the well
        float front = -13.7 + .117 * (a.y + 4.3) - .00145 * (a.y + 4.3) * (a.y + 4.3);
        lift = max(.34 * smoothstep(4.5, 2.5, a.x - front), .22 * band(a.y + 3.7 + .184 * a.x, -1.3, 1.3, .7));
    } else if (part == 1) {                                                                                      // grip: three round bumps, its back
        float2 bump = 9;
        [unroll] for (int k = 0; k < 3; k++) {
            float2 d = (a - float2(k == 0 ? 96.6 : k == 1 ? 104.4 : 110.5, k == 0 ? -26 : k == 1 ? -41 : -60.5)) / (k == 2 ? float2(8.5, 7) : float2(8, 7.8));
            if (dot(d, d) < dot(bump, bump)) bump = d;
        }
        aside = .10 * smoothstep(-22, -3, a.x - 128 + (a.y + 30) * .36);
        if (dot(bump, bump) < 1) aside = .16 + .75 * bump.x * abs(bump.x), lift = .3 * bump.y * abs(bump.y);
    } else if (a.x < -176) {                                                                                     // barrel, front sight
        white = a.y < 64.5 ? band(a.y, 53.4, 57.4, 1.4) : 1;
        lift = a.y < 64.5 ? lerp(.08, .36, white) : .19;
    } else if (a.x < -42) {                                                                                      // guard: rounded, six slits, a rail
        float slit = abs(frac((a.x + 146.4 + 8.5) / 17) - .5) * 17;
        slit = smoothstep(2.6, 1.4, slit) * band(a.y, 44.3, 62.3, .8) * step(-155, a.x) * step(a.x, -52);
        lift = .19 * smoothstep(43, 55, a.y) - .06 * smoothstep(47, 43, a.y) - .14 * band(a.y, 69, 71.5, .8) + .45 * smoothstep(72, 74, a.y);
        aside = .46 * slit, white = max(slit, band(a.y, 50, 58, 4));
    } else if (a.x < -26) aside = .46 * band(a.y, 46, 59, 1.5) * band(a.x, -44, -29, 1.5);                       // ring
    else if (a.x < 132) {                                                                                        // receiver: a ridge, a rail, the guard of the trigger
        lift = .22 * band(a.y, 49, 55, 1.6) + .16 * band(a.y, 71, 74, .8) + .14 * smoothstep(80, 84, a.y)
            + .24 * band(a.y + 3.7 + .184 * a.x, -1.3, 1.3, .7) * step(a.x, 38) + .36 * band(a.y, -15.5, -9.5, 1) * band(a.x, 38, 88, 2);
        white = a.y > 78 ? 1 : max(smoothstep(46, 43, a.y), band(a.y, 49, 55, 1.6));
    } else if (a.x < 166) lift = .30 * smoothstep(56.5, 58.5, a.y) + .17 * band(a.y, 47.5, 54.5, 1.5), white = band(a.y, 48, 54, 1.5);      // tube
    else {                                                                                                       // stock: its upper edge, a ridge, a step
        float ridge = band(a.y, 29.5, 36, 1.5) * step(a.x, 296);
        lift = .44 * smoothstep(61, 63, a.y) + .07 * smoothstep(28, 32, a.y) * step(a.x, 296) + .10 * ridge - .05 * band(a.y, 24, 27.5, .8) + .06 * band(a.y, 20.5, 23.5, .8);
        aside = .055 * smoothstep(170, 300, a.x), white = max(ridge, smoothstep(28, 24, a.y));
    }
    float to = n.z < 0 ? -1 : 1;
    return normalize(lerp(n, normalize(float3(0, 0, to) + up * lift + right * to * aside), facing));
}

// what a surface mirrors: a dim room with a light ceiling, the sky behind the weapon, a tall panel in front on the right, far brighter than white
float3 mirror(float3 r, float rough, float white) {
    float soft = .05 + .5 * rough, turn = atan2(r.x, r.z);          // turn: 0 towards the viewer, to the right
    float open_ = smoothstep(-1.3, -.8, turn) * smoothstep(1.75, 1.3, turn);             // to the sides and behind it is dark
    float3 c = lerp(lerp(float3(.022, .022, .030), float3(.060, .062, .080), open_), lerp(float3(.034, .030, .036), float3(.171, .140, .145), open_), smoothstep(-soft, soft, r.y + .15));
    c = lerp(c, float3(.026, .018, .024), smoothstep(-.3, -.3 - soft, r.y));
    c = lerp(c, float3(.16, .045, .03), smoothstep(.3, .6, r.x) * smoothstep(.4, .2, r.z) * smoothstep(0, .3, r.y));
    c = lerp(c, float3(.80, .70, .60), smoothstep(.42 - soft, .50 + soft, r.y) * smoothstep(-.6, -.3, r.x) * max(smoothstep(.80, .66, r.y), smoothstep(.45, .1, r.x)) * smoothstep(-.1, .2, r.z));
    c = lerp(c, float3(1.9, 1.75, 1.5), smoothstep(.03, .16, r.y) * smoothstep(.62, .40, abs(turn + .75)) * smoothstep(.75, .55, r.y));       // a lamp low on the left
    c = lerp(c, float3(.62, .47, .40), smoothstep(.1, -.4, r.z) * smoothstep(-soft * .3, soft * .3 + .02, r.y) * smoothstep(1, .6, r.y) * smoothstep(.8, 1.2, r.y / (abs(r.x) + .001)));
    float d = abs(turn - .86), panel = smoothstep(.36 + soft * .35, .36 - soft * .35, d) * smoothstep(.75, .45, abs(r.y)), near_ = smoothstep(.84, .42, d);
    c = lerp(c, float3(.25, .28, .46), near_ * near_ * near_ * smoothstep(.6, .3, abs(r.y)) * lerp(.4, 1, white));
    return lerp(c, float3(2.1, 2.05, 2.05), panel * white);
}

float4 shade(Point i) {
    int finish = int(p[4].x + .5), part = int(p[6].w + .5), kind = int(round(p[0].w));
    float3 whole = (i.local + float3(.1496, -.0333, .016)) * 746.6;
    float2 a = whole.xy;
    if (a.x < 62 && a.y < -60) clip(a.y + 88.8 + .11 * a.x + 6.5 * smoothstep(17, 21, a.x));       // the magazine of the reference has no plate at its foot
    float3 v = normalize(eye.xyz - i.world), n = normalize(i.normal);
    if (dot(n, v) < 0) n = -n;
    float3 own = toWeapon(n), side = abs(own);
    float white;
    n = toWorld(relief(a, own, part, white));
    // faces that look to the front or up have other pieces of the texture, unless they are narrower than a pixel
    float3 bend = fwidth(own);
    float2 t = side.z > .5 * max(side.x, side.y) || dot(bend, bend) > .12 ? onTile(a, part) : side.x > side.y ? float2(.37 - whole.z * .0048, .21 + a.y * .0048) : float2(.61 + a.x * .0048, .77 + whole.z * .0048);
    float metal = p[4].z, rough = max(p[4].w, .04), glow = p[4].y;

    // the skin: a pattern in the chosen colours or fine cracks on black
    float3 ground = p[2].rgb, ink = p[0].rgb, skin;
    float2 at = (t - float2(.5, 0)) / p[2].w + float2(.5, 0);
    if (finish == 2) at += float2(n.x, -n.y) * .16 * (1 - abs(n.z));      // glass bends it at its edges
    at.x += p[1].w;
    if (kind < 0) at = t * .62 + float2(.31, .17);
    float wide = min(max(length(ddx(a)), length(ddy(a))) * .006, .05) / p[2].w;
    if (kind < 0) {
        tile[0] = tile[1] = 1, tile[2] = 0, tile[3] = float4(2, 0, 0, 0);
        ground = float3(.010, .010, .014), ink = float3(.60, .64, .74);
        skin = lerp(ground, ink, saturate(picture(at, wide).r * 1.5));
    } else {
        tile[0] = float4(p[0].rgb, 1), tile[1] = float4(p[1].rgb, 1), tile[2] = p[2], tile[3] = float4(kind, 0, p[7].xy);
        float many = p[3].w;
        if (many < 1) {                                       // fewer shapes: gaps between the pictures
            float2 cell = at * sqrt(many), in_ = (cell - floor(cell) - .5) / sqrt(many) + .5;
            skin = all(abs(in_ - .5) < .5) ? picture(in_, wide) : ground;
        } else {                                              // more of them: the picture several times, one over the other
            skin = picture(at, wide);
            [loop] for (int k = 1; k < 4; k++) if (many > k) {
                float3 more = picture(at + float2(.37, .61) * k, wide);
                skin = lerp(skin, more, step(length(skin - ground), length(more - ground)) * saturate(many - k));
            }
        }
        if (glow > 0) {                                       // Neon shines beyond the edges of its picture
            float3 soft = skin;
            float all = 1;
            [loop] for (int r = 0; r < 14; r++) {
                float far = r < 6 ? .021 : .043, much = r < 6 ? .74 : .42;
                float2 way_;
                sincos(r < 6 ? r * 1.0472 : r * .7854 + .4, way_.y, way_.x);
                soft += picture(at + way_ * far, wide + .012) * much, all += much;
            }
            skin = lerp(skin, soft / all, glow);
        }
        skin = ground + (skin - ground) * (kind == 1 ? 1.18 : kind == 3 ? 1 : 1.9);         // thin lines look wider on the weapon
    }
    float3 way = ink - ground;
    float k = saturate(dot(skin - ground, way) / max(dot(way, way), 1e-4));        // how much of the pattern is seen here
    skin = saturate(skin);
    float bright = lerp(k, smoothstep(.08, .4, k), glow);
    skin = toLinear(lerp(skin, ink, (bright - k) / max(1 - k, .01)));

    // where the normal changes much within a pixel, on edges and thin rods, the pixel shows the mean of what lies in between
    float3 across = ddx(n), down = ddy(n), shine = 0;
    float spread = min(dot(across, across) + dot(down, down), 1);
    rough = sqrt(rough * rough + spread * .15);
    [loop] for (int m = 0; m < 9; m++) shine += mirror(reflect(-v, normalize(n + across * (m % 3 - 1) * .4 + down * (m / 3 - 1) * .4)), rough, white) / 9;
    float3 tint = toLinear(p[3].rgb);
    float key = saturate(dot(n, normalize(float3(-.25, .55, .8)))), nv = saturate(dot(n, v)), rim = pow(1 - nv, 5) * (1 - .7 * spread);
    float3 c;
    if (finish == 0) c = skin * (.005 + .010 * key);
    else {
        float3 pure = lerp(1, tint / max(max(tint.r, tint.g), max(tint.b, 1e-3)), .5) * .9;
        float3 back = finish == 3 ? lerp(.9, .3, bright) * lerp(.012, 1, glow) : lerp(.012, pure, smoothstep(.28, 1, metal));
        back += (max(1 - rough, back) - back) * rim;
        c = (skin + tint * .0005) * lerp((.12 + .74 * key) * (1 - .3 * back), .69, glow) + shine * back;
        c *= min(1, lerp(1, .74, glow) / max(max(c.r, c.g), max(c.b, 1e-4)));
        // without the glow of Neon only the lights of the room are seen
        shine = min(shine, .83);
        float light = smoothstep(.36, .62, max(shine.r, shine.b)) * (1 - glow) * (part == 1 || a.y < 0 ? .07 : a.x < -176 ? .05 : .28);
        c += shine * float3(1, .80, .72) * light;
        if (finish == 2) c += toLinear(p[0].rgb) * .8 * pow(1 - nv, 2) * (1 - spread * .5);
    }
    c = toScreen(c);
    float chams = p[5].w;
    if (chams > 0) {
        float3 paint = lerp(p[5].rgb, p[6].rgb, saturate(.5 + a.x / 630));
        c = lerp(c, paint * (.80 + .14 * n.y) + .45 * pow(1 - nv, 3), chams);
    }
    return float4(c, 1);
}
