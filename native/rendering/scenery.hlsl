// v85 (rendering/backdrop.cpp): what the mod adds to a level's picture, drawn right after the game's world and before
// its snow flakes and interface, into the game's own picture and depth buffer:
//  - the bases under floating props (solid: lit in their corners, then the game's fog over them, as its own pieces);
//  - the mist layer: a few soft, slowly drifting sheets at the top of the mist.
// The camera and the fog are the game's own, as its lit pieces had them this picture (their c3..c8), so everything
// meets the level exactly. Registers c249..c254 (vertex) and c218..c220 (pixel): the game uses neither, and the
// state is put back after the draw.
struct V {
    float4 colour : COLOR0;
    float3 world : TEXCOORD0;
    float visible : TEXCOORD1;
};
#ifdef SCIT_VERTEX
float4 rowX : register(c249);
float4 rowY : register(c250);
float4 rowZ : register(c251);
float4 rowW : register(c252);
float4 eye : register(c253);
float4 fog : register(c254);   // the game's c8: seen = min(1 - sat(y * z + w), sat(distance * x + y))
V vertex(float3 p : POSITION0, float4 c : COLOR0, out float4 position : POSITION0) {
    float4 at = float4(p, 1);
    position = float4(dot(at, rowX), dot(at, rowY), dot(at, rowZ), dot(at, rowW));
    V o;
    o.colour = c;
    o.world = p;
    o.visible = min(1 - saturate(p.y * fog.z + fog.w), saturate(length(p - eye.xyz) * fog.x + fog.y));
    return o;
}
#else
sampler2D cloud : register(s0);
// v99: the HD game's own pictures: grass (or snow), its rock wall and its giant tree.
sampler2D cover : register(s1);
sampler2D rocks : register(s2);
sampler2D barks : register(s3);
sampler2D squared : register(s4);   // the squared blocks and the bricks of its own walls
sampler2D bricks : register(s5);
float4 fogColour : register(c218);
float4 sheet : register(c219);    // x time (s), y strength, z radius (m), w eye height
float4 eyeAt : register(c220);
// z: a night, w: the pictures (0 none, 1 as in the HD game; Rosso's walls in their old look keep the drawn stones)
float4 drift : register(c221);    // v98: x: the mist drifts over the ground itself (no sheets), y: a meadow

// The light of the level's own pieces, for the walls that go on down: from the sky, from the sun or the moon, and the way to it. Their
// w: the snow at the hills' feet (backdrop_plan.hpp HillSnow), red, green and blue in around, below and sunlight.
float4 around : register(c222);     // from above,
float4 below : register(c215);      // from below
float4 sunlight : register(c217);
float4 toSun : register(c216);

