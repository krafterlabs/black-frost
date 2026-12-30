#ifndef RIME_ENVIRONMENT_HLSLI
#define RIME_ENVIRONMENT_HLSLI

#include "common/color.hlsli"

cbuffer Look : register(b1) {
    float4 SunDirection;
    float4 Zenith;
    float4 Horizon;
    float4 SunColour;
    float4 Haze;
};

static const float SKY_CURVE = 0.55;
static const float SUN_GLOW_SHARPNESS = 8.0;
static const float SUN_GLOW_STRENGTH = 0.6;

float3 SkyColour(float3 ray) {
    float height = saturate(ray.y);
    float3 colour = lerp(ToLinear(Horizon.rgb), ToLinear(Zenith.rgb), pow(height, SKY_CURVE));
    float glow = pow(max(dot(ray, SunDirection.xyz), 0.0), SUN_GLOW_SHARPNESS);
    return lerp(colour, ToLinear(SunColour.rgb), glow * SUN_GLOW_STRENGTH * (1.0 - height));
}

#endif
