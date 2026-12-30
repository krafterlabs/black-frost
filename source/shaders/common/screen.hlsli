#ifndef BFROST_SCREEN_HLSLI
#define BFROST_SCREEN_HLSLI

#include "color.hlsli"

cbuffer Screen : register(b0) {
    float4 Forward;
    float4 Right;
    float4 Up;
    float4 Resolution;
};

float3 ScreenRay(float2 pixel) {
    float2 at = (pixel * 2.0 - Resolution.xy) / Resolution.y;
    return normalize(Forward.xyz + Right.xyz * at.x - Up.xyz * at.y);
}

#endif
