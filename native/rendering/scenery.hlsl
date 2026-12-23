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
float4 fogColour : register(c218);
float4 sheet : register(c219);    // x time (s), y strength, z radius (m), w eye height
float4 eyeAt : register(c220);
float4 drift : register(c221);    // v98: x: the mist drifts over the ground itself (no sheets), y: a meadow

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
float4 solid(V v) : COLOR0 {
    float2 u = float2((v.world.x + v.world.z) / 5.5, v.world.y / 6.5);
    float n = tex2D(cloud, u).r * 0.6 + tex2D(cloud, float2(u.x * 2.7, u.y * 1.4)).r * 0.4;
    float3 c = v.colour.a < 0.75 ? Stones(v.colour.rgb, v.world, n) : v.colour.rgb * (0.72 + 0.56 * n);
    return float4(lerp(fogColour.rgb, c, v.visible), 1);
}

// v86: the valley's snow: its light in the corners, a little grain from the cloud picture, then the game's fog.
float4 ground(V v) : COLOR0 {
    float n = tex2D(cloud, v.world.xz / 9).r * 0.6 + tex2D(cloud, v.world.xz / 2.3).r * 0.4;
    float3 c = v.colour.rgb * (0.86 + 0.28 * n);
    // v98: patches of drier and of darker grass, and tufts; wisps of the mist, denser the deeper the ground lies.
    float patches = tex2D(cloud, v.world.xz / 41).r, tuft = tex2D(cloud, v.world.xz / 0.9).r;
    c *= lerp(1, lerp(float3(0.74, 0.88, 0.78), float3(1.24, 1.10, 0.92), smoothstep(0.35, 0.65, patches)) * (0.80 + 0.40 * tuft), drift.y);
    float a = tex2D(cloud, v.world.xz / 27 + sheet.x * float2(0.0105, 0.0061)).r, b = tex2D(cloud, v.world.xz / 11 - sheet.x * float2(0.0072, 0.0127)).r;
    float wisp = drift.x * saturate(a * 0.8 + b * 0.55 - 0.3) * (1 - 0.75 * v.visible);
    return float4(lerp(fogColour.rgb, c, v.visible * (1 - wisp)), 1);
}

float4 mist(V v) : COLOR0 {
    float2 d = v.world.xz - eyeAt.xz;
    float edge = 1 - smoothstep(0.55, 1.0, length(d) / sheet.z);
    float a = tex2D(cloud, v.world.xz / 27 + sheet.x * float2(0.0105, 0.0061)).r;
    float b = tex2D(cloud, v.world.xz / 11 - sheet.x * float2(0.0072, 0.0127)).r;
    float wisp = saturate(a * 0.8 + b * 0.55 - 0.3);
    float apart = saturate(abs(v.world.y - sheet.w) / 2.5);   // no flat sheet cutting the view when the eye is in it
    float alpha = sheet.y * v.colour.a * wisp * edge * apart;
    return float4(fogColour.rgb * 1.35 + 0.015, alpha);
}
#endif