// v98: rough stones, a hand or two across, with dark joints: what goes on under Rosso's walls.
float2 Spot(float2 c) { return frac(sin(float2(dot(c, float2(127.1, 311.7)), dot(c, float2(269.5, 183.3)))) * 43758.5453); }
float3 Stones(float3 colour, float3 at, float n) {
    float3 facing = abs(cross(ddx(at), ddy(at)));
    float2 u = (facing.x > facing.z ? at.zy : at.xy) * float2(1.9, 2.5);
    float2 cell = floor(u), f = frac(u), best = 0;
    float near1 = 9, near2 = 9;
    for (int y = -1; y <= 1; ++y) for (int x = -1; x <= 1; ++x) {
        float2 o = float2(x, y), d = o + 0.15 + 0.7 * Spot(cell + o) - f;
        float l = dot(d, d);
        if (l < near1) { near2 = near1; near1 = l; best = cell + o; } else near2 = min(near2, l);
    }
    float joint = smoothstep(0.02, 0.22, sqrt(near2) - sqrt(near1));
    float2 own = Spot(best + 3.7);
    return colour * lerp(float3(0.9, 1.0, 0.82), float3(1.25, 1.12, 1.0), own.x) * (0.65 + 0.7 * own.y) * (0.25 + 0.95 * joint) * (0.7 + 0.6 * n);
}
// A face's own two directions: along it, and up. (One pair for the whole flat face, so a picture never breaks inside it.)
float2 Across(float3 at) {
    float3 n = normalize(cross(ddx(at), ddy(at)));
    float2 side = normalize(float2(-n.z, n.x) + 1e-5);
    return float2(dot(at.xz, side), at.y);
}
float4 solid(V v, float facing : VFACE) : COLOR0 {
    float2 face = Across(v.world);
    float2 u = float2((v.world.x + v.world.z) / 5.5, v.world.y / 6.5);
    float n = tex2D(cloud, u).r * 0.6 + tex2D(cloud, float2(u.x * 2.7, u.y * 1.4)).r * 0.4;
    // v99: a lit window: its light comes through most of the mist.
    if (v.colour.a < 0.25) return float4(lerp(fogColour.rgb, v.colour.rgb * 1.15, lerp(0.35, 1, v.visible)), 1);
    float3 c = v.colour.rgb * (0.72 + 0.56 * n);
    // The pictures bring their own colour; the corners' is only how light it is there (at night a little of its blue too).
    float3 lit = lerp(dot(v.colour.rgb, 0.3333), v.colour.rgb, 0.8 * drift.z);
    if (v.colour.a < 0.44) {
        // The game's own wall going on down (backdrop_plan.hpp WallDown): its picture, 3 m wide, in the rows of the piece above.
        float3 n = cross(ddx(v.world), ddy(v.world));
        n = normalize(n + float3(0, 1e-6, 0));
        float make = floor(v.colour.b * 7.0833 + 0.5);   // backdrop_plan.hpp kSquared ...
        // (Its walls face one of 16 ways. The way is taken as exactly that: far from the middle of a level the smallest error in it moves
        // the picture about, and the stones went to dots.)
        float turned = round(atan2(n.x, -n.z) * 2.546479) * 0.3926991;
        face.x = dot(v.world.xz, float2(cos(turned), sin(turned)));
        float2 at = float2((face.x + 1.5) / 3.0, v.colour.g - v.world.y / (make == 1 ? 2.0 : 3.0));
        if (abs(n.y) > 0.7) at = v.world.xz / 3.0;   // a ledge
        float2 dx = ddx(at), dy = ddy(at);
        // A wall seen from behind is lit from its real side, as the game lights its own (WallDown: the outside is the back of a triangle).
        if (make < 3 && abs(n.y) < 0.5 && facing > 0) n = -n;
        if (make == 7) n = normalize(n + float3(0, 0.8, 0));   // soft snow, no cut faces
        float3 stone;
        if (make == 3) {   // red and white, winding round
            float turn = frac(v.world.y * 1.18 + atan2(n.x, n.z) * 0.15915), soft = max(fwidth(v.world.y) * 1.5, 0.03);
            stone = lerp(float3(0.88, 0.86, 0.84), float3(0.78, 0.09, 0.10), smoothstep(0.25 - soft, 0.25 + soft, abs(turn - 0.5)));
        }
        else if (make == 4) stone = float3(0.70, 0.07, 0.08);
        else if (make == 5) stone = float3(0.86, 0.80, 0.68);
        else if (make == 7) stone = float3(around.w, below.w, sunlight.w) * (0.86 + 0.28 * tex2D(cloud, v.world.xz / 9 + v.world.y / 13).r);   // a hill's foot
        else if (drift.w == 0) stone = make == 6 ? float3(0.60, 0.76, 0.80) : Stones(float3(0.4, 0.4, 0.44), v.world, 0.5);
        else if (make == 6) stone = tex2Dgrad(cover, at * 0.6, dx * 0.6, dy * 0.6).rgb;
        else stone = make == 0 ? tex2Dgrad(squared, at, dx, dy).rgb : make == 1 ? tex2Dgrad(rocks, at, dx, dy).rgb : tex2Dgrad(bricks, at, dx, dy).rgb;
        if (drift.w < 0 && make == 1) stone *= float3(0.66, 0.88, 0.45);   // Rosso's own rock is greener than the HD game's
        c = stone * (lerp(below.rgb, around.rgb, 0.5 * n.y + 0.5) + sunlight.rgb * saturate(dot(n, toSun.xyz))) * v.colour.r * 1.275;
    } else if (v.colour.a < 0.6) {
        float2 at = face / 4.0;
        c = drift.w > 0 ? tex2Dgrad(rocks, at, ddx(at), ddy(at)).rgb * lit * 2.1 : Stones(v.colour.rgb, v.world, n);
    } else if (v.colour.a < 0.85 && drift.w != 0) {
        float2 at = float2(face.x / 5.0, -face.y / 7.0);   // the bark is the picture's left part, 0 to 0.72, and goes on round
        c = tex2Dgrad(barks, float2(frac(at.x) * 0.715 + 0.002, at.y), ddx(at) * float2(0.72, 1), ddy(at) * float2(0.72, 1)).rgb * lit * 2.3;
    }
    return float4(lerp(fogColour.rgb, c, v.visible), 1);
}

