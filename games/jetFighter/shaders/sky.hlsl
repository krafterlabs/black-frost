#include "common/environment.hlsli"
#include "common/screen.hlsli"

static const float SUN_EDGE_OUTER = 0.9993;
static const float SUN_EDGE_INNER = 0.9996;
static const float SUN_DISC_STRENGTH = 6.0;
static const float SUN_HALO_SHARPNESS = 300.0;
static const float SUN_HALO_STRENGTH = 0.7;
static const float CLOUD_STRENGTH = 0.6;

float Grain(float2 at) {
    return frac(sin(dot(at, float2(127.1, 311.7))) * 43758.5453);
}

float Value(float2 at) {
    float2 base = floor(at);
    float2 part = smoothstep(0.0, 1.0, at - base);
    float near = lerp(Grain(base), Grain(base + float2(1.0, 0.0)), part.x);
    float far = lerp(Grain(base + float2(0.0, 1.0)), Grain(base + float2(1.0, 1.0)), part.x);
    return lerp(near, far, part.y);
}

float Clouds(float3 ray) {
    float2 at = ray.xz / (max(ray.y, 0.0) + 0.12) * float2(0.7, 1.9);
    float body = Value(at) * 0.55 + Value(at * 2.7) * 0.3 + Value(at * 6.3) * 0.15;
    return smoothstep(0.5, 0.78, body) * smoothstep(0.02, 0.14, ray.y) * (1.0 - smoothstep(0.35, 0.7, ray.y));
}

float4 PixelMain(float4 pixel : SV_Position) : SV_Target {
    float3 ray = ScreenRay(pixel.xy);
    float toSun = max(dot(ray, SunDirection.xyz), 0.0);
    float disc = smoothstep(SUN_EDGE_OUTER, SUN_EDGE_INNER, toSun) * SUN_DISC_STRENGTH;
    float halo = pow(toSun, SUN_HALO_SHARPNESS) * SUN_HALO_STRENGTH;
    float3 sunColour = ToLinear(SunColour.rgb);
    float3 lit = lerp(ToLinear(Horizon.rgb) * 0.8, sunColour * 1.4, pow(toSun, 3.0));
    float3 colour = lerp(SkyColour(ray), lit, Clouds(ray) * CLOUD_STRENGTH) + sunColour * (disc + halo);
    return float4(ToSrgb(ToneMap(colour)), 1.0);
}
