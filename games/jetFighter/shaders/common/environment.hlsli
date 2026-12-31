#ifndef RIME_ENVIRONMENT_HLSLI
#define RIME_ENVIRONMENT_HLSLI

#include "common/color.hlsli"
#include "common/noise.hlsli"

cbuffer Look : register(b1) {
    float4 SunDirection;
    float4 Zenith;
    float4 Horizon;
    float4 SunColour;
    float4 Haze;
};

static const float SKY_CURVE = 0.55;
static const float SUN_GLOW_SHARPNESS = 6.0;
static const float SUN_GLOW_STRENGTH = 0.75;
static const float EXPOSURE = 0.95;
static const float CLOUD_STRENGTH = 0.6;
static const float SATURATION = 1.14;
static const float CONTRAST = 1.06;
static const float3 SHADOW_TINT = float3(0.92, 1.0, 1.10);
static const float3 LIGHT_TINT = float3(1.08, 1.01, 0.93);

float3 SkyColour(float3 ray) {
    float height = saturate(ray.y);
    float3 colour = lerp(ToLinear(Horizon.rgb), ToLinear(Zenith.rgb), pow(height, SKY_CURVE));
    float glow = pow(max(dot(ray, SunDirection.xyz), 0.0), SUN_GLOW_SHARPNESS);
    return lerp(colour, ToLinear(SunColour.rgb) * 1.3, glow * SUN_GLOW_STRENGTH * (1.0 - height));
}

float Clouds(float3 ray) {
    float2 at = ray.xz / (max(ray.y, 0.0) + 0.12) * float2(0.7, 1.9);
    float body = Value(at) * 0.55 + Value(at * 2.7) * 0.3 + Value(at * 6.3) * 0.15;
    return smoothstep(0.5, 0.78, body) * smoothstep(0.02, 0.14, ray.y) * (1.0 - smoothstep(0.35, 0.7, ray.y));
}

float3 CloudedSky(float3 ray) {
    float toSun = max(dot(ray, SunDirection.xyz), 0.0);
    float3 lit = lerp(ToLinear(Horizon.rgb) * 0.8, ToLinear(SunColour.rgb) * 1.4, pow(toSun, 3.0));
    return lerp(SkyColour(ray), lit, Clouds(ray) * CLOUD_STRENGTH);
}

float3 Grade(float3 colour) {
    float luma = dot(colour, float3(0.2126, 0.7152, 0.0722));
    float3 rich = max(lerp(luma.xxx, colour, SATURATION), 0.0);
    float3 toned = rich * lerp(SHADOW_TINT, LIGHT_TINT, smoothstep(0.03, 0.5, luma));
    return saturate(pow(toned / 0.18, CONTRAST) * 0.18);
}

float3 ToneMap(float3 colour) {
    float3 x = colour * EXPOSURE;
    return Grade(saturate((x * (2.51 * x + 0.03)) / (x * (2.43 * x + 0.59) + 0.14)));
}

#endif