// v86: the valley's snow: its light in the corners, a little grain from the cloud picture, then the game's fog.
float4 ground(V v) : COLOR0 {
    float n = tex2D(cloud, v.world.xz / 9).r * 0.6 + tex2D(cloud, v.world.xz / 2.3).r * 0.4;
    float3 c = v.colour.rgb * (0.86 + 0.28 * n);
    // v98: patches of drier and of darker grass, and tufts; wisps of the mist, denser the deeper the ground lies.
    float patches = tex2D(cloud, v.world.xz / 41).r;
    c *= lerp(1, lerp(float3(0.74, 0.88, 0.78), float3(1.24, 1.10, 0.92), smoothstep(0.35, 0.65, patches)), drift.y);
    // v99: the game's grass or snow itself, twice, turned and in two sizes, so no pattern repeats (before: a fine noise whose
    // dots did). Each picture's own mean colour is taken out: the valley keeps its light.
    float2 turned = float2(v.world.x * 0.83 - v.world.z * 0.56, v.world.x * 0.56 + v.world.z * 0.83);
    float3 blades = lerp(tex2D(cover, v.world.xz / 7.3).rgb, tex2D(cover, turned / 17.9).rgb, 0.35 + 0.3 * patches);
    float3 mean = lerp(float3(0.60, 0.76, 0.80), float3(0.20, 0.50, 0.29), drift.y);
    float3 own = drift.y > 0 ? lerp(blades.ggg / mean.g, blades / mean, 0.35) : blades / mean;
    c *= drift.w != 0 ? lerp(1, own, drift.y > 0 ? 0.8 : 0.55) : 1;
    float a = tex2D(cloud, v.world.xz / 27 + sheet.x * float2(0.0105, 0.0061)).r, b = tex2D(cloud, v.world.xz / 11 - sheet.x * float2(0.0072, 0.0127)).r;
    float wisp = drift.x * saturate(a * 0.8 + b * 0.55 - 0.3) * (1 - 0.75 * v.visible);
    // v99: a night's wisps catch the moon: a little brighter than the mist they drift in.
    float3 veil = fogColour.rgb * (1 + drift.z * 1.5 * wisp) + drift.z * wisp * float3(0.004, 0.012, 0.024);
    return float4(lerp(veil, c, v.visible * (1 - wisp)), 1);
}

float4 mist(V v) : COLOR0 {
    float2 d = v.world.xz - eyeAt.xz;
    float edge = 1 - smoothstep(0.55, 1.0, length(d) / sheet.z);
    float a = tex2D(cloud, v.world.xz / 27 + sheet.x * float2(0.0105, 0.0061)).r;
    float b = tex2D(cloud, v.world.xz / 11 - sheet.x * float2(0.0072, 0.0127)).r;
    float wisp = saturate(a * 0.8 + b * 0.55 - 0.3);
    float apart = saturate(abs(v.world.y - sheet.w) / 2.5);   // no flat sheet cutting the view when the eye is in it
    float alpha = sheet.y * v.colour.a * wisp * edge * apart;
    return float4(fogColour.rgb * 1.9 + float3(0.004, 0.010, 0.022), alpha);
}

// v99: the shine round a cottage's windows, added to the picture.
float4 glow(V v) : COLOR0 {
    float a = v.colour.a * v.colour.a;
    return float4(v.colour.rgb * (0.26 * a + 0.16 * a * a) * lerp(0.35, 1, v.visible) * saturate(3 - length(v.world - eyeAt.xyz) / 55), 1);
}
#endif
