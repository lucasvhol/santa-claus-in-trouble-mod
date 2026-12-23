// The whole sky (rendering/backdrop.cpp). The game's own sky is a ring 11 degrees up and down with a flat lid and no
// floor, made for a camera that never looks up or down. This draws a ball round the eye instead, with the game's own
// sky picture, colours and sun glow: the ring looks as it did, the stars go on overhead, and below the mountains lies
// the mist the level's fog fades into.
//
// Every number comes from what the game has already set for its own sky draw (the registers of its shaders), so
// nothing is set here that a later draw of the game could miss:
//   vertex: c3, c4, c6 = rows of view x projection, c7 = the eye
//   pixel:  c0 = to the sun, c1 / c2 = glow colours with their powers in w, c3 = low sky colour, c4 = high sky colour,
//           s0 = the sky picture (stars above, black mountains along the bottom)
// The mist's colour rides in the vertices (alpha 0: no mist, black below as in the original).
struct Sky {
    float3 dir : TEXCOORD0;
    float2 around : TEXCOORD1;
    float4 mist : COLOR0;
};
#ifdef SCIT_VERTEX
float4 rowX : register(c3);
float4 rowY : register(c4);
float4 rowW : register(c6);
float4 eye : register(c7);
Sky vertex(float3 p : POSITION0, float2 uv : TEXCOORD0, float4 mist : COLOR0, out float4 position : POSITION0) {
    float4 at = float4(eye.xyz + p * 100, 1);
    float w = dot(at, rowW);
    position = float4(dot(at, rowX), dot(at, rowY), w * 0.99999, w);
    Sky o;
    o.dir = p;
    o.around = uv;
    o.mist = mist;
    return o;
}
#else
sampler2D picture : register(s0);
float4 toSun : register(c0);
float4 glowNear : register(c1);
float4 glowWide : register(c2);
float4 low : register(c3);
float4 high : register(c4);
// The Definitive edition: a spring day over Rosso's levels (around.y 1; 2: over snow, with white hills): blue overhead, haze and two rows of soft hills along
// the horizon, a few clouds. The haze below is the fog's colour, so what sinks into it meets the sky.
float Dot(float2 p) { return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453); }
float Noise(float2 p) {
    float2 i = floor(p), f = frac(p);
    f = f * f * (3 - 2 * f);
    return lerp(lerp(Dot(i), Dot(i + float2(1, 0)), f.x), lerp(Dot(i + float2(0, 1)), Dot(i + float2(1, 1)), f.x), f.y);
}
float3 Day(float3 d, float3 haze, float snow) {
    float turn = atan2(d.x, d.z);
    float rise = d.y / max(length(d.xz), 1e-3);
    float facing = saturate(dot(toSun.xyz, d));
    float3 horizon = lerp(haze, float3(0.86, 0.95, 1.0), 0.62);
    float3 colour = lerp(horizon, float3(0.17, 0.43, 0.80), pow(saturate(d.y * 1.15), 0.6));
    // Clouds on a flat ceiling, thinner towards the horizon.
    float2 at = d.xz / (abs(d.y) + 0.16) * 1.15;
    float puff = Noise(at) * 0.5 + Noise(at * 2.03 + 7.1) * 0.27 + Noise(at * 4.1 + 3.7) * 0.15 + Noise(at * 8.3) * 0.08;
    float cloud = smoothstep(0.52, 0.76, puff) * smoothstep(0.03, 0.22, d.y);
    colour = lerp(colour, lerp(float3(0.80, 0.86, 0.93), float3(1.0, 0.99, 0.96), smoothstep(0.56, 0.86, puff)), cloud * 0.85);
    colour += float3(1.0, 0.90, 0.68) * (pow(facing, 700) * 0.9 + pow(facing, 26) * 0.16 + pow(facing, 4) * 0.07);
    // Far and near hills.
    float far = 0.075 + 0.030 * sin(turn * 3 + 0.6) + 0.018 * sin(turn * 7 + 2.1) + 0.007 * sin(turn * 17);
    float near = 0.012 + 0.032 * sin(turn * 4 + 3.9) + 0.016 * sin(turn * 9 + 1.2) + 0.006 * sin(turn * 23 + 0.4);
    colour = lerp(colour, lerp(haze, lerp(float3(0.40, 0.58, 0.55), float3(0.66, 0.76, 0.90), snow), 0.55), smoothstep(-0.004, 0.004, far - rise));
    colour = lerp(colour, lerp(haze, lerp(float3(0.30, 0.50, 0.22), float3(0.88, 0.93, 1.00), snow), 0.62), smoothstep(-0.003, 0.003, near - rise));
    return lerp(colour, haze, smoothstep(0.02, -0.16, rise));
}
// Graphics: Original: the old games' own sky, a drum 131 m across round the eye from 5.7 m below it to 20.3 m above, its picture
// nine times round (2002; Rosso's six times). Above it goes on in the colour of its upper edge, below lies the fog's colour.
float3 Old(float3 d, float turn, float3 depths, float rosso) {
    float v = 0.781 - 2.527 * d.y / max(length(d.xz), 1e-4);
    float u = lerp(turn * 9 + 1.683, turn * 6 + 3, rosso);
    float3 colour = tex2D(picture, float2(u, clamp(v, 0.03, 0.996))).rgb;   // (Rosso's has a dark edge at the top)
    float3 above = tex2Dlod(picture, float4(0.5, 0.08, 0, 4)).rgb;
    // Santa's stars go on overhead: the picture's upper part laid flat over the top, its bright points only.
    float2 over = d.xz / (abs(d.y) + 0.35);
    above += saturate(tex2D(picture, float2(over.x * 1.6, 0.05 + 0.3 * abs(frac(over.y * 1.1) * 2 - 1))).rgb - 0.25) * (1 - rosso);
    colour = lerp(colour, above, smoothstep(0.12, -0.25, v));
    return lerp(colour, depths, smoothstep(0.86, 1.0, v));
}
// ---- The Long Way Home (chapters 31-35): one walk from sunset to Christmas morning, and every chapter has its hour (hard_themes.hpp SkyOf).
// Where the light comes from is fixed (62 degrees round, half right of the way a level begins), so a level can be laid towards the sun or the moon.
static const float2 kLight = float2(0.882948, 0.469472);
float Cloudy(float2 p) { return Noise(p) * 0.5 + Noise(p * 2.03 + 7.1) * 0.27 + Noise(p * 4.1 + 3.7) * 0.15 + Noise(p * 8.3) * 0.08; }
float Hills(float turn, float a, float b, float c) { return a + 0.6 * a * sin(turn * 3 + b) + 0.35 * a * sin(turn * 7 + c) + 0.12 * a * sin(turn * 19 + b * 3); }
// 5: the sun has just touched the hills. 9: Christmas morning, and it is over them again.
float3 LowSun(float3 d, float3 haze, float dawn) {
    float turn = atan2(d.x, d.z), rise = d.y / max(length(d.xz), 1e-3), high = saturate(d.y);
    float3 sun = normalize(float3(kLight.x, lerp(0.055, 0.17, dawn), kLight.y));
    float facing = saturate(dot(sun, d)), near = dot(normalize(d.xz + 1e-5), kLight) * 0.5 + 0.5;
    near *= near;
    float3 horizon = lerp(lerp(float3(0.36, 0.20, 0.42), float3(1.00, 0.50, 0.17), near), lerp(float3(0.72, 0.70, 0.86), float3(1.00, 0.86, 0.58), near), dawn);
    float3 middle = lerp(lerp(float3(0.27, 0.14, 0.38), float3(0.66, 0.22, 0.32), near), lerp(float3(0.52, 0.64, 0.88), float3(0.90, 0.74, 0.76), near), dawn);
    float3 top = lerp(float3(0.075, 0.065, 0.22), float3(0.24, 0.45, 0.80), dawn);
    float3 colour = lerp(lerp(horizon, middle, smoothstep(0.0, 0.26, high)), top, smoothstep(0.10, 0.72, high));
    float2 at = d.xz / (abs(d.y) + 0.13);
    float puff = Cloudy(float2(dot(at, kLight), dot(at, float2(-kLight.y, kLight.x)) * 0.42) * float2(1.5, 1.0) + 3.1);
    float cloud = smoothstep(0.46, 0.74, puff) * smoothstep(0.02, 0.16, d.y);
    float3 lit = lerp(lerp(float3(0.42, 0.20, 0.38), float3(1.00, 0.46, 0.24), near), lerp(float3(0.92, 0.88, 0.94), float3(1.0, 0.90, 0.78), near), dawn);
    float3 shade = lerp(lerp(float3(0.17, 0.10, 0.27), float3(0.46, 0.16, 0.27), near), lerp(float3(0.62, 0.66, 0.82), float3(0.86, 0.72, 0.74), near), dawn);
    colour = lerp(colour, lerp(lit, shade, smoothstep(0.52, 0.86, puff)), cloud * 0.82);
    colour += lerp(float3(1.0, 0.62, 0.30), float3(1.0, 0.88, 0.62), dawn) * (saturate(pow(facing, 2600) * 3) + pow(facing, 90) * 0.34 + pow(facing, 9) * 0.16);
    float far = Hills(turn, 0.052, 0.6, 2.1), close = Hills(turn, 0.022, 3.9, 1.2);
    float3 farther = lerp(lerp(float3(0.20, 0.12, 0.28), float3(0.40, 0.17, 0.25), near), lerp(float3(0.62, 0.67, 0.84), float3(0.88, 0.76, 0.74), near), dawn);
    float3 closer = lerp(lerp(float3(0.13, 0.085, 0.21), float3(0.23, 0.11, 0.20), near), lerp(float3(0.74, 0.79, 0.93), float3(0.94, 0.86, 0.84), near), dawn);
    colour = lerp(colour, farther, smoothstep(-0.003, 0.003, far - rise));
    colour = lerp(colour, closer, smoothstep(-0.003, 0.003, close - rise));
    return lerp(colour, haze, smoothstep(0.015, -0.17, rise));
}
// 7: the snowstorm: low clouds that lie on the ridges. 10: over them: stars above, and the clouds' own tops all round below.
float3 Storm(float3 d, float3 haze) {
    float turn = atan2(d.x, d.z), rise = d.y / max(length(d.xz), 1e-3), high = saturate(d.y);
    float2 at = d.xz / (abs(d.y) + 0.20);
    float puff = Cloudy(at * 1.05 + 1.7), slow = Cloudy(at * 0.42 + 9.2);
    float3 colour = lerp(haze * 1.30 + 0.05, float3(0.135, 0.155, 0.205), smoothstep(0.0, 0.62, high));
    colour *= lerp(1, lerp(0.62, 1.55, smoothstep(0.30, 0.72, puff * 0.6 + slow * 0.4)), smoothstep(0.02, 0.22, d.y));
    float near = dot(normalize(d.xz + 1e-5), kLight) * 0.5 + 0.5;
    colour += float3(0.16, 0.17, 0.19) * pow(near, 6) * smoothstep(0.55, 0.05, high) * (0.6 + 0.6 * slow);   // where the moon is behind them
    float far = Hills(turn, 0.060, 1.6, 0.4), close = Hills(turn, 0.026, 2.9, 5.2);
    colour = lerp(colour, haze * 1.02 + 0.012, smoothstep(-0.02, 0.012, far - rise));
    colour = lerp(colour, haze * 0.84, smoothstep(-0.008, 0.006, close - rise));
    return lerp(colour, haze, smoothstep(0.02, -0.12, rise));
}
float3 OverClouds(float3 colour, float3 d, float3 haze) {
    float turn = atan2(d.x, d.z), rise = d.y / max(length(d.xz), 1e-3);
    float2 way = normalize(d.xz + 1e-5);
    float near = dot(way, kLight) * 0.5 + 0.5;
    float top = 0.030 + 0.055 * Noise(way * 5 + 2.3) + 0.035 * Noise(way * 13 + 5.1) + 0.014 * Noise(way * 31);
    float low = -0.020 + 0.050 * Noise(way * 8 + 7.7) + 0.020 * Noise(way * 21 + 1.9);
    float3 bright = lerp(float3(0.17, 0.20, 0.36), float3(0.50, 0.55, 0.76), near * near), deep = haze * 1.12;
    colour = lerp(colour, lerp(bright, deep, smoothstep(0.0, 0.085, top - rise)), smoothstep(-0.004, 0.006, top - rise));
    colour = lerp(colour, lerp(bright * 0.86, haze, smoothstep(0.0, 0.10, low - rise)), smoothstep(-0.004, 0.006, low - rise));
    return lerp(colour, haze, smoothstep(-0.04, -0.20, rise));
}
// 6: a full moon, a hand wide, over the lake. 8: the northern lights, in curtains over the works.
float3 Moon(float3 d, float size) {
    float3 to = normalize(float3(kLight.x, 0.40, kLight.y)), side = normalize(cross(float3(0, 1, 0), to)), up = cross(to, side);
    float2 q = float2(dot(d, side), dot(d, up)) / size;
    float l = length(q), front = step(0, dot(d, to));
    float seas = smoothstep(0.42, 0.62, Cloudy(q * 1.5 + 4.4)), pits = smoothstep(0.55, 0.8, Noise(q * 5 + 1.3));
    float3 face = float3(1.0, 0.98, 0.90) * (1 - 0.30 * seas - 0.10 * pits) * (1 - 0.18 * l * l);
    float around = saturate(dot(to, d));
    return front * lerp(float3(0.34, 0.44, 0.86) * (pow(around, 40) * 0.42 + pow(around, 8) * 0.20), face, 1 - smoothstep(0.97, 1.01, l)) ;
}
float3 Curtains(float3 d) {
    float turn = atan2(d.x, d.z), up = asin(d.y);
    float2 way = normalize(d.xz + 1e-5);
    float3 sum = 0;
    for (int i = 0; i < 3; ++i) {
        float2 p = way * (1.7 + 0.6 * i) + i * 3.7;
        float foot = 0.17 + 0.13 * i + 0.11 * sin(turn * (2 + i) + 1.3 * i) + 0.05 * sin(turn * (5 + i) + 2.2) + 0.10 * (Noise(p) - 0.5);
        float over = up - foot;
        float rays = 0.45 + 0.55 * Noise(float2(turn * (30 + 9 * i) + 5 * Noise(way * 6), i * 7.3)) * Noise(way * 11 + i);
        float bright = smoothstep(-0.018, 0.022, over) * exp(-max(over, 0) * (4.6 - 0.7 * i)) * rays * smoothstep(0.25, 0.60, Noise(way * 1.6 + i * 5.1) + 0.12);
        sum += bright * lerp(float3(0.10, 0.95, 0.50), float3(0.55, 0.16, 0.80), smoothstep(0.03, 0.42, over)) * (1.0 - 0.22 * i);
    }
    return sum;
}
float4 main(Sky s) : COLOR0 {
    float3 d = normalize(s.dir);
    float hour = s.around.y;   // 5 to 10: The Long Way Home
    if (abs(hour - 5) < 0.5 || abs(hour - 9) < 0.5) return float4(LowSun(d, s.mist.rgb, step(7, hour)), 1);
    if (abs(hour - 7) < 0.5) return float4(Storm(d, s.mist.rgb), 1);
    bool walk = hour > 5.5;
    if (s.around.y > 2.5 && !walk) return float4(Old(d, (s.around.x - 0.5) / 4, s.mist.rgb, step(3.5, s.around.y)), 1);
    if (s.around.y > 0.5 && !walk) return float4(Day(d, s.mist.rgb, step(1.5, s.around.y)), 1);
    float flat = max(length(d.xz), 1e-4);
    // The game's ring: its top edge is 0, its bottom edge 1 (0.2 up and down at 1 away).
    float v = 0.5 - 2.5 * d.y / flat;
    float vIn = clamp(v, 0.004, 0.996);
    float3 base = tex2D(picture, float2(s.around.x, vIn)).rgb;
    // v99: above the ring the picture's top row stood as streaks: its mean colour takes over there.
    base = lerp(base, tex2Dlod(picture, float4(s.around.x, 0.12, 0, 7)).rgb, smoothstep(0.10, -0.12, v));
    float facing = saturate(dot(toSun.xyz, d));
    float3 glow = glowNear.rgb * pow(facing, glowNear.w) + glowWide.rgb * pow(facing, glowWide.w);
    float3 colour = base * (lerp(high.rgb, low.rgb, vIn) + glow);

    // Overhead: the stars of the picture's upper part, laid flat over the top and folded so its mountains never show.
    float2 over = d.xz / (abs(d.y) + 0.35);
    float2 starUv = float2(over.x * 0.41, 0.05 + 0.6 * abs(frac(over.y * 2.2) * 2 - 1));
    float star = saturate((tex2D(picture, starUv).g - 0.24) * 1.7);
    colour += star * saturate(-v * 4) * step(0, d.y) * (low.rgb * 0.22 + 0.05);

    // v99: a few bright stars of its own, all over the sky, fewer and fainter by the horizon.
    float2 cell = float2(s.around.x * 26, asin(d.y) * 17), at = floor(cell);
    cell.x = s.around.x * floor(26 * max(cos(at.y / 17), 0.15)); at = floor(cell);
    float3 own = frac(sin(float3(dot(at, float2(127.1, 311.7)), dot(at, float2(269.5, 183.3)), dot(at, float2(419.2, 371.9)))) * 43758.5453);
    float2 off = (cell - at - 0.2 - 0.6 * own.xy) * float2(cos(asin(d.y)), 1);
    float spark = saturate(1 - length(off) / (0.030 + 0.040 * own.z * own.z));
    colour += spark * spark * step(0.35, own.x) * (0.25 + 0.75 * own.z) * float3(0.80, 0.88, 1.0) * smoothstep(0.42, 0.05, v);

    if (walk) {   // a clear night of its own: no glow of the game's sun, the moon or the lights instead
        colour -= base * glow;
        if (abs(hour - 6) < 0.5) { float3 moon = Moon(d, 0.085); colour = max(colour * (1 - saturate(moon.r * 1.2)), 0) + moon; }
        else if (abs(hour - 8) < 0.5) colour += Curtains(d) * step(0, d.y);
        else return float4(OverClouds(colour + 0.55 * Moon(d, 0.05), d, s.mist.rgb), 1);
    }

    // Below: the mist. It rises over the mountains' feet and is the fog's own colour from the ring's bottom edge down.
    float misty = smoothstep(0.8, 1.0, v) * s.mist.a;
    colour = lerp(colour, s.mist.rgb, misty);
    return float4(colour, 1);
}
#endif
