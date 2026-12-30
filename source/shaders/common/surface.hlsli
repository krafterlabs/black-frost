#ifndef BFROST_SURFACE_HLSLI
#define BFROST_SURFACE_HLSLI

#include "color.hlsli"

cbuffer View : register(b2) {
    float4 Eye;
};

struct Surface {
    float4 Clip : SV_Position;
    float3 World : TEXCOORD0;
    float3 Normal : TEXCOORD1;
    float4 Tint : TEXCOORD2;
};

#endif
