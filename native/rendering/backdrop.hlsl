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
float4 main(Sky s) : COLOR0 {
    float3 d = normalize(s.dir);
    if (s.around.y > 0.5) return float4(Day(d, s.mist.rgb, step(1.5, s.around.y)), 1);
    float flat = max(length(d.xz), 1e-4);
    // The game's ring: its top edge is 0, its bottom edge 1 (0.2 up and down at 1 away).
    float v = 0.5 - 2.5 * d.y / flat;
    float vIn = clamp(v, 0.004, 0.996);
    float3 base = tex2D(picture, float2(s.around.x, vIn)).rgb;
    float facing = saturate(dot(toSun.xyz, d));
    float3 glow = glowNear.rgb * pow(facing, glowNear.w) + glowWide.rgb * pow(facing, glowWide.w);
    float3 colour = base * (lerp(high.rgb, low.rgb, vIn) + glow);

    // Overhead: the stars of the picture's upper part, laid flat over the top and folded so its mountains never show.
    float2 over = d.xz / (abs(d.y) + 0.35);
    float2 starUv = float2(over.x * 0.41, 0.05 + 0.6 * abs(frac(over.y * 2.2) * 2 - 1));
    float star = saturate((tex2D(picture, starUv).g - 0.24) * 1.7);
    colour += star * saturate(-v * 4) * step(0, d.y) * (low.rgb * 0.22 + 0.05);

    // Below: the mist. It rises over the mountains' feet and is the fog's own colour from the ring's bottom edge down.
    float misty = smoothstep(0.8, 1.0, v) * s.mist.a;
    colour = lerp(colour, s.mist.rgb, misty);
    return float4(colour, 1);
}
#endif
